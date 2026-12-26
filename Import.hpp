#pragma once
#include <functional>
#include <zlib.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <charconv>

struct Temp {
 FILE* fp=tmpfile();
 Temp(){check(fp,"无法创建临时缓存");}
 Temp(const Temp&)=delete;
 ~Temp(){if(fp)fclose(fp);}
 long written=0;
 void put(const void*p,size_t n){
  written+=n;check(written<=2147483648L,"缓存超过 2 GiB，已停止读取");
  check(fwrite(p,1,n,fp)==n,"临时空间不足");}
 void flush(){check(!fflush(fp),"无法写入缓存");}
 void attach(File& f){
  flush();int newfd=dup(fileno(fp));check(newfd>=0);close(f.fd);f.fd=newfd;f.size=ftell(fp);
 }
 void row(const vector<string>&v){
  string out;
  for(auto &s:v){
   if(out.size())out+=',';
   out+='"';for(char c:s){if(c=='"')out+='"';out+=c;}out+='"';
   check(out.size()<2097148,"单条记录超过 2 MiB");
  }
  out+='\n';put(out.data(),out.size());
 }
};
inline void budget(atomic_bool*cancel){
 check(!cancel||!*cancel,"已取消");
 task_vm_info_data_t vm{};mach_msg_type_number_t len=TASK_VM_INFO_COUNT;
 task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&vm,&len);
 check(vm.phys_footprint<143000000&&vm.resident_size<185000000,"已暂停导入，避免超过内存预算");
}
struct Imported {
 S source;long original=0;
 bool json=false;
 vector<string> choices;
 string selected;
 set<int> textCols;
 shared_ptr<Temp> positions;
 long count=0;
 long record(long r)const{
  long p;check(r>=0&&r<count&&pread(fileno(positions->fp),&p,sizeof(p),r*sizeof(p))==sizeof(p));return p;
 }
};
#include "JSON.hpp"
#include "RData.hpp"

inline bool exportImported(const File& file, S path){
 S pattern=[path.stringByDeletingLastPathComponent stringByAppendingPathComponent:@".datapeek.XXXXXX"];
 string tmp=pattern.fileSystemRepresentation;int fd=mkstemp(tmp.data());if(fd<0)return false;
 bool ok=false;
 try{
  auto put=[&](const char*p,long n){while(n){long k=write(fd,p,n);check(k>0);p+=k;n-=k;}};
  put("\xef\xbb\xbf",3);vector<char> b(262144);
  for(long at=0;at<file.size;at+=b.size()){
   long n=min<long>(b.size(),file.size-at);file.read(at,b.data(),n);put(b.data(),n);
  }
  ok=fsync(fd)==0;
 }catch(...){}
 if(close(fd))ok=false;
 if(ok&&rename(tmp.c_str(),path.fileSystemRepresentation)==0)return true;
 unlink(tmp.c_str());return false;
}
