#pragma once
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/file.h>
#include <sys/ucred.h>
#include <sys/stat.h>
#include <sys/un.h>

// Only the local user's private macOS temporary directory is used for IPC.
static S agentDirectory(){
 char temp[PATH_MAX];if(!confstr(_CS_DARWIN_USER_TEMP_DIR,temp,sizeof temp))return nil;
 struct stat st{};if(stat(temp,&st)||st.st_uid!=getuid()||(st.st_mode&0022))return nil;
 return [NSString stringWithUTF8String:temp];
}
static bool agentAddress(sockaddr_un&addr,pid_t pid){
 S path=[agentDirectory() stringByAppendingPathComponent:[NSString stringWithFormat:@"datapeek-%d.sock",pid]];
 if(!path)return false;
 addr.sun_family=AF_UNIX;addr.sun_len=sizeof addr;
 return strlcpy(addr.sun_path,path.fileSystemRepresentation,sizeof addr.sun_path)<sizeof addr.sun_path;
}
static void streamOptions(int fd,int timeout){
 int one=1;setsockopt(fd,SOL_SOCKET,SO_NOSIGPIPE,&one,sizeof one);
 timeval t{timeout,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t);
 setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&t,sizeof t);
}
static bool transmit(int fd,NSData*payload){
 const char*p=(const char*)payload.bytes;size_t n=payload.length;
 while(n){auto k=send(fd,p,n,0);if(k<0&&errno==EINTR)continue;if(k<=0)return false;p+=k;n-=k;}
 return true;
}
static NSDictionary* receiveMessage(int fd){
 NSMutableData*bytes=[NSMutableData data];char b[4096];
 while(true){ssize_t n=recv(fd,b,sizeof b,0);if(n<0&&errno==EINTR)continue;if(n<0||bytes.length+n>65536)return nil;if(n==0)break;[bytes appendBytes:b length:n];}
 if(!bytes.length)return nil;
 id value=[NSJSONSerialization JSONObjectWithData:bytes options:0 error:nil];
 return [value isKindOfClass:NSDictionary.class]?value:nil;
}
static void respond(int fd,BOOL ok,S message){
 NSData*payload=[NSJSONSerialization dataWithJSONObject:@{@"ok":@(ok),@"message":message?:@"",@"pid":@(getpid())} options:0 error:nil];
 transmit(fd,payload);close(fd);
}
static int findViewer(){
 NSBundle*own=NSBundle.mainBundle;
 for(NSRunningApplication*app in [NSRunningApplication runningApplicationsWithBundleIdentifier:own.bundleIdentifier]){
  pid_t pid=app.processIdentifier;if(pid==getpid()||![app.bundleURL.path.stringByResolvingSymlinksInPath isEqualToString:own.bundlePath.stringByResolvingSymlinksInPath])continue;
  sockaddr_un addr{};if(!agentAddress(addr,pid))continue;
  int fd=socket(AF_UNIX,SOCK_STREAM,0);if(fd<0)continue;
  if(!connect(fd,(sockaddr*)&addr,sizeof addr)){
   uid_t uid;gid_t gid;pid_t peer=0;socklen_t len=sizeof peer;
   if(!getpeereid(fd,&uid,&gid)&&uid==getuid()&&!getsockopt(fd,SOL_LOCAL,LOCAL_PEERPID,&peer,&len)&&peer==pid)return fd;
  }
  close(fd);
 }
 return -1;
}
static int runClient(NSArray<NSString*>*args){
 auto usage=[]{
  puts("Data Peek\n  datapeek open FILE [--column NAME]\n  datapeek open DIRECTORY\n  datapeek query FILE 'SELECT ... FROM data'");};
 if(args.count==2||(args.count==3&&[args[2] isEqualToString:@"--help"])){usage();return 0;}
 bool inspect=args.count==6&&[args[2] isEqualToString:@"open"]&&[args[4] isEqualToString:@"--column"];
 bool sql=args.count==5&&[args[2] isEqualToString:@"query"];
 if(!inspect&&!sql&&!(args.count==4&&[args[2] isEqualToString:@"open"])){usage();return 2;}
 S path=args[3].stringByExpandingTildeInPath;
 if(!path.isAbsolutePath)path=[NSFileManager.defaultManager.currentDirectoryPath stringByAppendingPathComponent:path];
 path=path.stringByResolvingSymlinksInPath;
 BOOL directory=NO;
 if(![NSFileManager.defaultManager fileExistsAtPath:path isDirectory:&directory]||![NSFileManager.defaultManager isReadableFileAtPath:path]){fprintf(stderr,"路径不存在或不可读\n");return 2;}
 if((directory&&(inspect||sql))||(!directory&&![dataExtensions() containsObject:path.pathExtension.lowercaseString])){fprintf(stderr,"请选择支持的数据文件。目录只支持 open。\n");return 2;}
 S value=(inspect||sql)?args.lastObject:@"";
 if((inspect||sql)&&(!value.length||strlen(value.UTF8String)>=16384)){fprintf(stderr,"列名或查询为空或过长\n");return 2;}
 NSDictionary*request=@{@"op":sql?@"query":inspect?@"column":directory?@"folder":@"open",@"path":path,@"value":value};
 S lockPath=[agentDirectory() stringByAppendingPathComponent:@"datapeek-client.lock"];
 if(!lockPath)return 1;
 int lock=open(lockPath.fileSystemRepresentation,O_RDWR|O_CREAT|O_NOFOLLOW,0600);
 if(lock<0||flock(lock,LOCK_EX)){perror("datapeek");return 1;}
 int fd=findViewer();
 if(fd<0){
  NSTask*launch=[NSTask new];launch.executableURL=[NSURL fileURLWithPath:@"/usr/bin/open"];
  launch.arguments=@[@"-n",NSBundle.mainBundle.bundlePath];
  if(![launch launchAndReturnError:nil])return 1;[launch waitUntilExit];if(launch.terminationStatus)return 1;
  for(int i=0;i<150&&fd<0;i++){@autoreleasepool{usleep(80000);fd=findViewer();}}
 }
 if(fd<0){fprintf(stderr,"无法连接 Data Peek 窗口\n");return 1;}
 streamOptions(fd,180);
 if(!transmit(fd,[NSJSONSerialization dataWithJSONObject:request options:0 error:nil])){fprintf(stderr,"发送失败\n");return 1;}
 shutdown(fd,SHUT_WR);auto response=receiveMessage(fd);close(fd);close(lock);
 if(!response){fprintf(stderr,"窗口已关闭或等待响应超时\n");return 1;}
 BOOL ok=[response[@"ok"] boolValue];
 fprintf(ok?stdout:stderr,"%s\n",[response[@"message"] UTF8String]);
 return ok?0:1;
}
