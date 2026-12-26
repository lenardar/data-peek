#pragma once
struct TreeLine{
 string path,name,value,type;int depth;long pos;
};
struct TreePage{
 vector<TreeLine> lines;long hits=0;
 TreePage(const Imported&m,long row,S filter,const set<string>&open,long page,atomic_bool&stop){
  File src(m.source);JSONScan js(src,&stop);js.s.pos=m.record(row);
  long hiddenAt=1000,skip=page*150;
  // Match across collapsed branches; the display pass uses the original byte order.
  js.enter=[&](const string&path,int depth){
   if(depth<=hiddenAt)hiddenAt=1000;
   bool show=depth<=hiddenAt;
   if(show&&depth&&!open.count(path))hiddenAt=depth;
   if(show&&depth&&!filter.length){long i=hits++;show=i>=skip&&i<skip+150;}
   return show;
  };
  size_t bytes=0;
  js.observe=[&](const JSNode&n,int depth,bool show){
   if(!depth&&n.container())return;
   if(filter.length){
    @autoreleasepool{
     if(![str(n.path) localizedCaseInsensitiveContainsString:filter]&&![str(n.value) localizedCaseInsensitiveContainsString:filter])return;
    }
    long i=hits++;if(i<skip||i>=skip+150)return;
   }else if(!show)return;
   else if(!depth)hits++;
   // Children complete before their parent. Keep only the requested page in byte order.
   string key=n.path.empty()?"$":n.path;
   string type=n.kind=='['?"数组":n.kind=='{'?"对象":n.kind=='#'?"数值":n.kind=='"'?"文本":n.kind=='n'?"空值":"布尔";
   string text=n.kind=='n'?"null":n.value;
   if(text.size()>2048){text.resize(2048);while(text.size()&&!str(text).length)text.pop_back();text+="…";}
   string label=filter.length?key:string(min(16,max(0,depth-1))*3,' ')+
    (n.container()?(open.count(n.path)?"▾  ":"▸  "):"    ")+key;
   bytes+=label.size()+text.size()+key.size()+128;
   check(bytes<5000000,"树形页过大，请搜索更具体的字段");
   lines.push_back({key,label,text,type,depth,n.pos});
  };
  js.read();
  sort(lines.begin(),lines.end(),[](auto&a,auto&b){return a.pos<b.pos;});

 }
};
