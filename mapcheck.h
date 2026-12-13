// CMap validation is shared by the NSXMLParser delegate and the host tests.
// IDs can be sparse and need only be unique inside their own lane.
typedef struct {double time;int lane,id,kind,sub,used;} DTNote;
typedef struct {
 DTNote *notes;
 int count,capacity,depth,lane,wrapper,inNote,fields,field,bar,offset,invalid;
 double tempo,shift,last;
} DTMap;
enum {MapTempo=1,MapShift=2,MapTime=4,MapKind=8,MapId=16,MapPos=32,MapWidth=64,MapSub=128};
static int mapEnter(DTMap *s,const char *tag){
 if(!tag||s->field||++s->depth>48)return 0;
 if(s->depth==1)return !strcmp(tag,"CMap");
 if(s->depth==2){
  if(!strcmp(tag,"m_notes"))s->lane=1;
  else if(!strcmp(tag,"m_notesLeft"))s->lane=2;
  else if(!strcmp(tag,"m_notesRight"))s->lane=3;
  else if(!strcmp(tag,"m_barPerMin")){if(s->bar)return 0;s->field=MapTempo;}
  else if(!strcmp(tag,"m_timeOffset")){if(s->offset)return 0;s->field=MapShift;}
 }
 if(s->depth==3&&s->lane&&!strcmp(tag,"m_notes"))s->wrapper=1;
 if(!strcmp(tag,"CMapNoteAsset")){
  if(!s->lane||s->inNote||s->depth!=3+s->wrapper||s->count>=s->capacity)return 0;
  s->inNote=s->depth;s->fields=0;
  s->notes[s->count]=(DTNote){.lane=s->lane,.sub=-1};
 }else if(s->inNote&&s->depth==s->inNote+1){
  if(!strcmp(tag,"m_time"))s->field=MapTime;
  else if(!strcmp(tag,"m_type"))s->field=MapKind;
  else if(!strcmp(tag,"m_id"))s->field=MapId;
  else if(!strcmp(tag,"m_position"))s->field=MapPos;
  else if(!strcmp(tag,"m_width"))s->field=MapWidth;
  else if(!strcmp(tag,"m_subId"))s->field=MapSub;
  if(s->fields&s->field)return 0;
  s->fields|=s->field;
 }
 return 1;
}
static int mapLeave(DTMap *s,const char *text){
 if(s->field){
  if(!text||!*text)return 0;
  DTNote *n=s->inNote?s->notes+s->count:0;
  if(s->field==MapKind){
   n->kind=!strcmp(text,"NORMAL")?1:!strcmp(text,"CHAIN")?2:!strcmp(text,"HOLD")?3:!strcmp(text,"SUB")?4:0;
   if(!n->kind)return 0;
  }else{
   char *end=0;double v=strtod(text,&end);
   if(!end||*end||!(v>-1000000&&v<1000000))return 0;
   switch(s->field){
    case MapTempo:if(v<=0||v>=100000)return 0;s->tempo=v;s->bar=1;break;
    case MapShift:s->shift=v;s->offset=1;break;
    case MapTime:n->time=v;if(v>s->last)s->last=v;break;
    case MapId:if(v<0||v!=(int)v)return 0;n->id=(int)v;break;
    case MapSub:if(v< -1||v!=(int)v)return 0;n->sub=(int)v;break;
    case MapWidth:if(v<=0)return 0;break;
   }
  }
  s->field=0;
 }
 if(s->inNote&&s->depth==s->inNote){
  int required=MapTime|MapKind|MapId|MapPos|MapWidth;
  if((s->fields&required)!=required)return 0;
  if(s->notes[s->count].kind==3&&s->notes[s->count].sub<0)return 0;
  s->count++;s->inNote=0;
 }
 if(s->depth==3)s->wrapper=0;
 if(s->depth==2)s->lane=0;
 return --s->depth>=0;
}
static int mapCompare(const void *a,const void *b){
 const DTNote *x=a,*y=b;
 return x->lane==y->lane?x->id-y->id:x->lane-y->lane;
}
static int mapComplete(DTMap *s,double *duration){
 if(s->invalid||s->depth||!s->bar||!s->count)return 0;
 // The narrowest window and slowest rate can multiply times by eight.
 // Bound the full span (including a negative pickup and either offset
 // sign) in milliseconds before Unity casts to a signed 32-bit integer.
 double barMs=60000./s->tempo,earliest=0,latest=0;
 if(!(barMs>0&&barMs<3.4e38))return 0;
 for(int i=0;i<s->count;i++){
  double t=s->notes[i].time;
  if(!(fabs(t)*barMs<=260000000.))return 0;
  if(t<earliest)earliest=t;
  if(t>latest)latest=t;
 }
 if(!((latest-earliest+fabs(s->shift))*barMs<=260000000.))return 0;
 qsort(s->notes,s->count,sizeof(DTNote),mapCompare);
 for(int i=0;i<s->count;i++){
  DTNote *n=s->notes+i;
  if(i&&!mapCompare(n,n-1))return 0;
  if(n->kind!=3)continue;
  DTNote key={.lane=n->lane,.id=n->sub};
  int lo=0,hi=s->count;
  while(lo<hi){int mid=lo+(hi-lo)/2;if(mapCompare(s->notes+mid,&key)<0)lo=mid+1;else hi=mid;}
  if(lo==s->count)return 0;
  DTNote *tail=s->notes+lo;
  if(mapCompare(tail,&key)||tail->kind!=4||tail->time<n->time||tail->used)return 0;
  tail->used=1;
 }
 for(int i=0;i<s->count;i++)if(s->notes[i].kind==4&&!s->notes[i].used)return 0;
 if(duration){
  double length=(s->last+fabs(s->shift))*60/s->tempo+5;
  if(length>*duration)*duration=length;
 }
 return 1;
}
