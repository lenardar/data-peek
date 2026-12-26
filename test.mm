#include "Query.hpp"
int main(int argc,char**argv){for(int j=1;j<argc;j++)@autoreleasepool{try{
 DataSet d(str(argv[j]));atomic_bool stop(false);
 Reader rd(d);vector<int> miss(d.fields.size());
 for(int r=0;r<d.rows;r++){auto p=rd.row(r);int i=0;for(auto&f:d.fields)miss[i++]+=f.missing(p+f.off);}
 printf("%s %ld %zu %zu\n",argv[j],d.rows,d.fields.size(),footprint());
 for(int i=0;i<d.fields.size();i++)if(d.fields[i].name=="rgender"||d.fields[i].name=="ba004"){
  Stats st;st.scan(d,i,stop);check(st.valid==d.rows-miss[i]);printf("%s %ld %s\n",d.fields[i].name.c_str(),st.valid,d.label(i,1).c_str());
 }
 Query q(d,stop);q.run(string(argv[j]).find("demographic_background")!=string::npos?"select rgender,count(*) from data group by rgender":"select count("+d.fields[0].name+") from data",[](auto&r,bool){for(auto&s:r)printf("%s ",s.c_str());puts("");});
}catch(exception&e){printf("ERR %s %s\n",argv[j],e.what());}}}
