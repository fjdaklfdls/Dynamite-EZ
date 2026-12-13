#import "runtime.h"
#include "timing.h"
static Obj timeClass,notesClass,controller,command,chartClass,pauseClass,judgeClass,behaviour,transformClass;
static Obj timeField,playingField,pauseField,noteField,judgeField,trashField,sourceField,flowField;
static Obj settingsClass,refsClass,componentClass,appClass,cacheField;
typedef struct { const char *image; void *base; const char *symbol; void *address; } DTImage;
extern int dladdr(const void *addr,DTImage *out);
static unsigned char *practiceFlag;
static int *windowOverrides;
static BOOL setCutoffs(Cutoffs c,BOOL dynamix){
 if(!windowOverrides||!practiceFlag||(dynamix&&!*practiceFlag))return NO;
 windowOverrides[0]=dynamix?c.perfect:0;
 windowOverrides[1]=dynamix?c.good:0;
 windowOverrides[2]=dynamix?c.miss:0;
 return YES;
}
static BOOL protectAttempt(BOOL protect){
 if(!practiceFlag){
  DTImage info={0};
  if(!domain_get||!dladdr((const void*)domain_get,&info)||!info.base)return NO;
  unsigned char *base=info.base;
  // These are the three build-59 record gates in score_policy.py.
  if(*(unsigned*)(base+0x976834)!=0x17da3fbb||*(unsigned*)(base+0x976a08)!=0x17da3f4e||
     *(unsigned*)(base+0x97c958)!=0x17da2782)return NO;
  for(int i=0;i<3;i++){
   unsigned *gate=(unsigned*)(base+0x6720+i*32);
   if(gate[0]!=0xb000cd90||gate[1]!=0x39486210||gate[2]!=0x34000050||gate[3]!=0xd65f03c0)return NO;
  }
  unsigned sites[]={0x970c14,0x970cb0,0x9711d0,0x9711fc,0x971204,0x971208,0x971cb0,0x971cec};
  for(int i=0;i<8;i++){
   unsigned dest=0x6620+32*i;
   if(*(unsigned*)(base+sites[i])!=(0x14000000u|(((dest-sites[i])>>2)&0x3ffffffu)))return NO;
  }
  practiceFlag=base+0x19b7218;windowOverrides=(int*)(practiceFlag+4);
 }
 if(!protect)setCutoffs((Cutoffs){0},NO);
 __atomic_store_n(practiceFlag,(unsigned char)protect,__ATOMIC_SEQ_CST);
 return __atomic_load_n(practiceFlag,__ATOMIC_SEQ_CST)==protect;
}
static BOOL engineReady(void){
 if(timeField)return YES;
 if(!bindPlayer())return NO;
 Obj ar=domain_assembly_open(domain_get(),"DnArchived");
 if(!ar)return NO;
 Obj img=assembly_get_image(ar);
 command=class_from_name(img,"","Command");notesClass=class_from_name(img,"","NoteData");
 timeClass=class_from_name(game,"","TimeControlSystem");controller=class_from_name(game,"","PlaybackSystem");
 chartClass=class_from_name(game,"","ChartInfoManager");pauseClass=class_from_name(game,"","PauseButton");
 judgeClass=class_from_name(game,"","NJudge");behaviour=class_from_name(core,"UnityEngine","Behaviour");
 transformClass=class_from_name(core,"UnityEngine","Transform");
 componentClass=class_from_name(core,"UnityEngine","Component");
 appClass=class_from_name(core,"UnityEngine","Application");
 settingsClass=class_from_name(game,"","UI1SettingsPanel");
 refsClass=class_from_name(game,"","GlobalObjectRefs");
 if(!componentClass||!appClass||!settingsClass||!refsClass)return NO;
 if(!timeClass||!controller||!chartClass||!pauseClass||!judgeClass||!command||!notesClass||!behaviour||!transformClass)return NO;
 playingField=class_get_field_from_name(timeClass,"mIsPlaying");pauseField=class_get_field_from_name(pauseClass,"isPausing");
 noteField=class_get_field_from_name(notesClass,"Time");judgeField=class_get_field_from_name(notesClass,"Judge");
 trashField=class_get_field_from_name(notesClass,"TrashCounter");sourceField=class_get_field_from_name(controller,"audioSource");
 flowField=class_get_field_from_name(command,"Speed");
 cacheField=class_get_field_from_name(notesClass,"activeCache");
 if(!cacheField)return NO;
 if(!playingField||!pauseField||!noteField||!judgeField||!trashField||!sourceField||!flowField)return NO;
 timeField=class_get_field_from_name(timeClass,"timeCur");return timeField!=0;
}
static void readStatic(Obj c,const char *name,void *dst){
 Obj f=c?class_get_field_from_name(c,name):0;if(f)field_static_get_value(f,dst);
}
static void setStatic(Obj c,const char *name,void *v){
 Obj f=c?class_get_field_from_name(c,name):0;if(f)field_static_set_value(f,v);
}
static Obj getRef(Obj c,const char *name){Obj v=0;readStatic(c,name,&v);return v;}
// The title screen plays UI1Credits with eleven native text cards. Keep the
// existing spacing, animation and original names. Only extend the short
// Maintenance card, with a separate EZ heading in the same formatting.
static BOOL installEZCredit(void){
 Obj cls=class_from_name(game,"","UI1Credits");
 Obj array=class_from_name(get_corlib(),"System","Array");
 if(!cls||!array)return NO;
 runtime_class_init(cls);
 Obj cards=getRef(cls,"credits");
 if(!cards||array_length(cards)!=11)return NO;
 NSString *byline=@"\n\n<b><size=48>Dynamite EZ</size></b>\n<size=32>Dynamite · Directed by omegaPi\nCode · omegaPi / 北海若\nEZ base · iOS 1.0.2 (59) via GitHub\nEDTA-gif/dynamite-charts-repository\nEZ modifications · 报波 (UP)</size>";
 for(int i=0;i<11;i++){
  NSString *original=textOf(((Obj*)((char*)cards+32))[i]);
  if(![original hasPrefix:@"<b><size=54>Maintenance</size></b>\n"])continue;
  if([original hasSuffix:byline])return YES;
  if(original.length>96)return NO;
  NSString *combined=[original stringByAppendingString:byline];
  Obj it=0,m;
  while((m=class_get_methods(array,&it))){
   if(strcmp(method_get_name(m),"SetValue")||method_get_param_count(m)!=2||
      type_get_type(method_get_param(m,0))!=28||type_get_type(method_get_param(m,1))!=8)continue;
   Obj value=string_new(combined.UTF8String),ex=0;
   if(!value)return NO;
   void *args[]={value,&i};
   runtime_invoke(m,cards,args,&ex);
   return !ex&&[textOf(((Obj*)((char*)cards+32))[i])isEqualToString:combined];
  }
 }
 return NO;
}
static int getInt(Obj c,const char *name){int v=0;readStatic(c,name,&v);return v;}
static BOOL flag(Obj f){BOOL v=NO;if(f)field_static_get_value(f,&v);return v;}
static BOOL modeFlag(Obj c,const char *fieldName){
 return c&&flag(class_get_field_from_name(c,fieldName));
}
static void assign(Obj o,const char *n,void *v){
 if(!o)return;Obj f=class_get_field_from_name(object_get_class(o),n);if(f)field_set_value(o,f,v);
}
static Obj *elements(Obj list,int *n){
 Obj a=ref(list,"_items");*n=number(list,"_size");
 if(!a||*n<=0||*n>200000||array_length(a)<(unsigned)*n){*n=0;return 0;}
 return (Obj*)((char*)a+32);
}
static Obj song(Obj v){
 int i=number(v,"<CurrentActive>k__BackingField"),n;
 Obj *s=elements(ref(v,"songs"),&n);
 return s&&i>=0&&i<n?s[i]:0;
}
static BOOL call0(Obj instance,const char *method){
 if(!instance)return NO;BOOL success;
 invoke(object_get_class(instance),instance,method,0,0,0,&success);return success;
}
static BOOL enabled(Obj instance,BOOL on){
 if(!instance)return NO;BOOL ok;void *args[]={&on};
 invoke(behaviour,instance,"set_enabled",1,2,args,&ok);return ok;
}
static void volume(Obj audio,float v){
 if(audio){void *args[]={&v};invoke(object_get_class(audio),audio,"set_volume",1,12,args,0);}
}
static Obj componentObject(Obj c){
 return c?invoke(componentClass,c,"get_gameObject",0,0,0,0):0;
}
static BOOL setVisible(Obj go,BOOL on){
 if(!go)return NO;
 BOOL ok;void *args[]={&on};
 invoke(object_get_class(go),go,"SetActive",1,2,args,&ok);return ok;
}
// The same object that PauseButton._trigger switches. The music, gameplay
// camera and playfield live outside this canvas.
static Obj pauseCanvas(void){return ref(getRef(refsClass,"Instance"),"Canvas");}
static BOOL isLive(Obj instance){
 Obj v=instance?invoke(behaviour,instance,"get_isActiveAndEnabled",0,0,0,0):0;
 return v&&*(BOOL*)object_unbox(v);
}
// The game creates a separate ribbon GameObject when a hold comes into
// view. A seek can take its anchors off screen before its fade completes.
// Retire only those transient ribbons. Never destroy the note endpoints.
static void clearDetachedRibbons(void){
 Obj cls=class_from_name(game,"","HoldNScaling"),unity=class_from_name(core,"UnityEngine","Object");
 if(!cls||!unity)return;
 BOOL inactive=NO;void *args[]={type_get_object(class_get_type(cls)),&inactive};
 Obj a=invoke(unity,0,"FindObjectsOfType",2,0,args,0);
 if(!a)return;
 Obj *ribbons=(Obj*)((char*)a+32);
 for(unsigned i=0;i<array_length(a);i++){
  Obj r=ribbons[i],begin=ref(r,"Begin"),end=ref(r,"End");
  if(!begin||!end)continue;
  Obj head=ref(r,"mBeginData");
  if(head&&isLive(head)&&!ref(r,"mDestroyCoroutine"))continue;
  Obj body=componentObject(r);
  if(!body||body==componentObject(begin)||body==componentObject(end))continue;
  if(setVisible(body,NO)){void *one[]={body};invoke(unity,0,"Destroy",1,0,one,0);}
 }
}
static int targetFPS(void){
 Obj boxed=invoke(appClass,0,"get_targetFrameRate",0,0,0,0);
 return boxed?*(int*)object_unbox(boxed):0;
}
static void setTargetFPS(int fps){
 void *args[]={&fps};invoke(appClass,0,"set_targetFrameRate",1,8,args,0);
}
static void songProgress(double fraction){
 Obj image=ref(getRef(controller,"placeHolder"),"SongProgress");
 Obj tr=image?invoke(componentClass,image,"get_transform",0,0,0,0):0;
 // Match the original 960-unit horizontal progress bar.
 int axis=0;float width=960*bound(fraction,0,1);void *args[]={&axis,&width};
 if(tr)invoke(class_from_name(core,"UnityEngine","RectTransform"),tr,"SetSizeWithCurrentAnchors",2,0,args,0);
}
static void moveList(Obj view,float value){
 Obj scroll=ref(ref(view,"Refs"),"SongListScroller");
 if(!scroll)return;
 call0(scroll,"StopMovement");float y=1-value;void *args[]={&y};
 invoke(object_get_class(scroll),scroll,"set_verticalNormalizedPosition",1,12,args,0);
}
typedef struct {int level,index;} Row;
static int order(const void *a,const void *b){
 const Row *x=a,*y=b;
 return x->level==y->level?x->index-y->index:(x->level>y->level?1:-1);
}
static BOOL applyOrder(Obj *songs,Obj *transforms,Row *rows,int n,int direction){
 for(int i=0;i<n;i++){
  int size,level=100000;Obj *lv=elements(ref(songs[i],"Level"),&size);
  for(int j=0;j<size;j++){
   int num=chartLevel([textOf(lv[j]) UTF8String]);
   if(num>=0&&direction*num<level)level=direction*num;
  }
  rows[i]=(Row){direction?level:0,i};
 }
 qsort(rows,n,sizeof(Row),order);
 // Reorder the paired views only. Their original song IDs, Unity listeners
 // and indices continue to refer to the game's own model.
 for(int j=n-1;j>=0;j--){
  for(int b=0;b<2;b++){
   BOOL ok=NO;
   invoke(transformClass,transforms[2*rows[j].index+b],"SetAsFirstSibling",0,0,0,&ok);
   if(!ok)return NO;
  }
 }
 return YES;
}
static BOOL arrange(Obj view,int direction,int previous){
 Obj list=ref(ref(view,"Refs"),"SongListView");
 int n,k;Obj *songs=elements(ref(view,"songs"),&n),*items=elements(ref(list,"ItemList"),&k);
 if(!n||n!=k||n>10000)return NO;
 Row *rows=calloc(n,sizeof(Row));Obj *tr=calloc(2*n,sizeof(Obj));
 if(!rows||!tr){free(rows);free(tr);return NO;}
 // Validate both halves of every visible row before mutating the layout.
 for(int i=0;i<2*n;i++){
  Obj go=ref(items[i/2],i%2?"Inactive":"Active");
  tr[i]=go?invoke(object_get_class(go),go,"get_transform",0,0,0,0):0;
  if(!tr[i]){free(rows);free(tr);return NO;}
 }
 BOOL ok=applyOrder(songs,tr,rows,n,direction);
 if(!ok)applyOrder(songs,tr,rows,n,previous);
 free(rows);free(tr);call0(list,"RequestRefreshLayout");
 return ok;
}
static void report(NSString *event){
 static NSString *lastStatus;
 if([lastStatus isEqualToString:event])return;
 lastStatus=event;
 NSString *dest=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Caches/SinglePlay-status.txt"];
 [event writeToFile:dest atomically:YES encoding:4 error:0];
}
