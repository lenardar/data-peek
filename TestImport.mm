#include "Query.hpp"
#include <cassert>
int main(int argc,char**argv){@autoreleasepool{
 for(int i=1;i<argc;i++){
  try{
   DataSet a(str(argv[i]));auto names=a.imported->choices;names.push_back("");
   for(auto&name:names){
    DataSet d(str(argv[i]),nullptr,name);Reader r(d);
    printf("%s %s %ldx%zu\n",argv[i],name.c_str(),d.rows,d.fields.size());
    for(int j=0;j<d.fields.size();j++)printf("%s=%s ",d.fields[j].name.c_str(),d.rows?r.cell(0,j,0).c_str():"");puts("");
    atomic_bool stop(false);Query q(d,stop);q.run("select count(*) from data",[&](auto&row,bool h){if(!h)assert(stol(row[0])==d.rows);});
   }
  }catch(exception&e){fprintf(stderr,"%s %s\n",argv[i],e.what());return 1;}
 }
}}
