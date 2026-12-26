#pragma once
// Positions are byte offsets. Parsing one record never materializes nested arrays.
struct JSNode{
 string path,value;long pos=0,count=0;char kind=0;
 bool container()const{return kind=='['||kind=='{';}
};
inline string part(const string&name){
 string out;for(char c:name){if(c=='.'||c=='['||c==']'||c=='\\')out+='\\';out+=c;}
 return out.empty()?"\\e":out;
}
struct JSONScan{
 RecordStream s;atomic_bool*cancel;long calls=0;
 using Visit=function<void(const JSNode&)>;
 function<void(const JSNode&,int,bool)> observe;
 function<bool(const string&,int)> enter;
 JSONScan(const File&f,atomic_bool*c=nullptr):s(f),cancel(c){
  if(f.size>=3){char b[3];f.read(0,b,3);if(!memcmp(b,"\xef\xbb\xbf",3))s.pos=3;}
 }
 [[noreturn]] void fail(){throw runtime_error("JSON 格式错误，字节位置 "+to_string(s.pos+1));}
 int head(){int c;while((c=s.peek())==' '||c=='\n'||c=='\r'||c=='\t')s.pos++;return c;}
 bool eat(int c){if(head()!=c)return false;s.pos++;return true;}
 void need(int c){if(!eat(c))fail();}
 string quoted(){
  need('"');string q;bool esc=false;
  while(true){
   int c=s.peek();if(c<32)fail();s.pos++;
   if(c=='"')break;
   if(c=='\\'){esc=true;q+='\\';c=s.peek();if(c<32)fail();s.pos++;}
   q+=c;check(q.size()<=524288,"JSON 字符串超过 512 KiB");
  }
  if(!esc&&all_of(q.begin(),q.end(),[](unsigned char c){return c<128;}))return q;
  @autoreleasepool{
   S a;
   if(esc){
    auto raw="\""+q+"\"";
    id val=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytesNoCopy:raw.data() length:raw.size() freeWhenDone:NO] options:NSJSONReadingFragmentsAllowed error:nil];
    if(![val isKindOfClass:NSString.class])fail();a=val;
   }else a=[[NSString alloc]initWithBytes:q.data() length:q.size() encoding:NSUTF8StringEncoding];
   if(!a||strlen(a.UTF8String)!=[a lengthOfBytesUsingEncoding:NSUTF8StringEncoding])fail();
   return string(a.UTF8String);
  }
 }
 string number(){
  string n;
  auto take=[&]{check(n.size()<255,"数字过长");n+=s.peek();s.pos++;};
  auto digits=[&]{if(!isdigit(s.peek()))fail();while(isdigit(s.peek()))take();};
  if(s.peek()=='-')take();
  if(s.peek()=='0')take();else digits();
  if(s.peek()=='.'){take();digits();}
  if(s.peek()=='e'||s.peek()=='E'){take();if(s.peek()=='-'||s.peek()=='+')take();digits();}
  return n;
 }
 // flat visits scalar leaves and array summaries. child visits direct children.
 JSNode read(string path="",int depth=0,const Visit*flat=nullptr,const Visit*child=nullptr){
  if(!(calls++%4096))budget(cancel);
  check(depth<80&&path.size()<1800,"嵌套层次或字段路径超限");
  bool show=enter?enter(path,depth):false;int c=head();JSNode n{path,"",s.pos,0,char(c)};
  if(c=='{'||c=='['){
   s.pos++;int end=c=='{'?'}':']';
   if(!eat(end)){
    do{
     string sub;
     if(c=='{'){
      string k=quoted();need(':');
      if(child||flat||observe)sub=path+(path.empty()?"":".")+part(k);
     }else if(child||observe)sub=path+"["+to_string(n.count)+"]";
     auto el=read(sub,depth+1,c=='{'?flat:nullptr);
     if(child)(*child)(el);n.count++;
    }while(eat(','));
    need(end);
   }
   n.value=string(c=='{'?"Object (":"Array (")+to_string(n.count)+")";
  }else if(c=='"'){n.value=quoted();}
  else if(c=='n'||c=='t'||c=='f'){
   string literal=c=='n'?"null":c=='t'?"true":"false";
   for(char a:literal){if(s.peek()!=a)fail();s.pos++;}
   if(c!='n')n.value=literal;
  }else{n.kind='#';n.value=number();}
  if(observe)observe(n,depth,show);
  if(flat&&(c!='{'||!n.count))(*flat)(n);
  return n;
 }
 void each(bool lines,const function<void(long)>&fn){
  bool container=!lines&&eat('[');
  if(!container||!eat(']')){
   while(true){
    if(head()<0)fail();
    fn(s.pos);
    if(container){if(eat(']'))break;need(',');}
    else if(lines){
     long end=s.pos;bool newline=false;
     while(s.peek()>=0&&isspace(s.peek())){if(s.peek()=='\n'||s.peek()=='\r')newline=true;s.pos++;}
     if(s.peek()<0)break;if(!newline||s.pos==end)fail();
    }else break;
   }
  }
  if(head()!=-1)fail();
 }
};
inline void importJSON(File&file,Imported&meta,Temp&tmp,atomic_bool*cancel){
 meta.json=true;meta.positions=make_shared<Temp>();
 bool lines=![meta.source.pathExtension.lowercaseString isEqualToString:@"json"];
 map<string,int> ids;vector<string> names;set<string> arrays;
 // Discover union of fields, then stream values in a stable column order.
 for(int pass=0;pass<2;pass++){
  JSONScan in(file,cancel),nested(file,cancel);
  if(pass)tmp.row(names);
  in.each(lines,[&](long start){
   map<string,string> parent;long sub=-1;size_t bytes=0;
   auto add=[&](const JSNode&n,map<string,string>&fields,string key){
    if(key.empty())key="value";
    if(n.kind=='['&&!pass&&meta.selected.empty())arrays.insert(key);
    if(!ids.count(key)){
     check(!pass&&ids.size()<4096,"JSON 字段过多或文件已变化");
     ids.emplace(key,names.size());names.push_back(key);
    }
    if(n.kind!='#'&&n.kind!='n')meta.textCols.insert(ids.at(key));
    bytes+=key.size()+n.value.size()+64;check(bytes<=2097152,"记录过大，已停止解析");
    check(fields.emplace(key,n.value).second,"JSON 字段名重复或路径冲突");
   };
   JSONScan::Visit visitor=[&](const JSNode&n){
    string key=n.path.empty()?"value":n.path;
    if(n.kind=='['){
     if(!pass)arrays.insert(key);
     if(key==meta.selected)sub=n.pos;
    }
    if(key!=meta.selected)add(n,parent,key);
   };
   in.read("",0,&visitor);
   auto emit=[&](const map<string,string>&extra){
    if(!pass)return;
    vector<string> vals(names.size());
    for(auto&kv:parent)vals[ids.at(kv.first)]=kv.second;
    for(auto&kv:extra){check(!parent.count(kv.first),"展开列与原字段冲突");vals[ids.at(kv.first)]=kv.second;}
    tmp.row(vals);meta.positions->put(&start,sizeof(start));meta.count++;
   };
   if(meta.selected.empty()){emit({});return;}
   if(sub<0)return;
   nested.s.pos=sub;nested.need('[');if(nested.eat(']'))return;
   auto parentBytes=bytes;
   do{
    bytes=parentBytes;map<string,string> extra;
    JSONScan::Visit leaf=[&](const JSNode&n){add(n,extra,n.path.empty()?meta.selected:meta.selected+"."+n.path);};
    nested.read("",0,&leaf);emit(extra);
   }while(nested.eat(','));
   nested.need(']');
  });
  check(!names.empty(),"JSON 中没有记录");
 }
 check(meta.count>0,"所选数组没有可展开的元素");meta.positions->flush();
 meta.choices.assign(arrays.begin(),arrays.end());
}
