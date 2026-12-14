// All frames are in UIKit points. Unity centers a 960 x 540 canvas in
// the full window. Insets constrain EZ controls without moving that canvas.
typedef struct { Rect safe,game; } EZViewport;
static EZViewport viewport(UIView *window){
 Size s=window.bounds.size;
 Insets i=window.safeAreaInsets;
 double w=bound(s.w,0,s.h*16/9),h=w*9/16;
 return (EZViewport){frame(i.left,i.top,s.w-i.left-i.right,s.h-i.top-i.bottom),
                     frame((s.w-w)/2,(s.h-h)/2,w,h)};
}
static double endX(Rect r){return r.origin.x+r.size.w;}
static double endY(Rect r){return r.origin.y+r.size.h;}
static double midX(Rect r){return r.origin.x+r.size.w/2;}
static double midY(Rect r){return r.origin.y+r.size.h/2;}
static BOOL sameFrame(Rect a,Rect b){
 return a.origin.x==b.origin.x&&a.origin.y==b.origin.y&&a.size.w==b.size.w&&a.size.h==b.size.h;
}
typedef enum { ShortMenu, PhoneMenu, FullMenu } MenuFit;
typedef struct { MenuFit fit; Rect buttons[6],slider,more; } SongMenu;
static SongMenu songMenu(EZViewport v){
 Rect g=v.game,s=v.safe;
 double w=g.size.w,h=g.size.h,cx=g.origin.x+.5235*w;
 double x=g.origin.x+.447*w,right=bound(endX(g)-.007*w,x,endX(s)-6);
 double room=right-x;
 SongMenu m={0};
 // The native Back button ends at y=.055w and Delete starts at .127w.
 // On a short display use the space between the filter and options instead.
 if(w<664||room<350){
  m.fit=ShortMenu;
  double width=.161*w;
  m.buttons[1]=frame(cx-width/2,g.origin.y+.071*w,width,44);
  m.more=frame(cx-width/2,endY(m.buttons[1])+5,width,44);
  m.slider=frame(cx-22,g.origin.y+.588*h,44,.202*h);
  return m;
 }
 m.fit=room>=525?FullMenu:PhoneMenu;
 double gap=m.fit==FullMenu?6:4,y=g.origin.y+.091*w-22;
 double sizes[]={108,84,92,123,106,105};
 if(m.fit==PhoneMenu){sizes[0]=68;sizes[1]=64;sizes[2]=68;sizes[3]=98;sizes[4]=56;}
 int count=m.fit==FullMenu?6:5;
 double unit=(room-gap*(count-1))/(m.fit==FullMenu?618:354);
 for(int j=0;j<count;j++){
  Rect r=frame(x,y,sizes[j]*unit,44);
  if(m.fit==PhoneMenu&&j==4)m.more=r;else m.buttons[j]=r;
  x+=r.size.w+gap;
 }
 // A 44 pt track fits between the selected row and the native play arrow
 // only once the 16:9 canvas is wide enough. Otherwise stop above the row.
 if(w<792)m.slider=frame(cx-22,y+51,44,g.origin.y+.423*h-y-51);
 else m.slider=frame(cx-22,g.origin.y+.355*h,44,.432*h);
 return m;
}
static void positionTrack(UISlider *slider,Rect r){
 // Sliders rotate by a quarter turn. Setting frame on a transformed view
 // is undefined, so update unrotated bounds and the final center.
 [slider setBounds:frame(0,0,r.size.h,r.size.w)];
 [slider setCenter:(Point){midX(r),midY(r)}];
}
