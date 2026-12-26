-(void)setupImports:(NSView*)p{
 choice=[NSPopUpButton new];choice.target=self;choice.action=@selector(changeObject);[p addSubview:choice];
 whole=button(p,@"导出整表",self,@selector(exportAll));
 treeTable=table(p,self);column(treeTable,@"字段路径 · 点击展开",380);column(treeTable,@"类型",85);column(treeTable,@"取值",460);
 treeTable.target=self;treeTable.action=@selector(expandNode);treeTable.rowHeight=28;
 treeSearch=[NSSearchField new];treeSearch.placeholderString=@"搜索本条记录的路径或值";treeSearch.delegate=self;[p addSubview:treeSearch];
 recordField=[NSTextField textFieldWithString:@"1"];recordField.target=self;recordField.action=@selector(jump);[p addSubview:recordField];
 older=button(p,@"上一条",self,@selector(older));newer=button(p,@"下一条",self,@selector(newer));
 copyPath=button(p,@"复制路径",self,@selector(copyPath));
 collapse=button(p,@"收起全部",self,@selector(collapse));
 grid.target=self;grid.action=@selector(arrayClick);
 arrayMenu=[NSMenu new];arrayMenu.delegate=(id)self;
}
-(BOOL)isJSON{return d&&d->imported&&d->imported->json;}
-(void)resetImports{
 tree=false;selectedPath=nil;treeData.reset();expanded.clear();treeSearch.stringValue=@"";treePage=recordRow=0;
 if(treeFlag)*treeFlag=true;
 [choice removeAllItems];[tabs setSegmentCount:[self isJSON]?3:2];
 [tabs setLabel:@"数据表" forSegment:0];[tabs setLabel:@"SQL" forSegment:1];
 if([self isJSON]){[tabs setLabel:@"树形" forSegment:2];[choice addItemWithTitle:@"原始记录"];}
 if(d->imported){
  auto&m=*d->imported;
  for(auto&name:m.choices){
   [choice addItemWithTitle:str((m.json?"展开 · ":"对象 · ")+name)];
   if(name==m.selected)[choice selectItemAtIndex:choice.numberOfItems-1];
  }
 }
}
-(void)importLayout:(int)W height:(int)H{
 bool json=[self isJSON],imported=d&&d->imported;
 int tw=json?211:155;frame(tabs,W-tw-9,H-43,tw,30);
 choice.hidden=!imported||!choice.numberOfItems||(json&&choice.numberOfItems==1);
 whole.hidden=!imported||sql||tree;
 int edge=W-tw-14;
 if(!whole.hidden){edge-=97;frame(whole,edge,H-44,95,32);}
 if(!choice.hidden){edge-=184;frame(choice,edge,H-44,181,32);}
 if(!toggle.hidden)edge-=135;
 int metaWidth=ceil(metaInfo.intrinsicContentSize.width)+5;
 int nameWidth=min<int>(ceil(filename.intrinsicContentSize.width)+4,max(62,edge-133-metaWidth));
 frame(filename,106,H-39,nameWidth,22);
 frame(metaInfo,122+nameWidth,H-38,max(0,edge-nameWidth-129),20);
 grid.menu=json&&!sql?arrayMenu:nil;
 grid.enclosingScrollView.hidden=tree;
 for(NSView*v in @[treeTable.enclosingScrollView,treeSearch,older,newer,recordField,copyPath,collapse])v.hidden=!tree;
 side.enabled=!tree;
 if(!tree)return;
 search.hidden=vars.enclosingScrollView.hidden=YES;
 frame(treeSearch,12,H-85,273,26);frame(older,297,H-88,80,32);frame(recordField,382,H-85,87,25);
 frame(newer,475,H-88,80,32);frame(collapse,W-218,H-88,97,32);frame(copyPath,W-117,H-88,107,32);
 box(treeTable,12,38,W-24,H-136);
 prev.hidden=next.hidden=NO;
}
-(void)changeObject{
 auto&m=*d->imported;int i=choice.indexOfSelectedItem-(m.json?1:0);
 string name=i<0?"":m.choices.at(i);
 [choice selectItemAtIndex:m.selected.empty()?0:find(m.choices.begin(),m.choices.end(),m.selected)-m.choices.begin()+(m.json?1:0)];
 [self load:m.source selection:name];
}
-(string)arrayKey{
 if(![self isJSON]||sql||!d->imported->selected.empty()||grid.clickedColumn<=0||grid.clickedRow<0)return "";
 auto&keys=d->imported->choices;auto&name=d->fields.at(offset+grid.clickedColumn-1).name;
 return find(keys.begin(),keys.end(),name)!=keys.end()?name:"";
}
-(void)menuNeedsUpdate:(NSMenu*)menu{
 [menu removeAllItems];if([self arrayKey].empty())return;
 auto item=[menu addItemWithTitle:@"展开为表格" action:@selector(arrayTable) keyEquivalent:@""];item.target=self;
}
-(void)arrayTable{string key=[self arrayKey];if(!key.empty())[self load:d->imported->source selection:key];}
-(void)arrayClick{
 string key=[self arrayKey];if(key.empty())return;
 expanded.clear();expanded.insert(key);
 for(size_t j=0;j<key.size();j++)if(key[j]=='.')expanded.insert(key.substr(0,j));
 tabs.selectedSegment=2;[self mode];
}
-(void)showRecord{
 if(treeFlag)*treeFlag=true;
 auto flag=treeFlag=make_shared<atomic_bool>(false);auto data=d;auto row=recordRow;auto open=expanded;auto pageNo=treePage;
 recordField.stringValue=@(row+1).stringValue;older.enabled=row>0;newer.enabled=row+1<data->rows;
 S filter=treeSearch.stringValue.copy;treeData.reset();[treeTable reloadData];status.stringValue=@"读取记录…";
 prev.enabled=next.enabled=NO;
 dispatch_async(queue,^{@autoreleasepool{
  if(*flag)return;
  try{
   auto list=make_shared<TreePage>(*data->imported,row,filter,open,pageNo,*flag);
   ui(^{
    if(*flag)return;treeData=list;[treeTable reloadData];if(list->lines.size())[treeTable scrollRowToVisible:0];
    page.stringValue=[NSString stringWithFormat:@"%ld 个节点    第 %ld / %ld 页",list->hits,pageNo+1,max(1L,(list->hits+149)/150)];
    prev.enabled=pageNo>0;next.enabled=(pageNo+1)*150<list->hits;
    status.stringValue=[NSString stringWithFormat:@"原始 JSON     表格行 %ld / %ld     点击节点展开或收起",row+1,data->rows];
   });
  }catch(exception&e){S msg=str(e.what());ui(^{if(!*flag)status.stringValue=msg;});}
 }});
}
-(void)jump{recordRow=clamp<long>(recordField.integerValue,1,d->rows)-1;treePage=0;[self showRecord];}
-(void)older{if(recordRow>0){recordRow--;treePage=0;[self showRecord];}}
-(void)newer{if(recordRow+1<d->rows){recordRow++;treePage=0;[self showRecord];}}
-(void)collapse{expanded.clear();treeSearch.stringValue=@"";treePage=0;[self showRecord];}
-(void)expandNode{
 auto r=treeTable.clickedRow;if(!treeData||r<0||r>=treeData->lines.size()||treeSearch.stringValue.length)return;
 auto&line=treeData->lines[r];if(line.type!="数组"&&line.type!="对象")return;
 selectedPath=str(line.path);
 if(!expanded.erase(line.path))expanded.insert(line.path);[self showRecord];
}
-(void)copyPath{
 auto r=treeTable.selectedRow;
 S path=treeData&&r>=0&&r<treeData->lines.size()?str(treeData->lines[r].path):selectedPath;
 if(!path.length)return;
 auto pb=NSPasteboard.generalPasteboard;[pb clearContents];[pb setString:path forType:NSPasteboardTypeString];
 status.stringValue=@"已复制字段路径";
}
-(void)exportAll{
 auto data=d;auto panel=NSSavePanel.savePanel;panel.nameFieldStringValue=@"table.csv";
 [panel beginSheetModalForWindow:w completionHandler:^(NSModalResponse response){
  if(response!=NSModalResponseOK)return;auto url=panel.URL;
  if(![url.pathExtension.lowercaseString isEqualToString:@"csv"]){status.stringValue=@"请保存为 CSV";return;}
  dispatch_async(queue,^{
   bool ok=exportImported(data->file,url.path);
   ui(^{status.stringValue=ok?@"已导出全部记录":@"导出失败，请检查目标位置和可用空间";});
  });
 }];
}
