#include <functional>
#include "Engine.hpp"
#include <set>
struct Query{
 const DataSet&d;atomic_bool&stop;vector<int> cols;
 sqlite3*db=nullptr;sqlite3_stmt*stmt=nullptr;
 struct Table:sqlite3_vtab{Query*q;};
 struct Cursor:sqlite3_vtab_cursor{long row;Reader rd;Cursor(Query*q):sqlite3_vtab_cursor{},row(0),rd(q->d){}};
 Query(const DataSet&d,atomic_bool&s):d(d),stop(s){}
 ~Query(){sqlite3_finalize(stmt);sqlite3_close(db);}
 void run(string sql,function<void(vector<string>&,bool)> emit){
  check(sql.size()<16384,"查询过长");
  set<string> tokens;string t;
  for(unsigned char c:sql+" "){if(isalnum(c)||c=='_'||c>=128)t+=tolower(c);else if(t.size()){tokens.insert(t);t.clear();}}
  if(d.fields.size()>1900){
   for(size_t j=0;j<sql.size();j++)if(sql[j]=='*'){
    size_t back=sql.find_last_not_of(" \t\r\n",j-1),next=sql.find_first_not_of(" \t\r\n",j+1);
    check(back!=string::npos&&sql[back]=='('&&next!=string::npos&&sql[next]==')',"超宽表请明确列名，只允许 COUNT(*) 使用星号");
   }
  }
  string def="CREATE TABLE x(";
  for(int i=0;i<d.fields.size();i++){
   auto&f=d.fields[i];string s=f.name;for(auto&c:s)c=tolower((unsigned char)c);
   if(d.fields.size()>1900&&!tokens.count(s)&&i!=0)continue;
   if(cols.size())def+=",";
   def+=sqlIdentifier(f.name)+(f.text()?" TEXT":" REAL");cols.push_back(i);
  }
  check(!cols.empty()&&cols.size()<=1900,"超宽表需显式指定列名，最多 1900 列");def+=")";
  static const auto module=[]{
   sqlite3_module m{};m.iVersion=1;
   m.xConnect=[](sqlite3*db,void*p,int,const char*const*,sqlite3_vtab**out,char**){
    auto q=(Query*)p;auto rc=sqlite3_declare_vtab(db,q->definition.c_str());if(rc)return rc;
    auto a=new Table{};a->q=q;*out=a;return SQLITE_OK;
   };
   m.xBestIndex=[](sqlite3_vtab*,sqlite3_index_info*){return SQLITE_OK;};
   m.xDisconnect=[](sqlite3_vtab*v){delete (Table*)v;return SQLITE_OK;};
   m.xOpen=[](sqlite3_vtab*v,sqlite3_vtab_cursor**out){*out=new Cursor(((Table*)v)->q);return SQLITE_OK;};
   m.xClose=[](sqlite3_vtab_cursor*c){delete (Cursor*)c;return SQLITE_OK;};
   m.xFilter=[](sqlite3_vtab_cursor*c,int,const char*,int,sqlite3_value**){((Cursor*)c)->row=0;return SQLITE_OK;};
   m.xNext=[](sqlite3_vtab_cursor*c){++((Cursor*)c)->row;return SQLITE_OK;};
   m.xEof=[](sqlite3_vtab_cursor*c){return int(((Cursor*)c)->row>=((Cursor*)c)->rd.d.rows);};
   m.xRowid=[](sqlite3_vtab_cursor*c,sqlite3_int64*r){*r=((Cursor*)c)->row+1;return SQLITE_OK;};
   m.xColumn=[](sqlite3_vtab_cursor*c,sqlite3_context*ctx,int i){
    auto a=(Cursor*)c;auto q=((Table*)c->pVtab)->q;auto&f=q->d.fields[q->cols[i]];
    try{int j=q->cols[i];auto p=a->rd.value(a->row,j);
     if(a->rd.absent(p,j))sqlite3_result_null(ctx);
     else if(f.text()){auto s=a->rd.textValue(p,j);sqlite3_result_text(ctx,s.c_str(),s.size(),SQLITE_TRANSIENT);}
     else sqlite3_result_double(ctx,a->rd.number(p,j));return SQLITE_OK;
    }catch(...){return SQLITE_IOERR;}
   };return m;
  }();
  definition=def;check(!sqlite3_open(":memory:",&db));
  sqlite3_exec(db,"PRAGMA hard_heap_limit=24000000; PRAGMA temp_store=FILE; PRAGMA cache_size=-2048;",nullptr,nullptr,nullptr);
  sqlite3_limit(db,SQLITE_LIMIT_LENGTH,1000000);sqlite3_limit(db,SQLITE_LIMIT_COLUMN,2000);
  sqlite3_create_module(db,"data",&module,this);
  // Resolve virtual table before restricting user statements.
  if(sqlite3_exec(db,"SELECT 1 FROM data LIMIT 0",nullptr,nullptr,nullptr))throw runtime_error(sqlite3_errmsg(db));
  sqlite3_set_authorizer(db,[](void*,int code,const char*a,const char*b,const char*,const char*){
   if(code==SQLITE_SELECT||(code==SQLITE_READ&&a&&!strcmp(a,"data")))return SQLITE_OK;
   if(code==SQLITE_FUNCTION&&b&&strstr(" count sum total min max avg round abs lower upper length coalesce nullif ifnull typeof substr trim ",(" "+string(b)+" ").c_str()))return SQLITE_OK;
   return SQLITE_DENY;
  },nullptr);
  sqlite3_progress_handler(db,5000,[](void*p){return int(((Query*)p)->stop||footprint()>158000000);},this);
  const char*tail=nullptr;
  if(sqlite3_prepare_v2(db,sql.c_str(),-1,&stmt,&tail)!=SQLITE_OK)throw runtime_error(sqlite3_errmsg(db));
  check(stmt&&sqlite3_stmt_readonly(stmt)&&!* (tail+strspn(tail," \n\t\r")),"仅允许单条 SELECT");
  int n=sqlite3_column_count(stmt);check(n>0&&n<=128,"请选取 1–128 列");vector<string> row(n);
  for(int i=0;i<n;i++)row[i]=sqlite3_column_name(stmt,i);emit(row,true);
  while(!stop){
   int rc=sqlite3_step(stmt);if(rc==SQLITE_DONE)return;
   if(rc!=SQLITE_ROW)throw runtime_error(sqlite3_errmsg(db));
   for(int i=0;i<n;i++){auto s=sqlite3_column_text(stmt,i);row[i]=s?(const char*)s:"";}
   emit(row,false);
  }
 }
 string definition;
};
