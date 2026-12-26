#pragma once
// Passive XDR reader: only data records, no R runtime or code evaluation.
struct RValue {
 int kind=0;long count=0,at=0;string sym;
 vector<RValue> kids;map<string,RValue> attrs;
 double first=0,step=0;
};
struct RInput {
 FILE* fp;long len;vector<string> syms;int nodes=0;atomic_bool*cancel;
 long tell(){return ftell(fp);}
 void seek(long n){check(n>=0&&n<=len&&!fseek(fp,n,SEEK_SET),"R 文件不完整");}
 void get(void*p,size_t n){check(fread(p,1,n,fp)==n,"R 文件不完整");}
 int integer(){uint32_t n;get(&n,4);return int(__builtin_bswap32(n));}
 double real(){uint64_t n;get(&n,8);n=__builtin_bswap64(n);double x;memcpy(&x,&n,8);return x;}
 string chars(){
  int tag=integer();check((tag&255)==9,"R 字符串格式不支持");int n=integer();if(n==-1)return "";
  check(n>=0&&n<=524288,"R 字符串过长");string s(n,0);get(s.data(),n);
  if(tag&4096){@autoreleasepool{S a=[[NSString alloc]initWithBytes:s.data() length:n encoding:NSISOLatin1StringEncoding];s=a.UTF8String;}}
  return s;
 }
 long length(){int n=integer();check(n>=0&&n<=100000000,"R 向量过长");return n;}
 vector<string> strings(const RValue&v,int maxN=20000){
  check(v.kind==16&&v.count<=maxN);seek(v.at);vector<string> out;size_t bytes=0;
  for(int i=0;i<v.count;i++){out.push_back(chars());bytes+=out.back().size();check(bytes<=2000000,"R 标签超过预算");}
  return out;
 }
 RValue read(int depth=0){
  check(++nodes<=65000&&depth<64,"R 对象过于复杂");if(nodes%512==0)budget(cancel);
  int code=integer(),k=code&255;RValue v;v.kind=k;
  if(k==254||k==0)return v;
  if(k==255){int i=unsigned(code)>>8;if(!i)i=integer();check(i>0&&i<=syms.size());v.sym=syms[i-1];return v;}
  if(k==1){v.sym=chars();check(v.sym.size()<4096);syms.push_back(v.sym);return v;}
  if(k==2){
   while((code&255)==2){
    check(++nodes<=65000);
    if(code&512)read(depth+1);
    string tag=code&1024?read(depth+1).sym:"";
    auto child=read(depth+1);
    if(tag.empty())v.kids.push_back(std::move(child));else v.attrs.emplace(tag,std::move(child));
    code=integer();
   }
   check((code&255)==254,"R 配对列表格式不支持");return v;
  }
  if(k==238){
   auto info=read(depth+1),state=read(depth+1),attrs=read(depth+1);
   long after=tell();check(!info.kids.empty(),"无法识别 ALTREP");
   auto type=info.kids[0].sym;
   if(type=="compact_intseq"||type=="compact_realseq"){
    check(state.kind==14&&state.count==3);seek(state.at);double count=real();
    check(count>=0&&count<=100000000);v.count=count;v.first=real();v.step=real();seek(after);
   }else if(type.rfind("wrap_",0)==0&&!state.kids.empty())v=std::move(state.kids[0]);
   else throw runtime_error("尚不支持 R ALTREP 类型 "+type);
   if(!attrs.attrs.empty())v.attrs=std::move(attrs.attrs);return v;
  }
  if(k!=10&&k!=13&&k!=14&&k!=16&&k!=19&&k!=24)
   throw runtime_error("R 文件含不支持的对象类型 "+to_string(k)+"，仅支持普通表格、矩阵和向量");
  v.count=length();v.at=tell();
  if(k==19){check(v.count<=20000);for(long i=0;i<v.count;i++)v.kids.push_back(read(depth+1));}
  else if(k==16){
   for(long i=0;i<v.count;i++){
    if(i%8192==0)budget(cancel);
    check((integer()&255)==9);int size=integer();check(size>=-1&&size<=524288);if(size>0)seek(tell()+size);
   }
  }else seek(v.at+v.count*(k==14?8:k==24?1:4));
  if(code&512)v.attrs=std::move(read(depth+1).attrs);
  return v;
 }
};
struct RColumn{
 const RValue*v;long next=0,index=0;shared_ptr<vector<string>> levels;bool date=false;
 string cell(RInput&r){
  if(v->kind==238)return fmt(v->first+v->step*index++);
  if(r.tell()!=next)r.seek(next);
  string s;
  if(v->kind==16)s=r.chars();
  else if(v->kind==14){
   double x=r.real();if(isfinite(x)){
    if(date&&abs(x)<1000000){time_t ts=time_t(x)*86400;struct tm info;gmtime_r(&ts,&info);char buf[32];strftime(buf,sizeof(buf),"%Y-%m-%d",&info);s=buf;}
    else{char buf[50];auto result=to_chars(buf,buf+50,x,chars_format::general);check(result.ec==errc());s.assign(buf,result.ptr);}
   }
  }else{
   int i=r.integer();
   if(i!=INT_MIN){
    if(levels){check(i>0&&i<=levels->size(),"因子编码不合法");s=levels->at(i-1);}
    else if(v->kind==10)s=i?"TRUE":"FALSE";
    else s=to_string(i);
   }
  }
  next=r.tell();return s;
 }
};
inline void importR(File&file,Imported&meta,Temp&tmp,atomic_bool*cancel){
 Temp raw;
 check(lseek(file.fd,0,SEEK_SET)==0);auto gz=gzdopen(dup(file.fd),"rb");check(gz!=nullptr);
 unique_ptr<gzFile_s,decltype(&gzclose)> guard(gz,gzclose);
 check(gzrewind(gz)==0);vector<char> buf(128*1024);
 while(true){
  budget(cancel);int n=gzread(gz,buf.data(),buf.size());check(n>=0,"R 文件解压失败");if(!n)break;
  raw.put(buf.data(),n);check(ftell(raw.fp)<=1073741824,"R 解压缓存超过 1 GiB");
 }
 raw.flush();RInput r{raw.fp,ftell(raw.fp),{},0,cancel};r.seek(0);
 char h[5];r.get(h,5);
 if(!memcmp(h,"RDX",3)){check(h[4]=='\n');r.get(h,2);}else r.seek(2);
 check(h[0]=='X'&&h[1]=='\n',"仅支持未压缩或 gzip 的二进制 XDR RData / RDS");
 int version=r.integer();check(version==2||version==3);r.integer();r.integer();
 if(version==3){int n=r.integer();check(n>=0&&n<128);r.seek(r.tell()+n);}
 auto root=r.read();map<string,RValue*> objects;
 if(root.kind==2){for(auto&kv:root.attrs)objects[kv.first]=&kv.second;}
 else objects["data"]=&root;
 auto atomic=[](int k){return k==10||k==13||k==14||k==16||k==238;};
 for(auto&kv:objects){
  auto&v=*kv.second;
  if(atomic(v.kind)||(v.kind==19&&!v.kids.empty()&&all_of(v.kids.begin(),v.kids.end(),[&](auto&x){return atomic(x.kind)&&x.count==v.kids.front().count;})))meta.choices.push_back(kv.first);
 }
 check(!meta.choices.empty(),"未找到普通数据框、矩阵或向量");
 if(meta.selected.empty()){
  meta.selected=meta.choices.front();
  for(auto&name:meta.choices)if(objects[name]->kind==19){meta.selected=name;break;}
 }
 check(find(meta.choices.begin(),meta.choices.end(),meta.selected)!=meta.choices.end());
 auto&v=*objects.at(meta.selected);long n=v.count,k=1;
 vector<string> names;
 if(v.kind==19){
  n=v.kids.front().count;k=v.kids.size();if(v.attrs.count("names"))names=r.strings(v.attrs.at("names"));
 }else if(v.attrs.count("dim")){
  auto &dim=v.attrs.at("dim");check(dim.kind==13&&dim.count==2,"暂不支持高维 R 数组");
  r.seek(dim.at);n=r.integer();k=r.integer();check(k>0&&k<=20000&&n>=0&&k*n==v.count);
  if(v.attrs.count("dimnames")){auto&dn=v.attrs.at("dimnames");if(dn.kids.size()==2&&dn.kids[1].kind==16)names=r.strings(dn.kids[1]);}
 }
 if(names.empty())for(int i=0;i<k;i++)names.push_back(k==1?meta.selected:"V"+to_string(i+1));
 check(names.size()==k);tmp.row(names);
 vector<RColumn> cols;long charPos=v.at;
 for(int j=0;j<k;j++){
  auto &x=v.kind==19?v.kids[j]:v;long base=v.kind==19?0:j*n;
  RColumn c{&x,x.at+base*(x.kind==14?8:4),base};
  if(x.kind==16){
   c.next=v.kind==19?x.at:charPos;
   if(k>1&&v.kind!=19){r.seek(charPos);for(long i=0;i<n;i++)r.chars();charPos=r.tell();}
  }
  if(x.attrs.count("levels"))c.levels=make_shared<vector<string>>(r.strings(x.attrs.at("levels"),50000));
  if(x.attrs.count("class")){
   auto a=r.strings(x.attrs.at("class"));c.date=find(a.begin(),a.end(),"Date")!=a.end();
  }
  if(c.levels||x.kind==16||x.kind==10||c.date)meta.textCols.insert(j);
  cols.push_back(c);budget(cancel);
 }
 // Transpose small blocks so reading column-major R vectors needs few seeks.
 for(long i=0;i<n;){
  budget(cancel);long block=min<long>(n-i,max<long>(1,32768/k));
  vector<vector<string>> rows(block,vector<string>(k));size_t bytes=0;
  for(long j=0;j<k;j++)for(auto&row:rows){
   row[j]=cols[j].cell(r);bytes+=row[j].size();check(bytes<8000000,"R 文本块过大");
  }
  for(auto&row:rows)tmp.row(row);i+=block;
 }
}
