#import <Cocoa/Cocoa.h>
#include "Query.hpp"
#include "Tree.hpp"
using Rows=vector<vector<string>>;
static BOOL writeCSV(shared_ptr<Rows> rows,NSURL*path){
   string out="\xef\xbb\xbf";for(auto&row:*rows){bool first=true;for(auto&s:row){if(!first)out+=",";first=false;out+="\"";for(char c:s){if(c=='"')out+='"';out+=c;}out+="\"";}out+="\r\n";}
   return [[NSData dataWithBytesNoCopy:out.data() length:out.size() freeWhenDone:NO] writeToURL:path atomically:YES];
}
using Flag=shared_ptr<atomic_bool>;
static void ui(dispatch_block_t b){dispatch_async(dispatch_get_main_queue(),b);}
static NSTextField* label(NSView*p,int size=13,bool bold=false){
 auto l=[NSTextField labelWithString:@""];l.font=[NSFont systemFontOfSize:size weight:bold?NSFontWeightSemibold:NSFontWeightRegular];l.lineBreakMode=NSLineBreakByTruncatingTail;[p addSubview:l];return l;
}
static NSButton* button(NSView*p,S name,id target,SEL action){
 auto b=[NSButton buttonWithTitle:name target:target action:action];[p addSubview:b];return b;
}
static NSTableView* table(NSView*p,id owner){
 auto s=[NSScrollView new];s.hasVerticalScroller=YES;s.hasHorizontalScroller=YES;s.autohidesScrollers=YES;s.borderType=NSBezelBorder;
 auto t=[NSTableView new];t.rowHeight=25;t.usesAlternatingRowBackgroundColors=YES;t.delegate=owner;t.dataSource=owner;t.columnAutoresizingStyle=NSTableViewNoColumnAutoresizing;t.allowsColumnReordering=NO;
 s.documentView=t;[p addSubview:s];return t;
}
static void column(NSTableView*t,S name,int w){
 auto c=[[NSTableColumn alloc]initWithIdentifier:@(t.numberOfColumns).stringValue];c.title=name;c.width=w;c.minWidth=44;[t addTableColumn:c];
}
static void frame(NSView*v,int x,int y,int w,int h){v.frame=NSMakeRect(x,y,w,h);}
static void box(NSTableView*t,int x,int y,int w,int h){frame(t.enclosingScrollView,x,y,w,h);}
static void clearCols(NSTableView*t){for(NSTableColumn*c in t.tableColumns.copy)[t removeTableColumn:c];}
static S pct(long x,long n){return n?[NSString stringWithFormat:@"%.2f%%",100.0*x/n]:@"—";}
#include "Views.inc"
#include "Density.inc"
static string shortStat(double x){return concise(x).UTF8String;}
struct Report{
 shared_ptr<Curve> full,focus;
 Rows rows;string detail;long total=0;
 Report(const DataSet&d,int i,atomic_bool&stop){
  Stats a;a.scan(d,i,stop);if(stop)return;
  auto&f=d.fields[i];long n=total=a.valid;
  string info="有效 "+to_string(n)+"     缺失 "+to_string(d.rows-n)+" ("+pct(d.rows-n,d.rows).UTF8String+")";
  auto add=[&](string name,long count){
   rows.push_back({name,to_string(count),pct(count,n).UTF8String});

  };
  if(!n){detail=info;return;}
  if(f.text()){
   if(a.capped){detail=info+"    类别过多，已暂停频数统计";return;}
   vector<pair<string,int>> v(a.strings.begin(),a.strings.end());
   partial_sort(v.begin(),v.begin()+min<size_t>(500,v.size()),v.end(),[](auto&a,auto&b){return a.second>b.second;});
   for(auto&x:v){if(rows.size()==500)break;add(x.first,x.second);}
   detail=info+"\n"+to_string(v.size())+" 类"+(v.size()>500?"（显示前 500）":"");return;
  }
  long distinct=0;
  if(!a.capped)for(long j=0;j<n;j++)distinct+=(!j||a.nums[j]!=a.nums[j-1]);
  detail=info+(a.capped?"":"\n唯一值 "+to_string(distinct));
  auto labels=d.labels.find(f.key);
  bool categories=labels!=d.labels.end()&&labels->second.size()>=distinct/2;
  if(!a.capped&&(distinct<=60||(categories&&distinct<=2000))){
   for(long j=0;j<n;){long k=j+1;double x=a.nums[j];while(k<n&&a.nums[k]==x)k++;
    string l=d.label(i,x);if(l.find(fmt(x)+" ")==0)l=l.substr(fmt(x).size()+1);add(fmt(x)+(l.empty()?(f.key.empty()?"":"   未标注"):"    "+l),k-j);j=k;}
  }else{
   detail+="\n均值 "+shortStat(a.mean)+"    标准差 "+(n>1?shortStat(sqrt(a.m2/(n-1))):"—");
   detail+="\n最小 "+shortStat(a.lo)+"    最大 "+shortStat(a.hi);
   if(a.capped){detail+="    超过 50 万有效值，略去分位数与分布";return;}
   detail+="\nP25 "+shortStat(a.quant(.25))+"    中位 "+shortStat(a.quant(.5))+"    P75 "+shortStat(a.quant(.75));
   double q1=a.quant(.25),q3=a.quant(.75),med=a.quant(.5),iqr=q3-q1,sd=sqrt(a.m2/(n-1));
   double bw=.9*min(sd,iqr>0?iqr/1.349:sd)*pow(double(n),-.2);
   full=make_shared<Curve>();
   full->compute(a.nums,a.lo-3*bw,a.hi+3*bw,bw,med,stop);
   if(full->y.empty()){full.reset();return;}
   double l=max(a.lo-3*bw,q1-3*iqr),r=min(a.hi+3*bw,q3+3*iqr);
   if(iqr>0&&r-l<.70*(a.hi-a.lo)){
    focus=make_shared<Curve>();focus->compute(a.nums,l,r,bw,med,stop);
    if(focus->y.empty()||!focus->outside)focus.reset();
   }
  }
 }
};
#include <dirent.h>
static NSArray* dataExtensions(){static NSArray* list=@[@"dta",@"csv",@"tsv",@"txt",@"json",@"jsonl",@"ndjson",@"rdata",@"rda",@"rds"];return list;}
#include "Agent.hpp"
@interface Peek:NSObject<NSApplicationDelegate,NSWindowDelegate,NSOutlineViewDelegate,NSOutlineViewDataSource,NSTableViewDelegate,NSTableViewDataSource,NSSearchFieldDelegate>{
 dispatch_source_t commandSource;S commandSocket;NSDictionary*commandRequest;int client;Flag commandLoad,commandTask;NSUInteger commandFolder;
 NSSegmentedControl*folderTabs;NSButton *folderUp,*folderReload;NSTextField *folderName,*folderNote;
 NSSearchField*fileSearch;NSOutlineView*files;S folderPath;NSArray *matches;
 NSMutableDictionary<NSString*,NSArray*>*children;
 NSMutableSet *folderNames,*dataNames,*reading,*openPaths;
 NSUInteger folderGeneration,entryCount;bool restoring,folderLimited;dispatch_queue_t directoryQueue;
 NSPopUpButton*choice;NSButton *whole,*older,*newer,*copyPath,*collapse;
 NSTableView*treeTable;NSSearchField*treeSearch;NSTextField*recordField;NSMenu*arrayMenu;
 S selectedPath;bool tree;long treePage,recordRow;Flag treeFlag;set<string> expanded;shared_ptr<TreePage>treeData;
 DensityView*plot;NSButton*rangeB;
 bool left,inspecting,syncing;NSButton *side,*closeB;NSTextField *descriptionL,*dist;
 NSWindow*w;NSButton *prev,*next,*toggle,*execute,*save,*cancel;
 NSSegmentedControl* tabs;NSSearchField*search;NSTextField *title,*summary,*status,*query,*page,*filename,*metaInfo,*hint;
 NSTableView *vars,*freq,*grid;
 shared_ptr<DataSet>d;unique_ptr<Reader>reader;shared_ptr<Report>report;shared_ptr<Rows>results;
 vector<int> visible;shared_ptr<vector<int>> missing;
 int sel,offset;bool sql,busy;dispatch_queue_t queue;Flag scan,task,loading;S pending;
}
@end
@implementation Peek
#include "Agent.inc"
#include "ImportUI.inc"
#include "Folder.inc"
#ifdef SMOKE
#include "Smoke.inc"
#include "FolderTest.inc"
#endif
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app{return YES;}
-(BOOL)application:(NSApplication*)app openFile:(S)path{if(w)[self load:path];else pending=path;return YES;}
-(void)applicationDidFinishLaunching:(NSNotification*)note{
 left=true;queue=dispatch_queue_create("peek.io",DISPATCH_QUEUE_SERIAL);
 auto main=[NSMenu new];auto root=[main addItemWithTitle:@"Data Peek" action:nil keyEquivalent:@""];
 root.submenu=[NSMenu new];
 auto fileMenu=[main addItemWithTitle:@"文件" action:nil keyEquivalent:@""];
 fileMenu.submenu=[[NSMenu alloc]initWithTitle:@"文件"];
 auto item=[fileMenu.submenu addItemWithTitle:@"打开…" action:@selector(pick) keyEquivalent:@"o"];item.target=self;
 auto folderItem=[fileMenu.submenu addItemWithTitle:@"打开文件夹…" action:@selector(pickFolder) keyEquivalent:@"o"];
 folderItem.target=self;folderItem.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;
 [fileMenu.submenu addItem:NSMenuItem.separatorItem];
 [fileMenu.submenu addItemWithTitle:@"关闭窗口" action:@selector(performClose:) keyEquivalent:@"w"];
 [root.submenu addItemWithTitle:@"退出" action:@selector(terminate:) keyEquivalent:@"q"];
 auto edit=[main addItemWithTitle:@"编辑" action:nil keyEquivalent:@""];edit.submenu=[NSMenu new];
 for(S k in @[@"cut:",@"copy:",@"paste:",@"selectAll:"])[edit.submenu addItemWithTitle:@{@"cut:":@"剪切",@"copy:":@"复制",@"paste:":@"粘贴",@"selectAll:":@"全选"}[k] action:NSSelectorFromString(k) keyEquivalent:@{@"cut:":@"x",@"copy:":@"c",@"paste:":@"v",@"selectAll:":@"a"}[k]];
 NSApp.mainMenu=main;
 w=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,1250,755) styleMask:15 backing:NSBackingStoreBuffered defer:NO];w.title=@"Data Peek";w.contentMinSize=NSMakeSize(960,570);w.releasedWhenClosed=NO;
 auto p=w.contentView;filename=label(p,14,true);filename.stringValue=@"按 ⌘O 打开数据文件";filename.lineBreakMode=NSLineBreakByTruncatingMiddle;
 metaInfo=label(p,12);metaInfo.font=[NSFont monospacedDigitSystemFontOfSize:12 weight:NSFontWeightRegular];metaInfo.textColor=NSColor.secondaryLabelColor;
 tabs=[NSSegmentedControl segmentedControlWithLabels:@[@"数据表",@"SQL"] trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(mode)];tabs.selectedSegment=0;[p addSubview:tabs];
 search=[NSSearchField new];search.placeholderString=@"搜索变量名或标签";search.delegate=self;[p addSubview:search];
 side=button(p,@"变量",self,@selector(sidebar));side.image=[NSImage imageWithSystemSymbolName:@"sidebar.left" accessibilityDescription:@"变量栏"];side.imagePosition=NSImageLeading;side.buttonType=NSButtonTypePushOnPushOff;
 closeB=button(p,@"",self,@selector(dismiss));closeB.image=[NSImage imageWithSystemSymbolName:@"xmark" accessibilityDescription:@"关闭分布"];closeB.bordered=NO;
 descriptionL=label(p,12);descriptionL.textColor=NSColor.secondaryLabelColor;descriptionL.maximumNumberOfLines=2;descriptionL.lineBreakMode=NSLineBreakByWordWrapping;
 dist=label(p,12,true);dist.stringValue=@"取值分布                         频数  /  有效占比";
 vars=table(p,self);column(vars,@"变量 / 标签",158);column(vars,@"缺失率",64);vars.rowHeight=42;
 title=label(p,17,true);summary=label(p);summary.maximumNumberOfLines=6;summary.lineBreakMode=NSLineBreakByWordWrapping;summary.font=[NSFont monospacedDigitSystemFontOfSize:12 weight:0];
 plot=[DensityView new];[p addSubview:plot];
 rangeB=[NSButton checkboxWithTitle:@"全范围" target:self action:@selector(showCurve)];[p addSubview:rangeB];
 freq=table(p,self);column(freq,@"",270);freq.headerView=nil;freq.rowHeight=42;freq.usesAlternatingRowBackgroundColors=NO;freq.selectionHighlightStyle=NSTableViewSelectionHighlightStyleNone;
 prev=button(p,@"‹",self,@selector(back));next=button(p,@"›",self,@selector(forward));page=label(p,12,true);
 toggle=[NSButton checkboxWithTitle:@"显示取值标签" target:self action:@selector(redraw)];[p addSubview:toggle];
 query=[NSTextField textFieldWithString:@""];query.font=[NSFont monospacedSystemFontOfSize:13 weight:0];query.target=self;query.action=@selector(run);[p addSubview:query];
 execute=button(p,@"运行 ↵",self,@selector(run));save=button(p,@"导出 CSV",self,@selector(exportCSV));cancel=button(p,@"停止",self,@selector(stop));
 hint=label(p,12);hint.stringValue=@"只读 SELECT  ·  表名 data  ·  缺失为 NULL  ·  双击左侧插入列名     最多预览 1,000 行";hint.textColor=NSColor.secondaryLabelColor;
 grid=table(p,self);grid.headerView=[[ClickHeader alloc]initWithFrame:grid.headerView.frame];grid.gridStyleMask=NSTableViewSolidVerticalGridLineMask|NSTableViewSolidHorizontalGridLineMask;grid.gridColor=[NSColor.labelColor colorWithAlphaComponent:.10];grid.rowHeight=24;grid.intercellSpacing=NSMakeSize(10,1);grid.usesAlternatingRowBackgroundColors=NO;
 page.alignment=NSTextAlignmentRight;prev.toolTip=@"上一组列";next.toolTip=@"下一组列";status=label(p,12);status.textColor=NSColor.secondaryLabelColor;
 [self setupImports:p];[self setupFolder:p];
 w.contentView.wantsLayer=YES;w.contentView.layer.backgroundColor=NSColor.windowBackgroundColor.CGColor;w.delegate=self;[self layout];[w center];[w makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
#ifndef SMOKE
 [self startCommands];
#endif
 auto args=NSProcessInfo.processInfo.arguments;
 if(pending)[self load:pending];else if(args.count>1&&([dataExtensions() containsObject:[args[1] pathExtension].lowercaseString]||[args[1] hasPrefix:@"/"]))[self load:args[1]];
 vars.target=self;vars.doubleAction=@selector(insertName);
#ifdef SMOKE
 if(getenv("FOLDER_TEST"))[self testFolder];else [self smoke];
#endif
}
-(void)windowDidResize:(NSNotification*)n{[self layout];}
-(void)showCurve{
 plot->curve=report?(report->focus&&!rangeB.state?report->focus:report->full):nullptr;
 plot.needsDisplay=YES;
}
-(void)layout{
 int W=w.contentView.bounds.size.width,H=w.contentView.bounds.size.height;
 bool right=inspecting&&!sql&&!tree;
 int x=left?264:12,end=W-(right?317:12),a=end-x;
 frame(side,9,H-44,85,32);

 frame(toggle,W-302,H-39,132,23);
 frame(search,12,H-86,240,27);box(vars,12,38,240,H-134);
 side.state=left?NSControlStateValueOn:NSControlStateValueOff;
 search.hidden=vars.enclosingScrollView.hidden=!left;
 frame(title,W-299,H-87,244,26);frame(closeB,W-49,H-90,39,32);
 frame(descriptionL,W-299,H-128,279,40);
 int h=report&&report->full?114:MAX(44,MIN(114,ceil([summary.cell cellSizeForBounds:NSMakeRect(0,0,269,200)].height)+14));
 frame(summary,W-299,H-131-h,279,h);
 frame(dist,W-299,H-156-h,279,20);box(freq,W-304,38,292,H-201-h);
 for(NSView*v in @[title,descriptionL,summary,dist,closeB,freq.enclosingScrollView])v.hidden=!right;
 bool graph=right&&report&&report->full;
 plot.hidden=!graph;rangeB.hidden=!graph||!report->focus;freq.enclosingScrollView.hidden=!right||graph;
 dist.stringValue=graph?@"核密度曲线":@"取值分布                         频数  /  有效占比";
 frame(rangeB,W-100,H-157-h,86,22);
 int chartH=min(264,H-205-h);
 frame(plot,W-304,H-164-h-chartH,292,chartH);
 frame(prev,W-96,3,40,31);frame(next,W-52,3,40,31);frame(page,W-340,9,235,18);
 frame(query,x,H-88,a-94,29);frame(execute,end-90,H-89,94,32);frame(hint,x,H-127,a-165,28);
 frame(save,end-99,H-127,103,31);frame(cancel,end-161,H-127,63,31);
 box(grid,x,38,a,H-(sql?171:94));frame(status,15,9,sql?W-30:W-365,19);
 prev.hidden=next.hidden=sql||!d||d->fields.size()<=batch;page.hidden=sql;toggle.hidden=sql||(d&&d->csv);
 for(NSView*v in @[query,execute,save,cancel,hint])v.hidden=!sql;
 save.enabled=sql&&results&&results->size()>1;cancel.enabled=busy;execute.enabled=!!d&&!busy;[self importLayout:W height:H];[self folderLayout:H];
}
-(void)sidebar{left=!left;[self layout];if(left)[w makeFirstResponder:folderPath&&!folderTabs.selectedSegment?fileSearch:search];else [w makeFirstResponder:grid];}
-(void)markColumn{
 for(NSTableColumn*c in grid.tableColumns)if([c.headerCell isKindOfClass:PeekHeader.class])
  ((PeekHeader*)c.headerCell).active=inspecting&&c.identifier.intValue>0&&offset+c.identifier.intValue-1==sel;
 [grid.headerView setNeedsDisplay:YES];
}
-(void)dismiss{
 inspecting=false;if(task)*task=true;report.reset();[freq reloadData];[self markColumn];[self layout];
 [vars deselectAll:nil];[w makeFirstResponder:grid];
}
-(void)tableView:(NSTableView*)t didClickTableColumn:(NSTableColumn*)c{
 if(t!=grid||sql||!d||!c.identifier.intValue)return;
 int i=offset+c.identifier.intValue-1;
 [self choose:i];
 auto it=find(visible.begin(),visible.end(),i);syncing=true;
 if(it==visible.end())[vars deselectAll:nil];
 else{NSInteger r=it-visible.begin();[vars selectRowIndexes:[NSIndexSet indexSetWithIndex:r] byExtendingSelection:NO];[vars scrollRowToVisible:r];}
 syncing=false;
}
-(void)pick{
 auto p=NSOpenPanel.openPanel;p.allowedFileTypes=dataExtensions();[p beginSheetModalForWindow:w completionHandler:^(NSModalResponse r){if(r==NSModalResponseOK)[self load:p.URL.path];}];
}
-(void)load:(S)path{
 BOOL isDir=NO;if([NSFileManager.defaultManager fileExistsAtPath:path isDirectory:&isDir]&&isDir){[self browseFolder:path];return;}
 [self load:path selection:""];
}
-(void)load:(S)path selection:(string)selection{
 if(scan)*scan=true;if(task)*task=true;if(loading)*loading=true;
 auto flag=loading=make_shared<atomic_bool>(false);
 status.stringValue=@"正在读取数据并建立索引…";busy=false;
 dispatch_async(queue,^{@autoreleasepool{
  if(*flag)return;
  try{
   auto data=make_shared<DataSet>(path,flag.get(),selection);
   ui(^{
    if(*flag)return;
    if(task)*task=true;
    d=data;reader=make_unique<Reader>(*d);results.reset();report.reset();missing.reset();sql=false;tabs.selectedSegment=0;sel=0;inspecting=false;offset=0;busy=false;
    filename.stringValue=path.lastPathComponent;filename.toolTip=path;
    NSNumberFormatter* numbers=[NSNumberFormatter new];numbers.numberStyle=NSNumberFormatterDecimalStyle;numbers.groupingSeparator=@",";numbers.usesGroupingSeparator=YES;numbers.groupingSize=3;
    long bytes=d->imported?d->imported->original:d->file.size;
    S size=[NSByteCountFormatter stringFromByteCount:bytes countStyle:NSByteCountFormatterCountStyleFile];
    metaInfo.stringValue=[NSString stringWithFormat:@"%@ 行     %@ 列     %@",[numbers stringFromNumber:@(d->rows)],[numbers stringFromNumber:@(d->fields.size())],size];metaInfo.toolTip=metaInfo.stringValue;
    if(folderPath)[files setNeedsDisplay:YES];
    [self resetImports];search.stringValue=@"";query.stringValue=@"";[self filter];[self layout];
    [self columns];[self top];status.stringValue=@"只读    ·    点击列名查看分布和缺失率";
    if(d->csv){
     missing=make_shared<vector<int>>(d->csv->missing);[vars reloadData];
     if(d->imported)status.stringValue=[self isJSON]?@"点击数组查看树形详情    ·    右键数组展开为表格    ·    导出整表包含全部行":@"R 数据    ·    在上方选择对象    ·    只读";
     else status.stringValue=[NSString stringWithFormat:@"只读    ·    %s    ·    分隔符 %s    ·    点击列名查看分布",d->csv->utf?"UTF-8":"GB18030",d->csv->sep=='\t'?"Tab":string(1,d->csv->sep).c_str()];
    }else [self countMissing];
    [self loadedCommand:flag];
   });
  }catch(exception&e){S s=str(e.what());ui(^{if(!*flag){status.stringValue=s;if(commandLoad==flag)[self finishCommand:NO message:s];}});}
 }});
}
-(void)countMissing{
 auto flag=scan=make_shared<atomic_bool>(false);auto data=d;
 dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
  try{
   Reader rd(*data);auto counts=make_shared<vector<int>>(data->fields.size());
   for(long r=0;r<data->rows;r++){
    if(*flag)return;auto p=rd.row(r);int j=0;
    for(auto&f:data->fields)(*counts)[j++]+=f.missing(p+f.off);
   }
   ui(^{if(!*flag){missing=counts;[vars reloadData];}});
  }catch(...){ui(^{if(!*flag)status.stringValue=@"扫描失败，请检查磁盘";});}
 });
}
-(void)controlTextDidChange:(NSNotification*)n{if(n.object==fileSearch){[self filterFiles];return;}if(n.object==treeSearch){treePage=0;[self showRecord];}else [self filter];}
-(void)filter{
 if(!d)return;visible.clear();S s=search.stringValue;
 for(int i=0;i<d->fields.size();i++){auto&f=d->fields[i];if(!s.length||[str(f.name) localizedCaseInsensitiveContainsString:s]||[str(f.label) localizedCaseInsensitiveContainsString:s])visible.push_back(i);}
 [vars deselectAll:nil];[vars reloadData];if(visible.size())[vars scrollRowToVisible:0];
}
-(NSInteger)numberOfRowsInTableView:(NSTableView*)t{
 if(!d)return 0;if(t==treeTable)return treeData?treeData->lines.size():0;if(t==vars)return visible.size();if(t==freq)return report?report->rows.size():0;
 return sql?(results&&results->size()?results->size()-1:0):d->rows;
}
-(NSView*)tableView:(NSTableView*)t viewForTableColumn:(NSTableColumn*)col row:(NSInteger)r{

 if(t==freq){
  auto bar=(BarRow*)[t makeViewWithIdentifier:@"bar" owner:nil];if(!bar){bar=[BarRow new];bar.identifier=@"bar";}
  if(report&&r<report->rows.size()){auto &row=report->rows[r];bar.name=str(row[0]);bar.count=str(row[1]);bar.percent=str(row[2]);bar.ratio=bar.count.doubleValue/report->total;bar.toolTip=bar.name;bar.needsDisplay=YES;}
  return bar;
 }
 int j=col.identifier.intValue;bool two=t==vars&&!j;
 S ident=two?@"info":@"cell";auto cell=(NSTextField*)[t makeViewWithIdentifier:ident owner:nil];
 if(!cell){cell=[NSTextField labelWithString:@""];cell.identifier=ident;cell.lineBreakMode=NSLineBreakByTruncatingTail;cell.maximumNumberOfLines=two?2:1;cell.font=[NSFont systemFontOfSize:12];}
 S s=@"";cell.textColor=NSColor.labelColor;
 try{
 if(t==treeTable&&treeData){auto&line=treeData->lines.at(r);s=str(j==0?line.name:j==1?line.type:line.value);if(j==1)cell.textColor=accent();}
 else if(t==vars){int i=visible.at(r);auto&f=d->fields[i];
  s=j?(missing?pct(missing->at(i),d->rows):@"…"):str(f.name+"\n"+f.label);
 }else if(t==freq||!d)s=@"";else if(sql)s=results?str(results->at(r+1).at(j)):@"";
 else if(!j)s=@(r+1).stringValue;
 else s=str(reader->cell(r,offset+j-1,toggle.state==NSControlStateValueOn));
 }catch(...){s=@"读取失败";}
 if(!s.length){s=@"·";cell.textColor=NSColor.tertiaryLabelColor;}
 cell.stringValue=s;cell.toolTip=s;
 if(t==grid){cell.font=[NSFont monospacedDigitSystemFontOfSize:13 weight:0];if(!sql&&!j)cell.textColor=NSColor.secondaryLabelColor;
 cell.alignment=(!sql&&(!j||(offset+j-1<d->fields.size()&&!d->fields[offset+j-1].text()&&!toggle.state)))?NSTextAlignmentRight:NSTextAlignmentLeft;}return cell;
}
-(void)tableViewSelectionDidChange:(NSNotification*)n{
 if(!syncing&&n.object==vars&&vars.selectedRow>=0&&vars.selectedRow<visible.size()&&!sql)[self choose:visible[vars.selectedRow]];
}
-(void)choose:(int)i{
 if(task)*task=true;sel=i;auto data=d;auto flag=task=make_shared<atomic_bool>(false);
 auto&f=d->fields[i];title.stringValue=str(f.name);title.toolTip=title.stringValue;
 descriptionL.stringValue=str(string(f.text()?"文本":"数值")+(d->csv||f.label.empty()?"":"   /   "+f.label));descriptionL.toolTip=descriptionL.stringValue;
 report.reset();rangeB.state=NSControlStateValueOff;[self showCurve];inspecting=true;[self layout];
 if(i<offset||i>=offset+batch){offset=i/batch*batch;[self columns];}
 [self markColumn];[grid scrollColumnToVisible:i-offset+1];
 summary.stringValue=@"正在统计…";[freq reloadData];
 status.stringValue=@"只读    ·    点击列名查看分布和缺失率";
 dispatch_async(queue,^{@autoreleasepool{
  if(*flag)return;
  try{auto a=make_shared<Report>(*data,i,*flag);ui(^{if(!*flag){report=a;[self showCurve];summary.stringValue=str(a->detail);summary.toolTip=summary.stringValue;[self layout];[freq reloadData];if(freq.numberOfRows)[freq scrollRowToVisible:0];
   if(commandTask==flag)[self finishCommand:YES message:[NSString stringWithFormat:@"%@    %@    %@",filename.stringValue,title.stringValue,summary.stringValue]];}});}
  catch(exception&e){S s=str(e.what());ui(^{if(!*flag){summary.stringValue=s;if(commandTask==flag)[self finishCommand:NO message:s];}});}
 }});
}
-(void)columns{
 if(!d)return;
 bool reuse=!sql&&grid.numberOfColumns==1+min<int>(batch,d->fields.size()-offset)&&[grid.tableColumns.lastObject.headerCell isKindOfClass:PeekHeader.class];
 auto oldY=grid.enclosingScrollView.contentView.bounds.origin.y;
 bool preserve=!sql&&grid.numberOfColumns>1&&[grid.tableColumns.lastObject.headerCell isKindOfClass:PeekHeader.class];
 if(!reuse)clearCols(grid);
 if(sql){if(results&&results->size())for(auto&x:results->front())column(grid,str(x),160);}
 else{
  int end=min<int>(offset+batch,d->fields.size());if(!reuse)column(grid,@"#",52);
  for(int i=offset;i<end;i++){
   auto&f=d->fields[i];if(!reuse)column(grid,str(f.name),min<int>(180,max<int>(112,22+f.name.size()*8)));
   auto c=grid.tableColumns[i-offset+1];auto h=[[PeekHeader alloc]initTextCell:str(f.name)];h.subtitle=str(f.label);c.headerCell=h;c.headerToolTip=str(f.name+" · "+f.label);
  }
  [self markColumn];
  page.stringValue=[NSString stringWithFormat:@"原始数据    %d–%d / %zu 列",offset+1,end,d->fields.size()];
  prev.enabled=offset>0;next.enabled=end<d->fields.size();
 }
 auto hdr=grid.headerView.frame;hdr.size.height=sql?26:45;grid.headerView.frame=hdr;[grid.enclosingScrollView tile];[grid reloadData];if(grid.numberOfColumns)[grid scrollColumnToVisible:0];if(!reuse)[self top];
 if(preserve){auto sc=grid.enclosingScrollView;[sc.contentView scrollToPoint:NSMakePoint(0,oldY)];[sc reflectScrolledClipView:sc.contentView];}
}
-(void)top{
 auto sc=grid.enclosingScrollView;[sc layoutSubtreeIfNeeded];
 [sc.contentView scrollToPoint:NSMakePoint(0,-grid.headerView.frame.size.height)];[sc reflectScrolledClipView:sc.contentView];
}
-(void)redraw{[grid reloadData];}
-(void)back{if(tree){treePage=max(0L,treePage-1);[self showRecord];return;}if(d){if(inspecting)[self dismiss];offset=max(0,offset-batch);[self columns];}}
-(void)forward{if(tree){treePage++;[self showRecord];return;}if(d&&offset+batch<d->fields.size()){if(inspecting)[self dismiss];offset+=batch;[self columns];}}
-(void)mode{
 if(!d){tabs.selectedSegment=0;return;}
 if(task)*task=true;if(treeFlag)*treeFlag=true;busy=false;bool wasSQL=sql;sql=tabs.selectedSegment==1;tree=tabs.selectedSegment==2;
 if(tree){
  recordRow=wasSQL?0:max(0L,grid.selectedRow);treePage=0;treeSearch.stringValue=@"";
  [self layout];[self showRecord];return;
 }
 if(sql){
  if(!query.stringValue.length){auto name=d->fields[sel].name;query.stringValue=str("SELECT "+sqlIdentifier(name)+", COUNT(*) AS n FROM data GROUP BY 1 ORDER BY n DESC");}
  status.stringValue=@"SQL 查询使用原始编码    ·    CSV 仅导出当前预览";[self columns];
 }else {[self columns];if(inspecting)[self choose:sel];else status.stringValue=@"只读    ·    点击列名查看分布和缺失率";}
 [self layout];
}
-(void)insertName{
 if(sql&&vars.clickedRow>=0){auto name=d->fields[visible[vars.clickedRow]].name;[w makeFirstResponder:query];[query.currentEditor insertText:str(sqlIdentifier(name))];}
}
-(void)stop{if(task)*task=true;busy=false;status.stringValue=@"已停止";[self layout];}
-(void)run{
 if(!sql||busy||!d)return;busy=true;results.reset();[self columns];[self layout];status.stringValue=@"查询中…";
 auto data=d;auto flag=task=make_shared<atomic_bool>(false);string statement=query.stringValue.UTF8String;
 dispatch_async(queue,^{@autoreleasepool{
  auto rows=make_shared<Rows>();S msg;
  try{
   Query q(*data,*flag);long bytes=0;
   q.run(statement,[&](auto&r,bool){
    for(auto&s:r)bytes+=s.size()+40;
    if(rows->size()>=1001||bytes>6000000)throw length_error("预览已截断，请使用 LIMIT / OFFSET 分页");
    rows->push_back(r);
   });msg=@"查询完成";
  }catch(length_error&e){msg=str(e.what());}catch(exception&e){msg=str(e.what());rows->clear();}
  ui(^{if(!*flag){busy=false;results=rows;[self columns];[self layout];status.stringValue=[NSString stringWithFormat:@"%@     %ld 行",msg,grid.numberOfRows];if(commandTask==flag)[self finishCommand:!rows->empty() message:status.stringValue];}});
 }});
}
-(void)exportCSV{
 if(!results)return;auto rows=results;auto panel=NSSavePanel.savePanel;panel.nameFieldStringValue=@"query.csv";
 [panel beginSheetModalForWindow:w completionHandler:^(NSModalResponse r){
  if(r!=NSModalResponseOK)return;auto path=panel.URL;
  if([path.path.stringByResolvingSymlinksInPath isEqualToString:filename.toolTip.stringByResolvingSymlinksInPath]){status.stringValue=@"不能覆盖当前原始文件，请另存";return;}
  if(![path.pathExtension.lowercaseString isEqualToString:@"csv"]){status.stringValue=@"请保存为 .csv 文件";return;}
  dispatch_async(queue,^{
   BOOL ok=writeCSV(rows,path);
   ui(^{status.stringValue=ok?@"已导出当前预览":@"导出失败";});
  });
 }];
}
@end
int main(int argc,char**argv){@autoreleasepool{
 if(argc>1&&!strcmp(argv[1],"--cli"))return runClient(NSProcessInfo.processInfo.arguments);
 sqlite3_soft_heap_limit64(12000000);
 auto app=NSApplication.sharedApplication;auto delegate=[Peek new];app.delegate=delegate;[app setActivationPolicy:NSApplicationActivationPolicyRegular];[app run];[delegate self];return 0;
}}
