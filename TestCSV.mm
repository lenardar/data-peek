#include "Query.hpp"
#include <cassert>
#include <fstream>
static void put(S path,string line){ofstream os(path.fileSystemRepresentation);os<<line;}
int main(int argc,char**argv){@autoreleasepool{
 S folder=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];
 assert([NSFileManager.defaultManager createDirectoryAtPath:folder withIntermediateDirectories:NO attributes:nil error:nil]);
 auto test=[&](S name,string line){
  auto path=[folder stringByAppendingPathComponent:name];put(path,line);
  return make_unique<DataSet>(path);
 };
 atomic_bool stop=false;
 auto a=test(@"a.CSV","\xef\xbb\xbf编号,城市,金额,\"有\"\"引号\",,城市\r\n001,\"北,京\",12.50,\"a\"\"b\",,X\r\n002,\"沪\n市\",,NaN,NA,Y\r\n003,广州,-2.5e+1,,,Z");
 Reader rd(*a);assert(a->rows==3&&a->fields.size()==6&&a->csv->utf);
 assert(a->fields[0].text()&&!a->fields[2].text()&&a->fields[4].name=="column_5"&&a->fields[5].name=="城市_2");
 assert(rd.cell(2,2,0)=="-2.5e+1"&&rd.cell(0,0,0)=="001"&&rd.cell(0,1,0)=="北,京"&&rd.cell(1,1,0)=="沪\n市"&&rd.cell(0,3,0)=="a\"b");
 Stats st;st.scan(*a,2,stop);assert(st.valid==2&&st.mean==-6.25&&a->csv->missing[2]==1);
 Query q(*a,stop);bool valid=false;q.run("SELECT 编号, AVG(金额),COUNT(金额),\"有\"\"引号\" FROM data WHERE 编号='001'",[&](auto&r,bool head){if(!head)valid=r[0]=="001"&&stod(r[1])==12.5&&r[2]=="1"&&r[3]=="a\"b";});assert(valid);
 auto b=test(@"b.tsv","code\tcity\r\n001\t\xb1\xb1\xbe\xa9\r\n002\t\xc9\xcf\xba\xa3");
 assert(!b->csv->utf&&Reader(*b).cell(0,1,0)=="北京");
 auto c=test(@"c.txt","a;b;c\r123456789012345678;0;\r\n");
 assert(c->fields[0].text()&&c->csv->missing[2]==1&&c->rows==1);
 auto e=test(@"e.csv","x,y\n");assert(e->rows==0);
 for(string bad:{"","x,y\n1","x,y\n1,\"2"}){try{auto f=test(@"bad.csv",bad);assert(false);}catch(runtime_error&){}}
 auto path=[folder stringByAppendingPathComponent:@"bulk.csv"];
 {ofstream os(path.fileSystemRepresentation);os<<"编号,地区,测量值,说明\n";
  for(int i=0;i<1000000;i++)os<<"00"<<i<<",杭州,"<<i<<",\"含有,分隔符和换行\n第二行\"\n";}
 DataSet bulk(path);Reader br(bulk);
 for(int r:{999999,0,123,128,299999,145,87336})assert(br.cell(r,0,false)=="00"+to_string(r)&&br.cell(r,2,false)==to_string(r));
 Query qq(bulk,stop);qq.run("select count(*),avg(测量值) from data",[](auto&r,bool head){if(!head)assert(r[0]=="1000000"&&stod(r[1])==499999.5);});
 printf("million rows: %ld bytes, footprint %zu\n",bulk.file.size,footprint());
 for(int i=1;i<argc;i++){DataSet d(str(argv[i]));Reader reader(d);printf("%s %ld rows %zu fields %s\n",argv[i],d.rows,d.fields.size(),d.fields[0].name.c_str());if(d.rows)assert(reader.cell(0,0,false).size());}
 assert([NSFileManager.defaultManager removeItemAtPath:folder error:nil]);
 puts("OK");
}}
