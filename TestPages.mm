#include "Query.hpp"
#include "Tree.hpp"
#include <cassert>
#include <fstream>
int main(){@autoreleasepool{
 S base=[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];
 S input=[base stringByAppendingString:@".json"],output=[base stringByAppendingString:@".csv"];
 ofstream out(input.fileSystemRepresentation);
 out<<"[{\n\"group\":\"甲\",\"items\":[";
 for(int i=0;i<100000;i++)out<<(i?",":"")<<"{\"n\":"<<i<<",\"id\":\"001\"}";
 out<<"]},{\"items\":[],\"other\":true}]";out.close();
 atomic_bool flag(false);
 DataSet d(input);assert(d.rows==2&&d.fields.size()==3);
 TreePage p(*d.imported,0,@"",{"items"},1,flag);
 assert(p.hits==100002&&p.lines.size()==150&&p.lines.front().path=="items[148]");
 TreePage search(*d.imported,0,@"items[87654].n",{},0,flag);
 assert(search.hits==1&&search.lines.front().value=="87654");
 DataSet flat(input,&flag,"items");assert(flat.rows==100000);
 assert(exportImported(flat.file,output));DataSet csv(output);assert(csv.rows==100000);
 Reader rd(csv);assert(rd.cell(99999,0,false)=="甲"&&rd.cell(99999,1,false)=="99999"&&rd.cell(99999,2,false)=="001");
 printf("100k children, page, search and export round trip OK; footprint %zu\n",footprint());
 unlink(input.fileSystemRepresentation);unlink(output.fileSystemRepresentation);
}}
