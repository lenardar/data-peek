// Directory navigation never asks the data reader to inspect a file.
-(void)setupFolder:(NSView*)p{
 folderTabs=[NSSegmentedControl segmentedControlWithLabels:@[@"文件",@"变量"] trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(switchSidebar)];
 folderTabs.selectedSegment=0;[p addSubview:folderTabs];
 folderUp=button(p,@"",self,@selector(parentFolder));folderUp.image=[NSImage imageWithSystemSymbolName:@"arrow.up" accessibilityDescription:@"上一级"];folderUp.toolTip=@"上一级";
 folderReload=button(p,@"",self,@selector(refreshFolder));folderReload.image=[NSImage imageWithSystemSymbolName:@"arrow.clockwise" accessibilityDescription:@"刷新"];folderReload.toolTip=@"刷新";
 folderName=label(p,13,true);folderName.lineBreakMode=NSLineBreakByTruncatingMiddle;
 fileSearch=[NSSearchField new];fileSearch.placeholderString=@"搜索已列出的文件名";fileSearch.delegate=self;[p addSubview:fileSearch];
 directoryQueue=dispatch_queue_create("peek.folders",DISPATCH_QUEUE_SERIAL);
 auto sc=[NSScrollView new];sc.hasVerticalScroller=YES;sc.autohidesScrollers=YES;sc.borderType=NSBezelBorder;
 files=[NSOutlineView new];files.headerView=nil;files.rowHeight=28;files.indentationPerLevel=12;
 files.allowsColumnReordering=NO;sc.documentView=files;[p addSubview:sc];
 column(files,@"文件名",220);files.columnAutoresizingStyle=NSTableViewLastColumnOnlyAutoresizingStyle;
 files.outlineTableColumn=files.tableColumns.firstObject;files.dataSource=self;files.delegate=self;
 files.target=self;files.doubleAction=@selector(activateEntry);
 folderNote=label(p,11);folderNote.textColor=NSColor.secondaryLabelColor;
}
-(void)folderLayout:(int)H{
 bool show=left&&!tree&&folderPath!=nil, browsing=show&&!folderTabs.selectedSegment;
 side.title=folderPath?@"侧栏":@"变量";folderTabs.hidden=!show;
 frame(folderTabs,10,H-85,244,30);
 if(show){
  frame(search,12,H-121,240,27);box(vars,12,38,240,H-169);
  search.hidden=vars.enclosingScrollView.hidden=browsing;
 }
 for(NSView*v in @[folderUp,folderReload,folderName,fileSearch,files.enclosingScrollView,folderNote])v.hidden=!browsing;
 if(!browsing)return;
 frame(folderUp,9,H-121,38,29);frame(folderName,51,H-117,161,21);frame(folderReload,216,H-121,38,29);
 frame(fileSearch,12,H-155,240,26);box(files,12,65,240,H-229);frame(folderNote,14,38,239,19);
}
-(void)switchSidebar{
 [self layout];[w makeFirstResponder:folderTabs.selectedSegment?search:fileSearch];
}
-(void)pickFolder{
 auto p=NSOpenPanel.openPanel;p.canChooseDirectories=YES;p.canChooseFiles=NO;p.allowsMultipleSelection=NO;p.prompt=@"打开文件夹";
 if(folderPath)p.directoryURL=[NSURL fileURLWithPath:folderPath isDirectory:YES];
 [p beginSheetModalForWindow:w completionHandler:^(NSModalResponse response){
  if(response==NSModalResponseOK)[self browseFolder:p.URL.path];
 }];
}
-(void)parentFolder{if(folderPath)[self browseFolder:folderPath.stringByDeletingLastPathComponent];}

-(void)refreshFolder{if(folderPath)[self browseFolder:folderPath];}
-(NSArray*)itemsFor:(S)parent{
 if(!parent&&matches)return matches;
 return children[parent?:folderPath]?:@[];
}
-(NSInteger)outlineView:(NSOutlineView*)view numberOfChildrenOfItem:(id)item{
 return folderPath?[self itemsFor:item].count:0;
}
-(id)outlineView:(NSOutlineView*)view child:(NSInteger)i ofItem:(id)item{
 return [self itemsFor:item][i];
}
-(BOOL)outlineView:(NSOutlineView*)view isItemExpandable:(id)item{
 return !matches&&[folderNames containsObject:item];
}
-(void)outlineViewItemDidExpand:(NSNotification*)note{
 S path=note.userInfo[@"NSObject"];
 if(!path||matches)return;
 [openPaths addObject:path];[self listDirectory:path];
}
-(void)outlineViewItemDidCollapse:(NSNotification*)note{
 S path=note.userInfo[@"NSObject"];
 if(path&&!restoring&&!matches)[openPaths removeObject:path];
}
-(void)filterFiles{
 if(!folderPath)return;
 S needle=fileSearch.stringValue;
 restoring=true;
 if(needle.length){
  auto found=[NSMutableArray array];
  for(NSArray *paths in children.allValues)for(S path in paths)
   if([path.lastPathComponent localizedCaseInsensitiveContainsString:needle])[found addObject:path];
  matches=[found sortedArrayUsingSelector:@selector(localizedStandardCompare:)];
 }else matches=nil;
 S selected=[files itemAtRow:files.selectedRow];
 [files reloadData];
 if(!matches){
  for(NSInteger r=0;r<files.numberOfRows;r++){
   S path=[files itemAtRow:r];
   if([openPaths containsObject:path]&&[folderNames containsObject:path]){
    [files expandItem:path];[self listDirectory:path];
   }
  }
 }
 restoring=false;
 NSInteger idx=selected?[files rowForItem:selected]:-1;
 if(idx>=0)[files selectRowIndexes:[NSIndexSet indexSetWithIndex:idx] byExtendingSelection:NO];else [files deselectAll:nil];
 if(folderLimited)folderNote.stringValue=@"已达目录预览上限，请打开子目录";
 else if(matches)folderNote.stringValue=[NSString stringWithFormat:@"%lu 个匹配项",matches.count];
 else folderNote.stringValue=entryCount?@"展开目录，双击文件打开":@"此文件夹为空";
}
-(void)browseFolder:(S)path{
 if(tree){tabs.selectedSegment=0;[self mode];}
 if(![folderPath isEqualToString:path]){
  fileSearch.stringValue=@"";openPaths=[NSMutableSet set];
 }
 ++folderGeneration;folderPath=path;entryCount=0;folderLimited=false;
 children=[NSMutableDictionary dictionary];folderNames=[NSMutableSet set];dataNames=[NSMutableSet set];reading=[NSMutableSet set];
 folderName.stringValue=path.lastPathComponent;folderName.toolTip=path;
 folderUp.enabled=![path isEqualToString:@"/"];folderTabs.selectedSegment=0;left=true;
 [self filterFiles];[self layout];[w makeFirstResponder:files];
 if(!d)filename.stringValue=@"从左侧双击打开数据文件";
 [self listDirectory:path];
}
-(void)listDirectory:(S)path{
 if(children[path]||[reading containsObject:path])return;
 [reading addObject:path];auto ticket=folderGeneration;
 folderNote.stringValue=@"正在列出文件名…";
 NSUInteger remaining=20000-entryCount;
 dispatch_async(directoryQueue,^{@autoreleasepool{
  auto names=[NSMutableArray array];auto folders=[NSMutableSet set];auto regular=[NSMutableSet set];
  DIR *dir=opendir(path.fileSystemRepresentation);int err=dir?0:errno;bool limited=false;
  while(dir){
   errno=0;auto e=readdir(dir);if(!e){err=errno;break;}
   if(e->d_name[0]=='.')continue;
   if(names.count>=remaining||(!(names.count%512)&&footprint()>142000000)){limited=true;break;}
   @autoreleasepool{
    S name=[NSFileManager.defaultManager stringWithFileSystemRepresentation:e->d_name length:e->d_namlen];if(!name)continue;
    bool isDir=e->d_type==DT_DIR,isFile=e->d_type==DT_REG;
    if(e->d_type==DT_UNKNOWN){
     struct stat st{};if(!fstatat(dirfd(dir),e->d_name,&st,AT_SYMLINK_NOFOLLOW)){isDir=S_ISDIR(st.st_mode);isFile=S_ISREG(st.st_mode);}
    }
    S child=[path stringByAppendingPathComponent:name];
    if(isDir)[folders addObject:child];else if(isFile&&[dataExtensions() containsObject:name.pathExtension.lowercaseString])[regular addObject:child];
    [names addObject:child];
   }
  }
  if(dir)closedir(dir);
  [names sortUsingComparator:^NSComparisonResult(S a,S b){
   BOOL first=[folders containsObject:a],second=[folders containsObject:b];
   if(first!=second)return first?NSOrderedAscending:NSOrderedDescending;
   return [a localizedStandardCompare:b];
  }];
  ui(^{
   if(ticket!=folderGeneration)return;
   [reading removeObject:path];
   bool requested=client&&!commandLoad&&ticket==commandFolder&&[path isEqualToString:folderPath];
   if(err){folderNote.stringValue=@"无法读取目录，请检查磁盘或权限";if(requested)[self finishCommand:NO message:folderNote.stringValue];return;}
   if(names.count>20000-entryCount){folderLimited=true;folderNote.stringValue=@"已达目录预览上限";return;}
   folderLimited|=limited;entryCount+=names.count;children[path]=names;
   [folderNames unionSet:folders];[dataNames unionSet:regular];
   [self filterFiles];
   if(requested)[self finishCommand:YES message:[NSString stringWithFormat:@"%@    %lu 项",folderName.stringValue,names.count]];
   if(!names.count&&!folderLimited)folderNote.stringValue=@"此文件夹为空";
  });
 }});
}
-(NSView*)outlineView:(NSOutlineView*)view viewForTableColumn:(NSTableColumn*)col item:(id)item{
 auto cell=(NSTableCellView*)[files makeViewWithIdentifier:@"entry" owner:nil];
 if(!cell){
  cell=[[NSTableCellView alloc]initWithFrame:NSMakeRect(0,0,220,29)];cell.identifier=@"entry";
  auto icon=[NSImageView new];frame(icon,3,6,17,17);[cell addSubview:icon];cell.imageView=icon;
  auto text=label(cell);frame(text,28,4,189,21);text.autoresizingMask=NSViewWidthSizable;text.lineBreakMode=NSLineBreakByTruncatingMiddle;cell.textField=text;
 }
 S name=[item lastPathComponent];BOOL folder=[folderNames containsObject:item],supported=[dataNames containsObject:item];
 cell.imageView.image=[NSImage imageWithSystemSymbolName:folder?@"folder.fill":supported?@"tablecells":@"doc" accessibilityDescription:folder?@"文件夹":@"文件"];
 cell.imageView.contentTintColor=folder?NSColor.systemBlueColor:supported?accent():NSColor.tertiaryLabelColor;
 cell.textField.stringValue=name;cell.textField.textColor=(folder||supported)?NSColor.labelColor:NSColor.tertiaryLabelColor;
 cell.toolTip=item;return cell;
}
-(void)activateEntry{
 NSInteger r=files.clickedRow;if(r>=0)[self openEntry:[files itemAtRow:r]];
}
-(void)openEntry:(S)path{
 if([folderNames containsObject:path]){
  if(matches){fileSearch.stringValue=@"";[openPaths addObject:path];[self filterFiles];}
  else if([files isItemExpanded:path])[files collapseItem:path];else [files expandItem:path];
 }else if([dataNames containsObject:path])[self load:path];
 else status.stringValue=@"此文件仅供查看名称，暂不支持预览";
}
