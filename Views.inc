static constexpr int batch=24;
static NSColor* accent(){return [NSColor colorWithSRGBRed:.04 green:.58 blue:.54 alpha:1];}
static void paint(S text,NSRect bounds,NSFont*font,NSColor*color,NSTextAlignment alignment=NSTextAlignmentLeft){
 auto style=[NSMutableParagraphStyle new];style.lineBreakMode=NSLineBreakByTruncatingTail;style.alignment=alignment;
 [text drawInRect:bounds withAttributes:@{NSFontAttributeName:font,NSForegroundColorAttributeName:color,NSParagraphStyleAttributeName:style}];
}
@interface PeekHeader:NSTableHeaderCell
@property(copy) NSString* subtitle;
@property BOOL active;
@end
@implementation PeekHeader
-(void)drawWithFrame:(NSRect)b inView:(NSView*)v{
 [NSColor.textBackgroundColor setFill];NSRectFill(b);
 [(_active?[accent() colorWithAlphaComponent:.15]:[NSColor.labelColor colorWithAlphaComponent:.045]) setFill];NSRectFill(b);
 [NSColor.separatorColor setFill];NSRectFill(NSMakeRect(NSMaxX(b)-1,b.origin.y,1,b.size.height));
 if(_active){[accent() setFill];NSRectFill(NSMakeRect(b.origin.x,NSMaxY(b)-3,b.size.width,3));}
 paint(self.stringValue,NSMakeRect(b.origin.x+8,b.origin.y+5,b.size.width-14,18),[NSFont systemFontOfSize:13 weight:NSFontWeightSemibold],NSColor.labelColor);
 paint(_subtitle,NSMakeRect(b.origin.x+8,b.origin.y+23,b.size.width-14,16),[NSFont systemFontOfSize:11],NSColor.secondaryLabelColor);
}
@end
@interface BarRow:NSView
@property(copy) NSString *name,*count,*percent;
@property double ratio;
@end
@implementation BarRow
-(BOOL)isFlipped{return YES;}
-(void)drawRect:(NSRect)dirty{
 CGFloat a=self.bounds.size.width-16;
 paint(_name,NSMakeRect(8,6,a-115,18),[NSFont systemFontOfSize:13 weight:NSFontWeightMedium],NSColor.labelColor);
 paint(_count,NSMakeRect(8+a-115,6,51,18),[NSFont monospacedDigitSystemFontOfSize:12 weight:0],NSColor.secondaryLabelColor,NSTextAlignmentRight);
 paint(_percent,NSMakeRect(8+a-62,6,62,18),[NSFont monospacedDigitSystemFontOfSize:12 weight:NSFontWeightMedium],NSColor.labelColor,NSTextAlignmentRight);
 auto bar=NSMakeRect(8,29,a,5);[[NSColor.labelColor colorWithAlphaComponent:.08]setFill];[[NSBezierPath bezierPathWithRoundedRect:bar xRadius:2.5 yRadius:2.5]fill];
 if(_ratio>0){bar.size.width=MAX(1,a*_ratio);[accent()setFill];[[NSBezierPath bezierPathWithRoundedRect:bar xRadius:2.5 yRadius:2.5]fill];}
}
@end
@interface ClickHeader:NSTableHeaderView
@end
@implementation ClickHeader
-(void)mouseDown:(NSEvent*)event{
 auto p=[self convertPoint:event.locationInWindow fromView:nil];
 NSInteger j=[self columnAtPoint:p];
 if(j>0){
  auto c=self.tableView.tableColumns[j];auto rect=[self headerRectOfColumn:j];
  if([c.headerCell isKindOfClass:PeekHeader.class]&&p.x>NSMinX(rect)+5&&p.x<NSMaxX(rect)-5){
   [self.tableView.delegate tableView:self.tableView didClickTableColumn:c];return;
  }
 }
 [super mouseDown:event];
}
@end
