-(void)smoke{
 static int stage=0;static double begin=0;
 if(!begin)begin=NSProcessInfo.processInfo.systemUptime;
 if(d&&missing&&!busy&&!inspecting&&stage==0){
  NSMenuItem* op=[[[NSApp.mainMenu itemWithTitle:@"文件"] submenu] itemWithTitle:@"打开…"];
  if(!op||![op.keyEquivalent isEqualToString:@"o"]||op.action!=@selector(pick)||[metaInfo.stringValue containsString:@"·"])exit(26);
  fprintf(stderr,"File menu and metadata OK: %s\n",metaInfo.stringValue.UTF8String);
  if(!freq.enclosingScrollView.hidden||grid.numberOfColumns!=batch+1)exit(6);
  [self sidebar];if(!vars.enclosingScrollView.hidden)exit(7);
  [self sidebar];auto header=grid.headerView;auto rect=[header headerRectOfColumn:7];
  auto point=[header convertPoint:NSMakePoint(NSMidX(rect),NSMidY(rect)) toView:nil];
  auto event=^(NSEventType type){return [NSEvent mouseEventWithType:type location:point modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:w.windowNumber context:nil eventNumber:1 clickCount:1 pressure:1];};
  [header mouseDown:event(NSEventTypeLeftMouseDown)];
  fprintf(stderr,"header click: %d selected: %d height %.0f\n",inspecting,sel,header.frame.size.height);
  if(!inspecting||sel!=6)exit(8);
 }
 if(d&&missing&&!busy&&stage==3&&d->fields.size()==3399&&!inspecting)[self choose:0];
 if(d&&missing&&stage==31&&!inspecting){
  for(int i=0;i<d->fields.size();i++)if(d->fields[i].name=="qi002"){[self choose:i];stage=32;break;}
 }
 if(stage==40&&d&&d->csv&&missing&&!inspecting){
  if(grid.numberOfRows!=21||grid.numberOfColumns!=7||reader->cell(0,0,false)!="基本信息"||!toggle.hidden)exit(15);
  [self choose:2];stage=41;
 }
 if(stage==41&&report){
  if(report->total!=21)exit(16);
  tabs.selectedSegment=1;[self mode];query.stringValue=@"SELECT COUNT(*), MAX(记录数) FROM data";[self run];stage=42;
 }
 if(stage==42&&!busy){
  if(!results||results->size()!=2||results->at(1).at(0)!="21"||stod(results->at(1).at(1))!=36378)exit(17);
  fprintf(stderr,"CSV GUI verified: count=21 max=36378\n");
  if(!getenv("IMPORT_TEST"))exit(0);
  [self load:[NSFileManager.defaultManager.currentDirectoryPath stringByAppendingPathComponent:@"examples/示例.jsonl"]];stage=43;
 }
 if(stage==43&&[self isJSON]){
  if(grid.numberOfRows!=3||choice.numberOfItems!=2||tabs.segmentCount!=3)exit(18);
  [grid selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];
  expanded.insert("drugs");expanded.insert("drugs[0]");tabs.selectedSegment=2;[self mode];stage=44;
 }
 if(stage==44&&treeData){
  fprintf(stderr,"tree rows=%ld\n",treeTable.numberOfRows);
  if(treeTable.numberOfRows!=9)exit(19);
  treeSearch.stringValue=@"drugs[1].rate";[self showRecord];stage=45;
 }
 if(stage==45&&treeData){
  if(treeTable.numberOfRows!=1||treeData->lines[0].value!="0.6")exit(20);
  [choice selectItemAtIndex:1];[self changeObject];stage=46;
 }
 if(stage==46&&[self isJSON]&&d->imported->selected=="drugs"){
  if(grid.numberOfRows!=3||reader->cell(1,0,false)!="示例市甲")exit(21);
  tabs.selectedSegment=1;[self mode];query.stringValue=@"SELECT SUM(\"drugs.rate\") FROM data";[self run];stage=47;
 }
 if(stage==47&&!busy){
  if(!results||results->size()!=2||results->at(1)[0]!="2.15")exit(22);
  fprintf(stderr,"JSON tree, array and SQL verified\n");[self load:@"/tmp/peek-multi.RData"];stage=48;
 }
 if(stage==48&&d->imported&&!d->imported->json){
  if(grid.numberOfRows!=150000||choice.numberOfItems!=2||reader->cell(149999,1,false)!="乙")exit(23);
  [self choose:2];stage=49;
 }
 if(stage==49&&report){
  if(!report->full||report->total!=150000)exit(24);
  [choice selectItemAtIndex:0];[self changeObject];stage=50;
 }
 if(stage==50&&d->imported->selected=="matrixB"){
  if(grid.numberOfRows!=3||reader->cell(2,1,false)!="6")exit(25);
  fprintf(stderr,"RData 150000 rows, density and matrix switch verified\n");exit(0);
 }
 if(d&&report&&missing&&!busy){
  fprintf(stderr,"stage=%d time=%.3f footprint=%.1f MB vars=%ld grid=%ld stats=%s\n",stage,NSProcessInfo.processInfo.systemUptime-begin,footprint()/1e6,vars.numberOfRows,grid.numberOfRows,report->detail.c_str());
  if(stage==0){
   [self choose:4];stage=30;
  }else if(stage==30||stage==32){
   if(plot.hidden||!report->full)exit(10);
   auto& c=*report->full;double area=0;for(auto v:c.y)area+=v*(c.hi-c.lo)/(c.y.size()-1);
   fprintf(stderr,"curve %s area %.6f median %.3f outside %ld\n",title.stringValue.UTF8String,area,c.median,plot->curve->outside);
   if(abs(area-1)>.003)exit(11);
   if(getenv("CURVE_SHOT")){
    auto view=w.contentView;auto bounds=view.bounds;bounds.origin.x=bounds.size.width-315;bounds.size.width=315;bounds.origin.y=bounds.size.height-550;bounds.size.height=550;
    auto rep=[view bitmapImageRepForCachingDisplayInRect:bounds];[view cacheDisplayInRect:bounds toBitmapImageRep:rep];[[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@"/tmp/peek-%d.png",stage] atomically:YES];
   }
   if(stage==32){
    if(rangeB.hidden||!plot->curve->outside)exit(12);
    [rangeB performClick:nil];if(plot->curve->outside)exit(13);
    stage=40;[self load:[str(getenv("CHARLS_ROOT")) stringByAppendingPathComponent:@"2011/reports/2011_数据表清单.csv"]];[self performSelector:@selector(smoke) withObject:nil afterDelay:.05];return;
   }
   [self dismiss];search.stringValue=@"rgender";[self filter];[vars selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];stage=1;
  }else if(stage==1){
   if(!plot.hidden||freq.enclosingScrollView.hidden)exit(14);
   if(!NSIntersectsRect(grid.visibleRect,[grid rectOfColumn:sel-offset+1]))exit(9);
   fprintf(stderr,"visible %s insets %.1f\n",NSStringFromRect(grid.visibleRect).UTF8String,grid.enclosingScrollView.contentInsets.top);if(getenv("SHOT")){
    auto view=w.contentView;auto bounds=view.bounds;bounds.origin.y=bounds.size.height-380;bounds.size.height=380;
    auto rep=[view bitmapImageRepForCachingDisplayInRect:bounds];[view cacheDisplayInRect:bounds toBitmapImageRep:rep];[[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:@"/tmp/dta-layout.png" atomically:YES];
   }
   tabs.selectedSegment=1;[self mode];[self run];stage++;
  }else if(stage==2){
   fprintf(stderr,"SQL %s\n",status.stringValue.UTF8String);if(grid.numberOfRows!=4)exit(2);
   if(!writeCSV(results,[NSURL fileURLWithPath:@"/tmp/dta-peek-test.csv"]))exit(5);
   tabs.selectedSegment=0;[self mode];[self load:[str(getenv("CHARLS_ROOT")) stringByAppendingPathComponent:@"跨年份资料/Harmonized_CHARLS/Regular_Waves_Version_D/data/H_CHARLS_D_Data.dta"]];stage++;begin=0;
  }else if(d->fields.size()==3399){
   if(stage<20){[self choose:stage*155];stage++;}
   else if(stage==20){tabs.selectedSegment=1;[self mode];[self run];stage++;}
   else {fprintf(stderr,"SQL %s\n",status.stringValue.UTF8String);[self load:[str(getenv("CHARLS_ROOT")) stringByAppendingPathComponent:@"2011/data/extracted/main/biomarkers.dta"]];stage=31;}
  }
 }
 if(begin&&NSProcessInfo.processInfo.systemUptime-begin>15){fprintf(stderr,"timeout %s\n",status.stringValue.UTF8String);exit(3);}
 [self performSelector:@selector(smoke) withObject:nil afterDelay:.04];
}
