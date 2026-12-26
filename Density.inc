// Gaussian KDE on a fine linearly weighted grid, evaluated off the UI thread.
struct Curve {
 double lo=0,hi=0,median=0,h=0,peak=0;
 long outside=0;
 vector<double> y;
 void compute(const vector<double>&x,double left,double right,double bw,double med,atomic_bool&stop){
  lo=left;hi=right;median=med;h=bw;
  if(!(hi>lo&&h>0&&isfinite(hi-lo)&&isfinite(h)))return;
  constexpr int N=1024;
  const double step=(hi-lo)/N;
  if(!(step>0))return;
  const int pad=int(min(4096.,ceil(5*h/step)));
  vector<double> mass(N+2*pad+2);
  for(double v:x){
   outside+=v<lo||v>hi;
   double u=(v-lo)/step+pad;
   if(u<0||u>N+2*pad)continue;
   int k=int(u);mass[k]+=1-(u-k);mass[k+1]+=u-k;
  }
  vector<double> kernel(pad+1);
  for(int k=0;k<=pad;k++){double z=k*step/h;kernel[k]=exp(-.5*z*z)/(sqrt(2*M_PI)*h*x.size());}
  for(int i=0;i<=N;i++){
   if(stop)return;
   double sum=0;
   for(int j=-pad;j<=pad;j++)sum+=mass[i+pad+j]*kernel[abs(j)];
   y.push_back(sum);peak=max(peak,sum);
  }
  if(!(peak>0&&isfinite(peak)))y.clear();
 }
};
static S concise(double x){return [NSString stringWithFormat:@"%.5g",x];}
@interface DensityView:NSView {
 @public shared_ptr<Curve> curve;
}
@end
@implementation DensityView
-(BOOL)isFlipped{return YES;}
-(void)drawRect:(NSRect)dirty{
 if(!curve||curve->y.empty())return;
 auto &c=*curve;
 CGFloat W=self.bounds.size.width,H=self.bounds.size.height;
 CGFloat L=17,R=W-17,T=39,B=H-50;
 auto small=[NSFont monospacedDigitSystemFontOfSize:11 weight:0];
 auto gray=NSColor.secondaryLabelColor;
 [NSColor.textBackgroundColor setFill];[[NSBezierPath bezierPathWithRoundedRect:self.bounds xRadius:10 yRadius:10]fill];
 paint([NSString stringWithFormat:@"中位数  %@",concise(c.median)],NSMakeRect(L,10,W-34,20),[NSFont systemFontOfSize:12 weight:NSFontWeightSemibold],NSColor.labelColor);
 for(int i=0;i<4;i++){
  [[NSColor.labelColor colorWithAlphaComponent:.10] setFill];
  NSRectFill(NSMakeRect(L,T+(B-T)*i/3,R-L,1));
 }
 auto path=[NSBezierPath bezierPath];
 for(int i=0;i<c.y.size();i++){
  auto p=NSMakePoint(L+(R-L)*i/(c.y.size()-1),B-(B-T)*c.y[i]/c.peak);
  if(i)[path lineToPoint:p];else [path moveToPoint:p];
 }
 NSBezierPath*fill=[path copy];[fill lineToPoint:NSMakePoint(R,B)];[fill lineToPoint:NSMakePoint(L,B)];[fill closePath];
 auto gradient=[[NSGradient alloc]initWithStartingColor:[accent() colorWithAlphaComponent:.34] endingColor:[accent() colorWithAlphaComponent:.05]];
 [gradient drawInBezierPath:fill angle:90];
 [accent()setStroke];path.lineWidth=2;[path stroke];
 CGFloat mid=L+(R-L)*(c.median-c.lo)/(c.hi-c.lo);
 auto line=[NSBezierPath bezierPath];CGFloat dash[]={3,3};[line setLineDash:dash count:2 phase:0];
 [line moveToPoint:NSMakePoint(mid,T-3)];[line lineToPoint:NSMakePoint(mid,B)];[gray setStroke];[line stroke];
 for(int j=0;j<3;j++){
  paint(concise(c.lo+(c.hi-c.lo)*j/2),NSMakeRect(L+(R-L)*j/3,B+5,(R-L)/3,16),small,gray,j==0?NSTextAlignmentLeft:j==1?NSTextAlignmentCenter:NSTextAlignmentRight);
 }
 S note=c.outside?[NSString stringWithFormat:@"图外 %ld 条，统计包含全部有效值",c.outside]:@"横轴为变量取值 · 曲线高度表示密度";
 paint(note,NSMakeRect(5,H-21,W-10,17),[NSFont systemFontOfSize:11],gray,NSTextAlignmentCenter);
}
@end
