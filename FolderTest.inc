-(void)testFolder{
 static int phase=0,tries=0;
 S base=[str(getenv("CHARLS_ROOT")) stringByAppendingPathComponent:@"2011"],data=[base stringByAppendingPathComponent:@"data"],docs=[base stringByAppendingPathComponent:@"docs"],extracted=[data stringByAppendingPathComponent:@"extracted"],main=[extracted stringByAppendingPathComponent:@"main"],file=[main stringByAppendingPathComponent:@"demographic_background.dta"];
 if(++tries>160){fprintf(stderr,"timeout phase %d %s\n",phase,folderNote.stringValue.UTF8String);exit(31);}
 if(!phase){[self browseFolder:base];phase++;}
 else if(phase==1&&children[base]){
  if(d||loading||children.count!=1)exit(32);
  [files expandItem:[files itemAtRow:[files rowForItem:data]]];phase++;
 }else if(phase==2&&children[data]){
  [files expandItem:[files itemAtRow:[files rowForItem:docs]]];phase++;
 }else if(phase==3&&children[docs]){
  if(![files isItemExpanded:data]||![files isItemExpanded:docs])exit(33);
  [files expandItem:[files itemAtRow:[files rowForItem:extracted]]];phase++;
 }else if(phase==4&&children[extracted]){
  [files expandItem:[files itemAtRow:[files rowForItem:main]]];phase++;
 }else if(phase==5&&children[main]){
  NSInteger idx=[files rowForItem:file];if(idx<0||children.count!=5||children[[data stringByAppendingPathComponent:@"raw"]])exit(34);
  [files selectRowIndexes:[NSIndexSet indexSetWithIndex:idx] byExtendingSelection:NO];
  if(d||loading||reader)exit(35);
  [files collapseItem:data];if([files rowForItem:file]>=0||![files isItemExpanded:docs])exit(36);
  [files expandItem:data];
  fileSearch.stringValue=@"demographic";[self filterFiles];if(files.numberOfRows!=1)exit(37);
  fileSearch.stringValue=@"";[self filterFiles];if([files rowForItem:file]<0)exit(38);
  fprintf(stderr,"five directory listings; selection did not start data load\n");
  [self openEntry:file];phase++;
 }else if(phase==6&&d&&missing){
  if(d->rows!=17705||vars.numberOfRows!=118)exit(39);
  folderTabs.selectedSegment=1;[self switchSidebar];if(vars.enclosingScrollView.hidden)exit(40);
  folderTabs.selectedSegment=0;[self switchSidebar];if([files rowForItem:file]<0)exit(41);
  [self browseFolder:[str(getenv("CHARLS_ROOT")) stringByAppendingPathComponent:@"2013"]];phase++;
 }else if(phase==7&&children[folderPath]){
  if(d->rows!=17705||![filename.toolTip isEqualToString:file])exit(42);
  fprintf(stderr,"folder switch retained current table, checks OK\n");exit(0);
 }
 [self performSelector:@selector(testFolder) withObject:nil afterDelay:.07];
}
