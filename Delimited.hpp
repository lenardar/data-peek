#pragma once
#include <set>
#include <string_view>
#include <cerrno>

// Read raw bytes. CSV syntax is ASCII in both UTF-8 and GB18030.
struct RecordStream {
 const File& file;
 vector<char> buffer=vector<char>(256*1024);
 long base=-1,limit=0,pos=0,begin=0;
 char sep=',';
 vector<char> bytes;
 vector<int> offsets;
 explicit RecordStream(const File& f):file(f){}
 int peek(){
  if(pos>=file.size)return -1;
  if(pos<base||pos>=limit){
   base=pos;limit=min(file.size,base+long(buffer.size()));
   file.read(base,buffer.data(),limit-base);
  }
  return (unsigned char)buffer[pos-base];
 }
 bool next(){
  while(peek()=='\n'||peek()=='\r')pos++;
  if(peek()<0)return false;
  begin=pos;bytes.clear();offsets.clear();
  bool quote=false,closed=false,first=true;
  offsets.push_back(0);
  for(;;){
   int c=peek();
   if(c>=0)pos++;
   check(c!=0,"不支持二进制或 UTF-16 文件，请先转为 UTF-8");
   check(pos-begin<=2097152,"单条记录超过 2 MiB，已停止读取");
   if(quote){
    check(c>=0,"文件末尾有未闭合的双引号");
    if(c=='"'){
     if(peek()=='"'){bytes.push_back('"');pos++;}
     else{quote=false;closed=true;}
    }else bytes.push_back(c);
   }else if(c==sep||c=='\n'||c=='\r'||c<0){
    bytes.push_back(0);
    if(c!=sep)return true;
    check(offsets.size()<20000,"超过 20,000 列");
    offsets.push_back(bytes.size());first=true;closed=false;
   }else if(first&&c=='"'){quote=true;first=false;}
   else if(closed){check(c==' '||c=='\t',"引号后出现非分隔符，请检查文件格式");}
   else{bytes.push_back(c);first=false;}
  }
 }
 const char* value(int i)const{return bytes.data()+offsets.at(i);}
 int length(int i)const{return (i+1<offsets.size()?offsets[i+1]:int(bytes.size()))-offsets[i]-1;}
 char detect(bool tabs){
  char choices[]={',','\t',';','|'};int counts[4]={};
  long save=pos;bool quote=false;
  while(peek()>=0&&pos-save<2097152){
   int c=peek();pos++;
   if(c=='"')quote=!quote;
   if(quote)continue;
   if(c=='\r'||c=='\n')break;
   for(int i=0;i<4;i++)counts[i]+=c==choices[i];
  }
  pos=save;
  if(tabs&&counts[1])return '\t';
  return choices[max_element(counts,counts+4)-counts];
 }
};
inline bool csvNumber(const char*raw){
 const char* s=raw;while(*s==' '||*s=='\t')s++;
 auto p=s;if(*p=='-'||*p=='+')p++;
 if(*p=='0'&&isdigit((unsigned char)p[1]))return false;
 auto first=p;while(isdigit((unsigned char)*p))p++;
 if(p-first>15)return false;
 if(*p=='.'){p++;while(isdigit((unsigned char)*p))p++;}
 if(*p=='e'||*p=='E'){p++;if(*p=='+'||*p=='-')p++;while(isdigit((unsigned char)*p))p++;}
 while(*p==' '||*p=='\t')p++;
 if(*p)return false;
 char* end;errno=0;double v=strtod(s,&end);
 if(end==s||errno==ERANGE||!isfinite(v))return false;
 while(*end==' '||*end=='\t')end++;
 return !*end;
}
inline string sqlIdentifier(const string&name){
 string s="\"";for(char c:name){s+=c;if(c=='"')s+=c;}return s+"\"";
}
struct CSVIndex {
 char sep;bool utf=true;
 vector<pair<long,long>> marks;
 vector<int> missing;
 void build(const File&file,S path,vector<Field>&fields,long&rows,atomic_bool*cancel){
  RecordStream r(file);
  if(file.size>=3){char b[3];file.read(0,b,3);if(!memcmp(b,"\xef\xbb\xbf",3))r.pos=3;}
  while(r.peek()=='\n'||r.peek()=='\r')r.pos++;
  r.sep=sep=r.detect(![path.pathExtension.lowercaseString isEqualToString:@"csv"]);
  check(r.next(),"没有可读取的表头");
  int k=r.offsets.size();fields.resize(k);missing.resize(k);
  vector<string> names;vector<bool> numeric(k,true);
  for(int i=0;i<k;i++){
   check(r.length(i)<2048,"列名过长，请检查分隔符和表头");
   names.emplace_back(r.value(i));
  }
  auto validate=[&]{
   if(!utf)return;
   auto &b=r.bytes;
   if(all_of(b.begin(),b.end(),[](unsigned char c){return c<128;}))return;
   @autoreleasepool{utf=[[NSString alloc]initWithBytes:b.data() length:b.size() encoding:NSUTF8StringEncoding]!=nil;}
  };
  validate();
  while(r.next()){
   if(!(rows%4096)){
    check(!cancel||!*cancel,"已取消");
    check(footprint()<152000000,"内存保护已停止索引");
   }
   validate();
   if(r.offsets.size()!=k)throw runtime_error("第 "+to_string(rows+2)+" 条记录有 "+to_string(r.offsets.size())+" 列，表头有 "+to_string(k)+" 列");
   if(rows%128==0||r.begin-marks.back().second>=262144){
    check(marks.size()<500000,"索引超过轻量模式预算");
    marks.emplace_back(rows,r.begin);
   }
   for(int i=0;i<k;i++){
    auto s=r.value(i);
    if(!*s)missing[i]++;
    else if(numeric[i]&&!csvNumber(s))numeric[i]=false;
   }
   rows++;
  }
  set<string> used;
  for(int i=0;i<k;i++){
   string name=names[i];
   if(!utf){
    auto enc=CFStringConvertEncodingToNSStringEncoding(kCFStringEncodingGB_18030_2000);
    S s=[[NSString alloc]initWithBytes:name.data() length:name.size() encoding:enc];
    check(s!=nil,"无法识别表头编码，请使用 UTF-8");name=s.UTF8String;
   }
   if(name.empty())name="column_"+to_string(i+1);
   auto&f=fields[i];f.name=name;
   for(int n=2;;n++){
    auto key=f.name;for(char&c:key)c=tolower((unsigned char)c);
    if(used.insert(key).second)break;
    f.name=name+"_"+to_string(n);
   }
   f.type=numeric[i]&&missing[i]<rows?65526:1;
   f.label=f.text()?"文本":"数值";
  }
 }
};
