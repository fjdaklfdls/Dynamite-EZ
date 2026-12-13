// Source time is in original song milliseconds. Window scaling works
// independently of the chosen judgment and scroll velocity.
typedef struct { double rate, window, flow; int lockWindow,lockFlow,dynamix; } Settings;
typedef struct { int perfect,good,miss; } Cutoffs;
// Dynamix Wiki, Combo / Scope of judgment. Tier 1 is Casual, 2 Normal.
// Unity's CMap loader already converted bars to beats per minute.
static inline Cutoffs cutoffs(int dynamix,double bpm,int tier){
 if(!dynamix)return (Cutoffs){65,165,250};
 double x=15000./(!(bpm>=120)?120:bpm>160?160:bpm);
 return (Cutoffs){(int)(.5+x*(tier==1?1:.625)),
                  (int)(.5+x*((tier==1||tier==2)?2:1.625)),(int)(.5+2.5*x)};
}
typedef struct { double scale, realWindow, velocity, commandSpeed; } Mapping;
static inline Mapping mapping(Settings s,double baseSpeed){
 double window=s.window/(s.lockWindow?1:s.rate);
 double speed=s.flow*(s.lockFlow?1:s.rate);
 return (Mapping){1/(s.rate*window),window,speed,baseSpeed*speed*window};
}
static inline double gameClock(Mapping m,double audioMs,double chartOffset,double touchDelay,double localOffset){
 // Chart offset belongs to song time. Device latency is in real time.
 return (audioMs-chartOffset)*m.scale-touchDelay/m.realWindow+localOffset;
}
// Match the float written to Unity and the integer cast in CurrentTimeMillis.
static inline int noteClock(Mapping m,double audioMs,int offset,int delay,int local){
 return (int)(float)gameClock(m,audioMs,offset,delay,local)-local;
}
static inline double bound(double t,double min,double max){return t<min?min:t>max?max:t;}
// A and B are song times. The cursor can always explore the full track.
typedef struct {double a,b,cursor,duration;} PracticeRange;
typedef enum {NoMarker,StartMarker,Playhead,EndMarker} Marker;
static inline PracticeRange wholeSong(double duration){
 return (PracticeRange){0,duration,0,duration};
}
static inline int repeating(PracticeRange r){return r.a>0||r.b<r.duration;}
static inline int outsideLoop(PracticeRange r){
 return repeating(r)&&(r.cursor<r.a||r.cursor>=r.b);
}
static inline double resumePosition(PracticeRange r){
 if(repeating(r))return outsideLoop(r)?r.a:r.cursor;
 return r.cursor>=r.duration-.04?0:r.cursor;
}
static inline double markerTime(PracticeRange r,Marker marker){
 return marker==StartMarker?r.a:marker==EndMarker?r.b:r.cursor;
}
static inline void moveMarker(PracticeRange *r,Marker marker,double t){
 double gap=r->duration<.5?r->duration:.5;
 if(marker==StartMarker)r->a=bound(t,0,r->b-gap);
 if(marker==EndMarker)r->b=bound(t,r->a+gap,r->duration);
 if(marker==Playhead)r->cursor=bound(t,0,r->duration);
}
// Coordinates relative to the left end and the vertical center of the
// track. Separate touch rows keep all three handles usable at the same x.
static inline Marker pickMarker(PracticeRange r,double width,double x,double y,double *grab){
 *grab=0;
 if(r.duration<=0||width<=0||y< -66||y>66)return NoMarker;
 Marker m=y< -22?StartMarker:y>22?EndMarker:Playhead;
 double delta=x-width*markerTime(r,m)/r.duration;
 if(delta>=-24&&delta<=24)*grab=delta;
 else if(m!=Playhead)return NoMarker;
 return m;
}
static inline double dragTime(double x,double grab,double width,double duration){
 return bound((x-grab)/width,0,1)*duration;
}
// Interpolate between audio position reports. The player may repeat a
// position for several display frames. Keep advancing at the requested
// rate and ease out small offsets without ever stepping backwards.
typedef struct { double stamp, position, correction; } PlayClock;
// A stopped decoder can return zero before its delegate runs. Use the
// last chart clock until a seek, successful completion, or a valid sample.
static inline double resumeSample(PlayClock c,double start,double sample,double duration,double rate){
 double last=c.stamp?c.position:start;
 if(!(sample>=0&&sample<=duration)||sample<last-.12*rate||sample>last+.25*rate)sample=last;
 return bound(sample,0,duration);
}
static inline double pauseScale(double width,double height){
 return bound(height/520.,.4,1);
}
static inline double browseScale(double width){
 return bound((width-398)/434.,.32,1);
}
static inline double advance(PlayClock *c,double now,double sample,double rate){
 double dt=now-c->stamp;
 if(!c->stamp||dt<=0||dt>.2){
  if(!(sample>=0))sample=c->position+bound(dt,0,.2)*rate;
  // A hitch can coincide with the decoder reporting zero. Only a
  // deliberate seek, which clears stamp, may move the clock backwards.
  if(c->stamp&&sample<c->position)sample=c->position;
  *c=(PlayClock){now,sample,0};
  return sample;
 }
 double next=c->position+dt*rate;
 if(sample>=0){
  double error=sample-next;
  if(error>.09*rate||error<-.09*rate){
   next=sample;c->correction=0;
  }else c->correction=error;
 }
 double step=bound(c->correction*dt*6,-dt*rate*.10,dt*rate*.10);
 c->correction-=step;
 c->position=next+step<c->position?c->position:next+step;
 c->stamp=now;
 return c->position;
}
static inline int lowerNote(const int *times,int count,double target){
 int l=0,r=count;
 while(l<r){int mid=l+(r-l)/2;if(times[mid]<target)l=mid+1;else r=mid;}
 return l;
}
// LateUpdate only moves a tap or chain note inside this lane's travel
// time. Outside that interval an enabled sprite keeps its last position.
typedef struct { int time,travel; unsigned char side,head,tail,shown; } NoteView;
static inline int travelTime(int side,float speed){return (int)((side?515.f:616.f)/speed);}
static inline int shouldShow(NoteView v,int now,int judged,int preview){
 int dt=v.time-now;
 return !judged&&dt<=v.travel&&dt>=(preview?0:-v.travel-1);
}
