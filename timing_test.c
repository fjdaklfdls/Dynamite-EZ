#include "timing.h"
int main(void){
 for(int r=10;r<=40;r++)for(int w=5;w<=40;w++)for(int lock=0;lock<2;lock++)
 for(int chart=-365;chart<=365;chart+=365)for(int extra=-300;extra<=300;extra+=150)
 for(int local=-93;local<=93;local+=93){
  double rate=r/20.;
  Mapping m=mapping((Settings){rate,w/20.,1,lock,1,0},1);
  int lag=extra+200+local;
  double sample=121234+chart+rate*lag;
  double target=121234*m.scale;
  if(__builtin_fabs(gameClock(m,sample,chart,lag,local)-local-target)>.00001)return 41;
  if(__builtin_fabs(noteClock(m,sample,chart,lag,local)-target)>1.1)return 42;
  double late=gameClock(m,sample+rate*65,chart,lag,local)-local-target;
  if(__builtin_fabs(late*m.realWindow-65)>.00001)return 43;
 }
 for(int bpm=60;bpm<=260;bpm++)for(int tier=0;tier<=6;tier++){
  Cutoffs native=cutoffs(0,bpm,tier),dx=cutoffs(1,bpm,tier);
  if(native.perfect!=65||native.good!=165||native.miss!=250)return 26;
  if(bpm<=120&&(dx.perfect!=(tier==1?125:78)||dx.good!=(tier==1||tier==2?250:203)||dx.miss!=313))return 27;
  if(bpm>=160&&(dx.perfect!=(tier==1?94:59)||dx.good!=(tier==1||tier==2?188:152)||dx.miss!=234))return 28;
  if(bpm==150&&(dx.perfect!=(tier==1?100:63)||dx.good!=(tier==1||tier==2?200:163)||dx.miss!=250))return 29;
  if(dx.perfect>=dx.good||dx.good>=dx.miss)return 30;
 }
 PracticeRange loop=wholeSong(150);
 double grab;
 if(repeating(loop)||pickMarker(loop,900,0,-44,&grab)!=StartMarker)return 13;
 if(pickMarker(loop,900,0,0,&grab)!=Playhead||pickMarker(loop,900,900,44,&grab)!=EndMarker)return 14;
 moveMarker(&loop,StartMarker,31.32);
 moveMarker(&loop,EndMarker,97.12);
 if(!repeating(loop)||loop.cursor!=0||resumePosition(loop)!=31.32)return 15;
 double positions[]={0,31.31,31.32,38.56,97.11,97.12,97.13,150};
 for(int i=0;i<8;i++){
  moveMarker(&loop,Playhead,positions[i]);
  if(resumePosition(loop)!=(i>=2&&i<=4?positions[i]:31.32))return 16;
  if(loop.a!=31.32||loop.b!=97.12)return 17;
 }
 moveMarker(&loop,StartMarker,150);
 if(loop.b-loop.a<.49999)return 18;
 moveMarker(&loop,EndMarker,0);
 if(loop.b-loop.a<.49999)return 19;
 for(int k=0;k<=10;k++){
  double width=600+50*k,x=width*loop.a/150;
  if(pickMarker(loop,width,x+12,-44,&grab)!=StartMarker)return 20;
  if(__builtin_fabs(dragTime(x+12,grab,width,150)-loop.a)>1e-6)return 21;
  if(pickMarker(loop,width,x,0,&grab)!=Playhead||pickMarker(loop,width,x,44,&grab)!=EndMarker)return 22;
  if(pickMarker(loop,width,x-60,-44,&grab)!=NoMarker)return 23;
 }
 if(dragTime(-10,0,900,150)!=0||dragTime(1000,0,900,150)!=150)return 24;
 loop=wholeSong(150);
 moveMarker(&loop,Playhead,74);
 if(repeating(loop)||resumePosition(loop)!=74)return 25;
 moveMarker(&loop,EndMarker,50);
 if(resumePosition(loop)!=0)return 26;
 for(int lane=0;lane<=1;lane++){
  NoteView note={42000,travelTime(lane,1.f),lane,0,0,0};
  int time=note.time,span=lane?515:616;
  if(shouldShow(note,time-span-1,0,1)||!shouldShow(note,time-span,0,1))return 9;
  if(shouldShow(note,time+1,0,1)||!shouldShow(note,time+1,0,0))return 10;
  if(shouldShow(note,time+span+2,0,0)||shouldShow(note,time,1,0))return 11;
  if(!shouldShow(note,time-100,0,1)||shouldShow(note,time+100000,0,1)||
     !shouldShow(note,time-100,0,1))return 12;
 }
 // Quantized audio positions at different music speeds and refresh rates.
 for(int hz=60;hz<=120;hz+=60)for(int r=1;r<=4;r++){
  PlayClock c={0};double rate=.5*r,prev=0,read=0;
  for(int i=0;i<12*hz;i++){
   double t=i/(double)hz;
   int sample=t-read>=.04||!i;
   if(sample)read=t;
   double a=advance(&c,20+t,sample?(int)(t*40)*rate/40.:-1,rate);
   if(__builtin_fabs(a-rate*t)>.03*rate)return 5;
   if(i&&__builtin_fabs((a-prev)*hz/rate-1)>.101)return 6;
   prev=a;
  }
  if(advance(&c,36,30,rate)!=30)return 7;
  c=(PlayClock){37,90,0};
  if(advance(&c,37.25,0,rate)!=90||advance(&c,37.25,1,rate)!=90)return 44;
  if(advance(&c,37.52,90.5,rate)!=90.5)return 45;
  c=(PlayClock){0};
  if(advance(&c,37,3.25,rate)!=3.25)return 8;
 }
 int notes[]={0,120,120,300,420,500};
 if(lowerNote(notes,6,120)!=1||lowerNote(notes,6,340)!=4||lowerNote(notes,6,501)!=6)return 1;
 for(int i=10;i<=40;i++)for(int w=5;w<=40;w++)for(int f=5;f<=80;f++)for(int j=0;j<=1;j++)for(int k=0;k<=1;k++){
  Settings s={i/20.,w/20.,f/20.,j,k};
  Mapping m=mapping(s,1.5);
  double hit=65000+123+75*s.rate;
  double tick=gameClock(m,hit,123,75,0);
  if(__builtin_fabs(tick-65000*m.scale)>.001)return 2;
  if(__builtin_fabs((65/(m.scale*s.rate))-65*s.window/(j?1:s.rate))>.0001)return 3;
  if(__builtin_fabs(m.scale*s.rate*m.commandSpeed-1.5*s.flow*(k?1:s.rate))>.0001)return 4;
 }
 return 0;
}
