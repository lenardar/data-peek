#import <Foundation/Foundation.h>
#include <sqlite3.h>
#include <mach/mach.h>
#include <unistd.h>
#include <fcntl.h>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <atomic>
#include <memory>
#include <cmath>
using namespace std;
using S=NSString*;
inline size_t footprint(){
 task_vm_info_data_t t{};mach_msg_type_number_t n=TASK_VM_INFO_COUNT;
 task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&t,&n);return t.phys_footprint;
}
inline void check(bool ok,const char* msg="文件格式或长度异常"){if(!ok)throw runtime_error(msg);}
inline S str(string s){return [NSString stringWithUTF8String:s.c_str()]?:@"�";}
inline string fmt(double x){char buf[64];snprintf(buf,64,"%.10g",x);return buf;}
struct Field{
 string name,label,key;int type,len,off;
 bool text()const{return type<2046;}
 double num(const char*p)const{
  switch(type){
   case 65530:{int8_t v=*p;return v>=101?NAN:v;}
   case 65529:{int16_t v;memcpy(&v,p,2);return v>=32741?NAN:v;}
   case 65528:{int32_t v;memcpy(&v,p,4);return v>=2147483621?NAN:v;}
   case 65527:{float v;memcpy(&v,p,4);return v>=0x1p127f?NAN:v;}
   default:{double v;memcpy(&v,p,8);return v>=0x1p1023?NAN:v;}
  }
 }
 bool missing(const char*p)const{return text()?!*p:isnan(num(p));}
};
struct File{
 int fd;long size;
 File(S path){fd=open(path.fileSystemRepresentation,O_RDONLY);check(fd>=0,"无法读取文件");size=lseek(fd,0,SEEK_END);}
 ~File(){close(fd);}
 void read(long at,void*p,long n)const{check(at>=0&&n>=0&&at<=size-n&&pread(fd,p,n,at)==n,"文件不完整或磁盘已断开");}
};
#include "Delimited.hpp"
#include "Import.hpp"
struct DataSet{
 unique_ptr<Imported> imported;unique_ptr<CSVIndex> csv;
 File file;long pos=0,start=0,rows=0;int width=0,v;
 vector<Field> fields;map<string,map<double,string>> labels;
 long get(int n){uint64_t x=0;file.read(pos,&x,n);pos+=n;check(x<=LONG_MAX);return x;}
 string decode(const char*p,int n)const{
  n=strnlen(p,n);if(v>=118||all_of(p,p+n,[](unsigned char c){return c<128;}))return string(p,n);
  @autoreleasepool{
   auto enc=CFStringConvertEncodingToNSStringEncoding(kCFStringEncodingGB_18030_2000);
   S s=[[NSString alloc]initWithBytes:p length:n encoding:enc]?:[[NSString alloc]initWithBytes:p length:n encoding:NSISOLatin1StringEncoding];
   return string(s.UTF8String?:"");
  }
 }
 string word(int n){char buf[512];check(n<=512);file.read(pos,buf,n);pos+=n;return decode(buf,n);}
 DataSet(S path,atomic_bool*cancel=nullptr,string selection=""):file(path){
  S ext=path.pathExtension.lowercaseString;
  if([@[@"json",@"jsonl",@"ndjson",@"rdata",@"rda",@"rds"] containsObject:ext]){
   imported=make_unique<Imported>();auto&m=*imported;m.source=path;m.original=file.size;m.selected=selection;Temp out;
   if([ext hasPrefix:@"r"])importR(file,m,out,cancel);else importJSON(file,m,out,cancel);
   out.attach(file);csv=make_unique<CSVIndex>();csv->build(file,@"cache.csv",fields,rows,cancel);
   for(int i:m.textCols){fields.at(i).type=1;fields.at(i).label="文本";}
   v=118;return;
  }
  if([@[@"csv",@"tsv",@"txt"] containsObject:path.pathExtension.lowercaseString]){
   csv=make_unique<CSVIndex>();csv->build(file,path,fields,rows,cancel);
   v=csv->utf?118:115;return;
  }
  v=get(1);long m[14]={},k;bool xml=v==60;
  if(xml){
   pos=28;v=stoi(word(3));check(v>=117&&v<=119,"仅支持 Stata 格式 113–115、117–119");
   pos=55; // locate header elements by tag
   char b[1024];file.read(0,b,1024);string h(b,1024);
   auto tag=[&](string s){auto i=h.find(s);check(i!=string::npos);pos=i+s.size();};
   tag("<byteorder>");check(word(3)=="LSF","暂不支持大端文件");
   tag("<K>");k=get(v==119?4:2);tag("<N>");rows=get(v>=118?8:4);
   tag("<map>");for(auto &x:m)x=get(8);pos=m[2]+16;
  }else{
   check(v>=113&&v<=115&&get(1)==2,"仅支持小端 Stata 格式 113–115、117–119");pos=4;k=get(2);rows=get(4);pos+=99;
  }
  check(k>0&&k<=20000&&rows<=INT_MAX,"变量或记录数超出轻量模式范围");fields.resize(k);
  int name=v>=118?129:33;
  for(auto &f:fields){
   int t=get(xml?2:1);if(!xml&&t>250)t=65530-(t-251);
   check((t>0&&t<=2045)||(t>=65526&&t<=65530),"暂不支持 strL 长文本或未知字段");
   f.type=t;f.len=f.text()?t:(t==65530?1:t==65529?2:t==65526?8:4);
   f.off=width;width+=f.len;
  }
  check(width<=4000000);
  if(xml)pos=m[3]+10;
  for(auto &f:fields)f.name=word(name);
  if(xml)pos=m[6]+19;else pos+=2*(k+1)+k*(v==113?12:49);
  for(auto &f:fields)f.key=word(name);
  if(xml)pos=m[7]+17;
  for(auto &f:fields)f.label=word(v>=118?321:81);
  if(xml){start=m[9]+6;pos=m[11]+14;}
  else{
   while(true){int t=get(1);long len=get(4);if(!t)break;pos+=len;}
   start=pos;pos+=rows*width;
  }
  check(start>0&&start<=file.size&&rows<=(file.size-start)/width);
  long count=0;
  while(pos<file.size){
   if(xml&&word(5)!="<lbl>")break;
   long len=get(4);string key=word(name);pos+=3;long end=pos+len;
   long n=get(4),bytes=get(4);count+=n;
   check(count<=150000&&len>=8+n*8+bytes&&bytes<=12000000&&footprint()<145000000,"值标签过大");
   vector<uint32_t> a(n);vector<int32_t> val(n);vector<char> txt(bytes);
   file.read(pos,a.data(),4*n);file.read(pos+n*4,val.data(),4*n);file.read(pos+n*8,txt.data(),bytes);
   for(int i=0;i<n;i++){check(a[i]<bytes);if(!(i%512))check(footprint()<153000000,"标签内存超限");labels[key][val[i]]=decode(txt.data()+a[i],min(4096L,bytes-a[i]));}
   pos=end+(xml?6:0);
  }
 }
 string label(int i,double x)const{
  auto a=labels.find(fields[i].key);if(a==labels.end())return "";
  auto b=a->second.find(x);return b==a->second.end()?"":b->second;
 }
};
struct Reader{
 const DataSet& d;vector<char>b;long first=-1,until=-1;
 unique_ptr<RecordStream> stream;long current=-1;
 explicit Reader(const DataSet&d):d(d){
  if(d.csv){stream=make_unique<RecordStream>(d.file);stream->sep=d.csv->sep;}
 }
 const char* value(long r,int i){
  if(!stream)return row(r)+d.fields[i].off;
  check(r>=0&&r<d.rows);
  if(r<current||r>current+1){
   auto& marks=d.csv->marks;
   auto it=upper_bound(marks.begin(),marks.end(),make_pair(r,LONG_MAX));--it;
   current=it->first-1;stream->pos=it->second;
  }else if(current<0)stream->pos=d.csv->marks.front().second;
  while(current<r){
   check(stream->next()&&stream->offsets.size()==d.fields.size(),"文件已变化，请重新打开");current++;
  }
  return stream->value(i);
 }
 bool absent(const char*p,int i)const{return stream?!*p:d.fields[i].missing(p);}
 double number(const char*p,int i)const{return stream?strtod(p,nullptr):d.fields[i].num(p);}
 string textValue(const char*p,int i)const{return d.decode(p,stream?stream->length(i):d.fields[i].len);}
 const char* row(long r){
  if(r<first||r>=until){
   check(r>=0&&r<d.rows);long n=max(1,524288/d.width),s=r/n*n,e=min(d.rows,s+n);
   b.resize((e-s)*d.width);d.file.read(d.start+s*d.width,b.data(),b.size());first=s;until=e;
  }
  return b.data()+(r-first)*d.width;
 }
 string cell(long r,int i,bool show){
  auto& f=d.fields[i];auto p=value(r,i);if(absent(p,i))return "";
  if(stream)return textValue(p,i);
  if(f.text())return d.decode(p,f.len);
  double x=f.num(p);auto l=show?d.label(i,x):"";return l.empty()?fmt(x):l;
 }
};
struct Stats{
 long valid=0;double mean=0,m2=0,lo=INFINITY,hi=-INFINITY;
 vector<double> nums;map<string,int> strings;bool capped=false;
 void scan(const DataSet& d,int i,atomic_bool&stop){
  Reader rd(d);auto& f=d.fields[i];size_t mem=0;
  for(int r=0;r<d.rows;r++){
   if(!(r%512)){if(stop)return;check(footprint()<160000000,"内存保护已暂停统计");}
   auto p=rd.value(r,i);if(rd.absent(p,i))continue;valid++;
   if(f.text()){
    if(!capped){auto s=rd.textValue(p,i);if(!strings[s]++)mem+=s.size()+96;if(mem>6000000){capped=true;strings.clear();}}
   }else{
    auto x=rd.number(p,i);lo=min(lo,x);hi=max(hi,x);double delta=x-mean;mean+=delta/valid;m2+=delta*(x-mean);
    if(nums.size()<500000)nums.push_back(x);else capped=true;
   }
  }
  sort(nums.begin(),nums.end());
 }
 double quant(double q){double j=(nums.size()-1)*q;return nums[floor(j)]*(1-(j-floor(j)))+nums[ceil(j)]*(j-floor(j));}
};
