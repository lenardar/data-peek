#import <Cocoa/Cocoa.h>
static NSColor *rgb(int x){return [NSColor colorWithSRGBRed:(x>>16)/255. green:((x>>8)&255)/255. blue:(x&255)/255. alpha:1];}
static NSBezierPath *box(double x,double y,double w,double h,double r){
 return [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x,y,w,h) xRadius:r yRadius:r];
}
static void grad(NSBezierPath *p,int a,int b){
 [[[NSGradient alloc]initWithStartingColor:rgb(a) endingColor:rgb(b)] drawInBezierPath:p angle:-70];
}
static void peekShadow(double blur,double dy,double a){
 NSShadow *s=[NSShadow new];s.shadowOffset=NSMakeSize(0,dy);s.shadowBlurRadius=blur;s.shadowColor=[rgb(0x161616) colorWithAlphaComponent:a];[s set];
}
static void draw(int px){
 // A high-contrast roman D. The stem doubles as a column of three cells.
 NSBezierPath *tile=box(101,101,822,822,190);
 [NSGraphicsContext saveGraphicsState];
 peekShadow(19*px/1024.,-10*px/1024.,.25);
 [NSColor.whiteColor setFill];[tile fill];
 [NSGraphicsContext restoreGraphicsState];
 grad(tile,0xffffff,0xf2f2f1);
 [[NSColor.blackColor colorWithAlphaComponent:.11]setStroke];
 tile.lineWidth=3;[tile stroke];
 const BOOL small=px<=32;
 CGFloat line=small?42:24, x=small?424:404;
 NSBezierPath *d=[NSBezierPath bezierPath];
 [d moveToPoint:NSMakePoint(249,740)];
 [d lineToPoint:NSMakePoint(481,740)];
 [d curveToPoint:NSMakePoint(767,516) controlPoint1:NSMakePoint(671,740) controlPoint2:NSMakePoint(767,656)];
 [d curveToPoint:NSMakePoint(494,284) controlPoint1:NSMakePoint(767,368) controlPoint2:NSMakePoint(659,284)];
 [d lineToPoint:NSMakePoint(249,284)];
 [d lineToPoint:NSMakePoint(249,284+line)];
 [d curveToPoint:NSMakePoint(310,349) controlPoint1:NSMakePoint(302,284+line) controlPoint2:NSMakePoint(310,285+line)];
 [d lineToPoint:NSMakePoint(310,675)];
 [d curveToPoint:NSMakePoint(249,740-line) controlPoint1:NSMakePoint(310,739-line) controlPoint2:NSMakePoint(302,740-line)];
 [d lineToPoint:NSMakePoint(249,740)];[d closePath];
 [d moveToPoint:NSMakePoint(x,740-line)];
 [d lineToPoint:NSMakePoint(478,740-line)];
 [d curveToPoint:NSMakePoint(658,513) controlPoint1:NSMakePoint(604,740-line) controlPoint2:NSMakePoint(658,662)];
 [d curveToPoint:NSMakePoint(479,284+line) controlPoint1:NSMakePoint(658,364) controlPoint2:NSMakePoint(602,284+line)];
 [d lineToPoint:NSMakePoint(x,284+line)];[d closePath];
 d.windingRule=NSWindingRuleEvenOdd;
 [rgb(0x1b1b1d)setFill];[d fill];
 if(px>=32){
  [NSGraphicsContext saveGraphicsState];[tile addClip];
  CGFloat gap=px<=64?27:18;
  for(int i=0;i<2;i++){
   NSRect cut=NSMakeRect(300,448+128*i-gap/2,140,gap);
   [NSGraphicsContext saveGraphicsState];NSRectClip(cut);grad(tile,0xffffff,0xf2f2f1);[NSGraphicsContext restoreGraphicsState];
  }
  [NSGraphicsContext restoreGraphicsState];
 }
}
int main(int argc,char**argv){@autoreleasepool{
 for(int size=16;size<=512;size*=2)for(int scale=1;scale<=2;scale++){
  if(size==64)continue;int px=size*scale;
  NSBitmapImageRep *image=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:NULL pixelsWide:px pixelsHigh:px bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
  NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:image];
  CGContextScaleCTM(NSGraphicsContext.currentContext.CGContext,px/1024.,px/1024.);draw(px);
  NSGraphicsContext.currentContext=nil;
  NSString *path=[NSString stringWithFormat:@"%s/icon_%dx%d%@.png",argv[1],size,size,scale==1?@"":@"@2x"];
  if(![[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:path atomically:YES])return 1;
 }
}return 0;}
