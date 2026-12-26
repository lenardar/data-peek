-(void)startCommands{
 sockaddr_un addr{};if(!agentAddress(addr,getpid()))return;
 int server=socket(AF_UNIX,SOCK_STREAM,0);if(server<0)return;
 unlink(addr.sun_path);
 if(::bind(server,(sockaddr*)&addr,sizeof addr)||chmod(addr.sun_path,0600)||listen(server,4)){close(server);return;}
 fcntl(server,F_SETFL,O_NONBLOCK);fcntl(server,F_SETFD,FD_CLOEXEC);
 commandSocket=str(addr.sun_path);
 commandSource=dispatch_source_create(DISPATCH_SOURCE_TYPE_READ,server,0,dispatch_queue_create("peek.commands",DISPATCH_QUEUE_SERIAL));
 dispatch_source_set_event_handler(commandSource,^{@autoreleasepool{
  int fd=accept(server,nullptr,nullptr);if(fd<0)return;
  uid_t uid;gid_t gid;if(getpeereid(fd,&uid,&gid)||uid!=getuid()){close(fd);return;}
  fcntl(fd,F_SETFL,0);fcntl(fd,F_SETFD,FD_CLOEXEC);streamOptions(fd,3);
  auto req=receiveMessage(fd);
  if(!req){close(fd);return;}
  ui(^{[self command:req descriptor:fd];});
 }});
 dispatch_source_set_cancel_handler(commandSource,^{close(server);});
 dispatch_resume(commandSource);
}
-(void)applicationWillTerminate:(NSNotification*)note{
 if(commandSource){dispatch_source_cancel(commandSource);unlink(commandSocket.fileSystemRepresentation);}
}
-(void)finishCommand:(BOOL)ok message:(S)message{
 if(!client)return;
 [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(checkCommand) object:nil];int fd=client;client=0;commandRequest=nil;commandLoad.reset();commandTask.reset();
 respond(fd,ok,message);
}
-(void)command:(NSDictionary*)req descriptor:(int)fd{
 S op=req[@"op"],path=req[@"path"],value=req[@"value"];
 if(client||busy||w.attachedSheet){respond(fd,NO,@"窗口正在执行操作，请稍后重试");return;}
 if(![op isKindOfClass:NSString.class]||![@[@"open",@"column",@"query",@"folder"] containsObject:op]||
    ![path isKindOfClass:NSString.class]||!path.isAbsolutePath||![value isKindOfClass:NSString.class]||strlen(value.UTF8String)>=16384){
  respond(fd,NO,@"请求格式不正确");return;
 }
 bool folder=[op isEqualToString:@"folder"];struct stat st{};
 if(stat(path.fileSystemRepresentation,&st)||(folder?!S_ISDIR(st.st_mode):(!S_ISREG(st.st_mode)||![dataExtensions() containsObject:path.pathExtension.lowercaseString]))){
  respond(fd,NO,@"不支持此路径");return;
 }
 [w deminiaturize:nil];[w makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
 client=fd;commandRequest=req;
 if(folder){[self browseFolder:path];commandFolder=folderGeneration;}
 else{[self load:path selection:""];commandLoad=loading;}
 [self checkCommand];
}
-(void)checkCommand{
 if(!client)return;
 if((commandLoad&&*commandLoad)||(commandTask&&*commandTask)||(!commandLoad&&commandFolder!=folderGeneration)){
  [self finishCommand:NO message:@"操作已被其他操作取代"];return;
 }
 [self performSelector:@selector(checkCommand) withObject:nil afterDelay:.2];
}
-(void)loadedCommand:(Flag)flag{
 if(!client||flag!=commandLoad)return;
 S action=commandRequest[@"op"],value=commandRequest[@"value"];
 if([action isEqualToString:@"query"]){
  tabs.selectedSegment=1;[self mode];query.stringValue=value;[self run];commandTask=task;
 }else if([action isEqualToString:@"column"]){
  int index=-1;
  for(int i=0;i<d->fields.size();i++){
   S key=str(d->fields[i].name);
   if([key isEqualToString:value]){index=i;break;}
   if([key caseInsensitiveCompare:value]==NSOrderedSame)index=index==-1?i:-2;
  }
  if(index<0){
   left=true;folderTabs.selectedSegment=1;search.stringValue=value;[self filter];[self layout];
   status.stringValue=[NSString stringWithFormat:@"未找到唯一列名 %@，请查看左侧搜索结果",value];
   [self finishCommand:NO message:status.stringValue];return;
  }
  left=true;folderTabs.selectedSegment=1;[self layout];
  syncing=true;[vars selectRowIndexes:[NSIndexSet indexSetWithIndex:index] byExtendingSelection:NO];[vars scrollRowToVisible:index];syncing=false;
  [self choose:index];commandTask=task;
 }else [self finishCommand:YES message:[NSString stringWithFormat:@"%@    %@",filename.stringValue,metaInfo.stringValue]];
}
