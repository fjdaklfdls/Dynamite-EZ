#import "ios.h"
#include "launch.h"
#import "engine.h"

static Rect frame(double x,double y,double w,double h){return (Rect){{x,y},{w,h}};}
#include "adaptive.h"
static UIColor *tint(double r,double g,double b,double a){return [UIColor colorWithRed:r green:g blue:b alpha:a];}
static UIColor *bright(void){return tint(.91,.99,1,1);}
static UIColor *accent(void){return tint(.47,.99,.87,1);}
static UIColor *bar(void){return tint(.025,.04,.08,.80);}
static void title(UIButton *b,NSString *s){[b setTitle:s forState:0];}
static NSString *clockText(double t){
 int cs=(int)round(t*100);
 return [NSString stringWithFormat:@"%02d:%02d:%02d.%02d",cs/360000,cs/6000%60,cs/100%60,cs%100];
}
static UILabel *label(UIView *parent,NSString *text,Rect r,double size){
 UILabel *v=[[UILabel alloc]initWithFrame:r];[v setText:text];[v setFont:[UIFont systemFontOfSize:size weight:.4]];
 [v setTextColor:bright()];[v setAdjustsFontSizeToFitWidth:YES];[parent addSubview:v];return v;
}
static UIView *strip(UIView *parent,Rect r,UIColor *color){
 UIView *v=[[UIView alloc]initWithFrame:r];[v setBackgroundColor:color];[parent addSubview:v];return v;
}
static UILabel *readout(UIView *parent,Rect rect,double size,UIColor *color){
 UILabel *v=label(parent,@"",rect,size);[v setTextColor:color];[v setTextAlignment:1];
 [v setFont:[UIFont monospacedDigitSystemFontOfSize:size weight:.5]];
 [v setBackgroundColor:bar()];[v.layer setCornerRadius:9];[v setClipsToBounds:YES];return v;
}
static UIView *knob(UIView *parent,UIColor *color,NSString *letter){
 UIView *v=strip(parent,frame(0,0,28,28),color);[v.layer setCornerRadius:14];
 if(letter){UILabel *l=label(v,letter,v.bounds,14);[l setTextAlignment:1];}
 return v;
}
static unsigned keep(Obj o){return o?gchandle_new(o,NO):0;}
static Obj unwrap(unsigned h){return h?gchandle_get_target(h):0;}
static void drop(unsigned *h){if(*h)gchandle_free(*h);*h=0;}
#include "covers.h"
#include "install.h"
#include "scan.h"

// Use an opaque dark track surround, a light outline and a bright thumb
// so the two list controls remain visible over artwork of either polarity.
@interface DTListSlider:UISlider
@end
@implementation DTListSlider
-(Rect)trackRectForBounds:(Rect)r {
 // Short rails on compact phones need the full travel for the thumb.
 double inset=bound((r.size.w-90)*.25,0,11);
 return frame(inset,(r.size.h-6)*.5,r.size.w-2*inset,6);
}
@end

// Unity owns the play/continue icon on the top-center score bar. Only
// pass that part of the background through to Unity's own collider.
@interface DTPauseShade:UIView
@end
@implementation DTPauseShade
-(UIView*)hitTest:(Point)p withEvent:(id)event {
 UIView *hit=[super hitTest:p withEvent:event];
 Size s=self.bounds.size;
 if(hit==self&&!self.tag&&fabs(p.x-s.w*.5)<s.w*.08&&p.y<s.h*.32)return nil;
 return hit;
}
@end
@interface DTLab:NSObject {
 DTInstaller *installer;
 __weak UIDocumentPickerViewController *picker;
 BOOL exportingZIP;
 int libraryOrder,libraryCategory,storeOrder,storeFilter;
 unsigned transferNumber;
 NSOperationQueue *cleanupQueue;
 NSURLSessionDownloadTask *transfer;
 NSURLSessionDownloadTask *artTask;
 unsigned artGeneration;
 BOOL coversOff;
 UIButton *coverButton;
 double artAfter;
 DTExport *outgoing;
 double localScroll,storeScroll;
 BOOL inStore;
 UIButton *storeButton,*exportButton,*gridImport,*gridScan;
 UILabel *gridTitle,*storeSource;
 NSMutableDictionary *selections;
 NSDictionary *exportRows;
 NSString *localQuery,*storeQuery;
 UIButton *importButton,*scanButton;
 DTChartScan *scanner;
 NSOperationQueue *inspectionQueue;
 DTArchive *pendingZIP;
 BOOL importConfirmed;
 NSDictionary *pendingResults,*shownImports;
 UIView *importShade;
 UILabel *importStatus;
 UIButton *browse,*defaultOrder,*titleOrder,*levelOrder,*category;
 UIView *browser;
 UIView *gridHeader,*gridMenu,*toolsShade;
 UIButton *gridSort,*gridFiles,*clearFilter;
 UIButton *gridBack,*moreButton,*cancelTransfer;
 EZViewport lastViewport,gridViewport;
 double layoutCheckAt;
 UICollectionView *tiles;
 UISearchBar *search;
 UILabel *songCount,*emptyGrid;
 NSMutableArray *catalog,*results;
 NSCache *coverCache;
 NSString *searchText;
 double savedScroll,tileSize,tileHeight,lastCoverTick;
 int browseOrder,browseCategory,selectedIndex;
 BOOL coversPending;
 UIView *window,*shade,*card,*timeline;
 CADisplayLink *display;
 UIButton *toggle,*sort,*mainAction,*flowLock,*winLock;
 UIButton *customButton,*customJudge,*practiceJudge,*customStart;
 UIView *customShade,*resultStrip;
 UISlider *customRate,*customFlow,*customWindow;
 UILabel *customRateText,*customFlowText,*customWindowText;
 NSString *selectedTier,*customSongPath,*resultText;
 unsigned resultSprite,resultTexture;
 int selectedDifficulty,chartTier;
 float chartBPM;
 Settings customSettings,practiceSettings;
 BOOL customRun,customPaused,customEnding,customLoaded,audioEnded;
 BOOL submitHeld,priorArmed,waitingHint,singleDeparture;
 double audioStoppedAt,resumeAt,primingSince;
 double launchAt,endAt,checkSceneAt;
 UISlider *navigation,*gridNavigation,*rateSlider,*judgeSlider,*flowSlider;
 UIView *selectedSpan,*aLine,*bLine,*cursorLine,*aKnob,*bKnob,*cursorKnob,*timeActions;
 UILabel *aLabel,*bLabel;
 UILabel *timeLabel,*rateLabel,*windowLabel,*speedLabel,*details,*heading;
 NSString *songName,*audioPath;
 AVAudioPlayer *audio;
 unsigned hClock,hPause,hJudge,hAudio,hNotes;
 Obj lastList;
 BOOL armed,active,editing,changed,demo,oldBleed,oldSubmit,wasSelecting,blocked;
 BOOL optionsOpen,scrubbing,previewDirty,oldAuto,sortedTimes;
 int previousFPS,pastBoundary;
 int viewStart,viewEnd;
 BOOL viewsReady,waitingForAudio;
 double audioStart;
 NoteView *views;
 PlayClock playClock;
 int ordering,count,*times,offset,delay,localOffset;
 float baseSpeed;
 double lastMenu,lastSample,lastChart,lastSync,lastProgress;
 double nextOrderAt;
 int settlingFrames;
 PracticeRange range,rangeAtTouch;
 Marker dragging;
 double trackWidth,grabOffset;
 BOOL firstStart;
 Settings settings;Mapping map;
}
@end
static DTLab *lab;
@implementation DTLab
-(UIButton*)button:(NSString*)s on:(UIView*)parent rect:(Rect)r action:(SEL)sel {
 UIButton *b=[UIButton buttonWithType:1];[b setFrame:r];title(b,s);
 [b setTitleColor:bright() forState:0];[b setBackgroundColor:bar()];
 [b.titleLabel setFont:[UIFont systemFontOfSize:16 weight:.55]];[b.layer setCornerRadius:r.size.h*.48];
 [b.titleLabel setAdjustsFontSizeToFitWidth:YES];
 // A pale inner stroke keeps buttons distinct on black chart backgrounds.
 [b.layer setBorderWidth:1.5];[b.layer setBorderColor:[tint(.87,.96,1,.82) CGColor]];
 [b addTarget:self action:sel forControlEvents:64];[parent addSubview:b];return b;
}
-(UISlider*)slider:(UIView*)parent rect:(Rect)r low:(float)lo high:(float)hi action:(SEL)sel {
 UISlider *v=[[UISlider alloc]initWithFrame:r];[v setMinimumValue:lo];[v setMaximumValue:hi];[v setMinimumTrackTintColor:accent()];
 [v addTarget:self action:sel forControlEvents:4096];[parent addSubview:v];return v;
}
-(UISlider*)listSlider:(UIView*)parent length:(double)length action:(SEL)sel {
 DTListSlider *v=[[DTListSlider alloc]initWithFrame:frame(0,0,length,44)];
 [v setBackgroundColor:tint(.025,.05,.09,.94)];
 [v.layer setBorderWidth:1.5];[v.layer setBorderColor:[bright() CGColor]];[v.layer setCornerRadius:22];
 [v setMinimumTrackTintColor:accent()];[v setMaximumTrackTintColor:tint(.61,.72,.82,1)];
 [v setThumbTintColor:bright()];
 [v setTransform:(Affine){0,1,-1,0,0,0}];
 [v addTarget:self action:sel forControlEvents:4096];[parent addSubview:v];return v;
}
-(void)boot:(id)sender {
 window=[[UIApplication sharedApplication] keyWindow];
 if(!window||!engineReady()){[self performSelector:@selector(boot:) withObject:nil afterDelay:1];return;}
 installEZCredit();
 // Reclaim abandoned transfers off the render thread.
 cleanupQueue=[NSOperationQueue new];
 [cleanupQueue addOperationWithBlock:^{@autoreleasepool{sweepStaging();}}];
 customSettings=settings=(Settings){1,1,1,1,1,0};
 toggle=[self button:@"Practice  OFF" on:window rect:frame(0,0,175,38) action:@selector(arm:)];
 sort=[self button:@"Difficulty ↕" on:window rect:frame(0,0,138,36) action:@selector(sort:)];
 browse=[self button:@"Browse" on:window rect:frame(0,0,118,36) action:@selector(openBrowser:)];
 scanButton=[self button:@"Scan & Fix" on:window rect:frame(0,0,106,36) action:@selector(scanCharts:)];
 importButton=[self button:@"Import ZIP" on:window rect:frame(0,0,124,36) action:@selector(importZIP:)];
 customButton=[self button:@"Custom" on:window rect:frame(0,0,106,36) action:@selector(openCustom:)];
 moreButton=[self button:@"More" on:window rect:frame(0,0,80,44) action:@selector(openTools:)];
 navigation=[self listSlider:window length:220 action:@selector(scroll:)];
 [self hideSelection];
 report(@"Ready for Single Play");
 display=[CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];
 [display addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
}
-(void)hideSelection {
 [toolsShade removeFromSuperview];toolsShade=nil;
 [moreButton setHidden:YES];
 [toggle setHidden:YES];[navigation setHidden:YES];[sort setHidden:YES];[browse setHidden:YES];[importButton setHidden:YES];[scanButton setHidden:YES];[customButton setHidden:YES];
}
// A dismissed Files sheet can outlive its presentation. The weak picker is
// an identity check for callbacks only. Never use its lifetime as a UI lock.
-(BOOL)sheetVisible {
 UIViewController *sheet=window.rootViewController.presentedViewController;
 while(sheet){
  UIView *view=sheet.viewIfLoaded;
  if(sheet.isBeingPresented||(view.window&&!view.isHidden))return YES;
  sheet=sheet.presentedViewController;
 }
 return NO;
}
-(void)showSelection {
 if(optionsOpen||active||!wasSelecting||browser||customShade||customRun||installer||scanner||pendingZIP||importShade||[self sheetVisible])return;
 if(toolsShade)return;
 // Keep the Unity window during Files and keyboard window transitions.
 if(!window.rootViewController.viewIfLoaded.window){
  UIView *current=[[UIApplication sharedApplication] keyWindow];
  if(current.rootViewController.viewIfLoaded.window)window=current;
 }
 if(toggle.superview!=window)[window addSubview:toggle];
 if(sort.superview!=window)[window addSubview:sort];
 if(browse.superview!=window)[window addSubview:browse];
 if(scanButton.superview!=window)[window addSubview:scanButton];
 if(importButton.superview!=window)[window addSubview:importButton];
 if(customButton.superview!=window)[window addSubview:customButton];
 if(moreButton.superview!=window)[window addSubview:moreButton];
 if(navigation.superview!=window)[window addSubview:navigation];
 EZViewport v=viewport(window);
 SongMenu layout=songMenu(v);
 UIButton *buttons[]={sort,browse,customButton,toggle,importButton,scanButton,moreButton};
 BOOL changedLayout=navigation.isHidden||!sameFrame(lastViewport.safe,v.safe)||!sameFrame(lastViewport.game,v.game);
 if(changedLayout){
  for(int i=0;i<7;i++){
   UIButton *button=buttons[i];Rect r=i==6?layout.more:layout.buttons[i];
   [button setHidden:r.size.w==0];if(!r.size.w)continue;
   [window bringSubviewToFront:button];[button setFrame:r];[button.layer setCornerRadius:22];
   double size=layout.fit==FullMenu?bound(v.game.size.w/75,14,17):bound(r.size.w/5.5,13,15);
   [button.titleLabel setFont:[UIFont systemFontOfSize:size weight:.55]];
  }
  [window bringSubviewToFront:navigation];
  positionTrack(navigation,layout.slider);[navigation setHidden:NO];
  lastViewport=v;
 }
 if(layout.fit!=FullMenu){
  title(moreButton,layout.fit==ShortMenu&&armed?@"Practice ON …":@"More");
  [moreButton setBackgroundColor:layout.fit==ShortMenu&&armed?tint(.03,.44,.39,.96):bar()];
 }
 title(toggle,armed?@"Practice ON":@"Practice OFF");
 [toggle setBackgroundColor:armed?tint(.03,.44,.39,.96):bar()];
 title(sort,ordering>0?@"Level ↑":ordering<0?@"Level ↓":layout.fit==FullMenu?@"Difficulty ↕":@"Level ↕");
}
// Keep the additional actions in the same window as Single Play. Dismiss
// this layer before handing control to Files, an alert, or a game screen.
-(void)openTools:(id)sender {
 if(toolsShade||!wasSelecting||optionsOpen||active||customShade||customRun||browser||installer||scanner||pendingZIP||importShade||[self sheetVisible])return;
 EZViewport v=viewport(window);SongMenu m=songMenu(v);
 if(m.fit==FullMenu)return;
 [self hideSelection];lastViewport=v;
 Rect s=v.safe;BOOL shortRow=m.fit==ShortMenu;
 double w=bound(s.size.w-28,0,422),h=shortRow?220:116;
 toolsShade=strip(window,window.bounds,tint(.01,.02,.04,.63));
 UIView *panel=strip(toolsShade,frame(midX(s)-w/2,midY(s)-h/2,w,h),tint(.045,.07,.11,.99));
 [panel.layer setCornerRadius:20];[panel.layer setBorderWidth:1];
 [panel.layer setBorderColor:[tint(.55,.78,.86,.72)CGColor]];
 UILabel *name=label(panel,@"Single Play",frame(18,8,w-134,44),20);
 [name setTextColor:accent()];
 [self button:@"Close" on:panel rect:frame(w-102,8,88,44) action:@selector(closeTools:)];
 NSString *items[]={ordering>0?@"Level ↑":ordering<0?@"Level ↓":@"Difficulty ↕",armed?@"Practice ON":@"Practice OFF",
                    @"Custom",@"Import ZIP",@"Scan & Fix"};
 for(int i=shortRow?0:3;i<5;i++){
  int n=shortRow?i:i-3;
  double width=(w-36)/2;
  Rect r=frame(14+(n%2)*(width+8),60+(n/2)*52,(shortRow&&i==4)?w-28:width,44);
  UIButton *btn=[self button:items[i] on:panel rect:r action:@selector(toolAction:)];
  [btn setTag:i+1];
  if(i==1&&armed)[btn setBackgroundColor:tint(.03,.44,.39,.96)];
 }
}
-(void)closeTools:(id)sender {
 [toolsShade removeFromSuperview];toolsShade=nil;
 [self showSelection];
}
-(void)toolAction:(UIButton*)button {
 if(!toolsShade)return;
 long item=button.tag;
 [self closeTools:nil];
 switch(item){
  case 1:[self sort:nil];break;
  case 2:[self arm:nil];break;
  case 3:[self openCustom:nil];break;
  case 4:[self importZIP:nil];break;
  case 5:[self scanCharts:nil];break;
 }
}
-(void)remember:(Obj)v {
 selectedTier=nil;selectedDifficulty=number(v,"<DifficultyIndex>k__BackingField");
 Obj item=song(v);if(!item){audioPath=songName=nil;demo=NO;return;}
 int n;Obj *tiers=elements(ref(item,"Difficulty"),&n);
 if(tiers&&selectedDifficulty>=0&&selectedDifficulty<n)selectedTier=[textOf(tiers[selectedDifficulty]) uppercaseString];
 audioPath=textOf(ref(item,"SongPath"));songName=textOf(ref(item,"Name"));
 unsigned char builtin=0;field(item,"isBuiltIn",&builtin);demo=builtin;
}
-(BOOL)positiveStake:(Obj)v {
 Obj pp=ref(ref(v,"Refs"),"PPSlider");
 Obj n=pp?invoke(object_get_class(pp),pp,"get_value",0,0,0,0):0;
 return n&&*(float*)object_unbox(n)>.0001f;
}
-(void)restoreScores {
 singleDeparture=NO;
 if(submitHeld){setStatic(command,"NoSubmit",&oldSubmit);submitHeld=NO;}
 if(practiceFlag)protectAttempt(NO);
}
-(void)arm:(id)b {
 Obj v=findScene(mapClass,NO);if(!v||findScene(settingsClass,NO))return;
 if(!armed&&[self positiveStake:v]){
  [self notice:@"Set PP Cost to zero" message:@"Practice is unscored. Move the PP Cost slider to zero before turning it on."];return;
 }
 if(!protectAttempt(!armed)){
  [self notice:@"Practice unavailable" message:@"This build cannot verify the score guard. Practice was not started."];
  return;
 }
 armed=!armed;blocked=singleDeparture=NO;
 if(!armed)[self restoreScores];
 if(armed){[self remember:v];report(audioPath.length||demo?@"Practice armed":@"Awaiting selection");}
 [self showSelection];
}
-(void)scroll:(id)sender {moveList(findScene(mapClass,NO),navigation.value);}
-(void)sort:(id)sender {
 Obj v=findScene(mapClass,NO);if(!v)return;
 if(!wasSelecting||browser||optionsOpen||active||(practiceFlag&&practiceFlag[1]==3))return;
 Obj refs=ref(v,"Refs"),list=ref(refs,"SongListView");
 int chosen=number(list,"ActiveIndex");
 call0(ref(refs,"SongListScroller"),"StopMovement");
 int next=ordering==0?1:ordering==1?-1:0;
 if(arrange(v,next,ordering)){
  ordering=next;[self showSelection];
  if(chosen>=0&&chosen<number(ref(list,"ItemList"),"_size"))
   [self performSelector:@selector(snapChosen:) withObject:[NSNumber numberWithInt:chosen] afterDelay:.18];
 }
 else report(@"List layout unavailable");
}
#include "import.inc"
#include "browse.inc"
#include "library.inc"
#include "custom.inc"
-(void)leaveSinglePlay {
 if(customRun)[self endCustom];
 armed=priorArmed=demo=NO;blocked=YES;
 audioPath=songName=selectedTier=nil;
 [self restoreScores];
}
-(BOOL)outsideSinglePlay {
 // The three game modes use the same TimeControlSystem. Read the
 // native mode flags even if an entire menu appeared between two polls.
 if(modeFlag(command,"IsTutorial")||
    modeFlag(class_from_name(game,"","MultiplayManager"),"MultiplayMode")||
    modeFlag(class_from_name(game,"","AssessmentPlayManager"),"IsAssessmentPlaying"))return YES;
 const char *screens[]={"HomeController","UI1AssessmentSetView","UI1MPRoomView","UI1TitleScreen"};
 for(int i=0;i<4;i++)if(findScene(class_from_name(game,"",screens[i]),NO))return YES;
 return NO;
}
-(void)poll:(double)now {
 Obj v=findScene(mapClass,NO);
 Obj list=ref(ref(ref(v,"Refs"),"SongListView"),"ItemList");
 // Single Play has a live list before it has a CurrentActive song.
 // The static gameplay flag can still be set after a normal round.
 if(v&&list){
  lastChart=now;blocked=singleDeparture=NO;
  if(customRun&&wasSelecting){
   // A slow load or native prompt is not permission to switch back to
   // ordinary scoring. Only cancel when the player confirms from the list.
   if(now-launchAt>=12&&!waitingHint&&!findScene(timeClass,NO)&&![self sheetVisible]){
    waitingHint=YES;
    UIAlertController *hint=[UIAlertController alertControllerWithTitle:@"Waiting for Custom" message:@"Keep waiting if a chart is loading. If you cancelled the launch, return to song selection." preferredStyle:1];
    [hint addAction:[UIAlertAction actionWithTitle:@"Keep waiting" style:1 handler:^(UIAlertAction *a){self->waitingHint=NO;self->launchAt=self->display.timestamp;}]];
    [hint addAction:[UIAlertAction actionWithTitle:@"Cancel Custom" style:0 handler:^(UIAlertAction *a){
     self->waitingHint=NO;
     if(!self->customRun||self->active||!self->wasSelecting||!findScene(mapClass,NO)||findScene(timeClass,NO))return;
     self->armed=self->priorArmed;[self endCustom];if(!self->armed)[self restoreScores];
    }]];
    [window.rootViewController presentViewController:hint animated:YES completion:0];
   }
   return;
  }
  if(!wasSelecting){
   // Keep records blocked through results, scene teardown and load failures.
   // Only the next Single Play selection or explicit disarm ends protection.
   armed=practiceOnReturn(customRun,priorArmed,armed);
   if(customRun)[self endCustom];
   if(!armed)[self restoreScores];
   report(@"Single Play detected");wasSelecting=YES;
  }
  if(lastList!=list){ordering=0;lastList=list;}
  BOOL visible=findScene(settingsClass,NO)!=0;
  if(optionsOpen!=visible){
   optionsOpen=visible;
   report(visible?@"Options open":@"Single Play restored");
  }
  if(optionsOpen){if(browser)[self closeBrowser:nil];if(customShade)[self closeCustom:nil];[self hideSelection];return;}
  if(browser||customShade)return;
  if(armed){
   [self remember:v];
   if([self positiveStake:v]){
    [self leaveSinglePlay];
    [self notice:@"Practice turned off" message:@"PP Cost is above zero. Play now starts a normal round. Set PP Cost to zero to turn Practice back on."];
    return;
   }
  }
  [self showSelection];
  if(!navigation.isTracking){
   Obj sc=ref(ref(v,"Refs"),"SongListScroller");
   Obj value=sc?invoke(object_get_class(sc),sc,"get_verticalNormalizedPosition",0,0,0,0):0;
   if(value){float val=*(float*)object_unbox(value);if(val>=0&&val<=1)[navigation setValue:1-val];}
  }
 }else{
  if(wasSelecting){
   singleDeparture=armed||customRun;
   wasSelecting=optionsOpen=NO;if(browser)[self closeBrowser:nil];if(customShade)[self closeCustom:nil];[self hideSelection];lastList=0;
  }
  if(customRun)[self updateResult];
  if((singleDeparture||submitHeld||(practiceFlag&&*practiceFlag))&&[self outsideSinglePlay])
   [self leaveSinglePlay];
 }
}
-(void)showPause {
 if(shade)return;
 EZViewport v=viewport(window);lastViewport=v;
 Rect safe=v.safe;
 double w=safe.size.w,h=safe.size.h;
 shade=[[DTPauseShade alloc]initWithFrame:window.bounds];[window addSubview:shade];
 [shade setBackgroundColor:tint(.01,.02,.04,.08)];
 // Reserve the game's center Continue icon even with asymmetric insets.
 // Short windows put the scrubber beside the panel, never below the home edge.
 BOOL compact=h<550||w<910;
 double margin=compact?8:16,edge=compact?8:14;
 double limit=endX(safe)-margin-midX(v.game)-v.game.size.w*.027;
 double width=bound(compact?w*.45:w*.37,0,compact?390:458);
 width=bound(width,0,limit);
 double height=compact?276:286,inner=width-2*edge;
 double cardX=endX(safe)-margin-width,cardY=safe.origin.y+margin;
 card=strip(shade,frame(cardX,cardY,width,height),tint(.035,.052,.08,.88));
 [card.layer setCornerRadius:16];
 double exitWidth=compact?55:76,ruleWidth=compact?92:124;
 double right=width-edge-exitWidth;
 heading=label(card,@"PRACTICE",frame(edge,6,right-ruleWidth-12-edge,44),compact?13:15);[heading setTextColor:accent()];
 practiceJudge=[self button:@"" on:card rect:frame(right-ruleWidth-6,6,ruleWidth,44) action:@selector(switchPracticeJudge:)];
 [self button:@"Exit" on:card rect:frame(right,6,exitWidth,44) action:@selector(exit:)];
 double keyWidth=compact?bound(inner*.32,80,105):114;
 double modeWidth=compact?bound(inner*.34,82,106):116;
 double x=edge+keyWidth+4,track=inner-keyWidth-modeWidth-10;
 right=width-edge-modeWidth;
 double font=compact?13:14;
 rateLabel=label(card,@"",frame(edge,54,keyWidth,44),font);
 speedLabel=label(card,@"",frame(edge,102,keyWidth,44),font);
 windowLabel=label(card,@"",frame(edge,150,keyWidth,44),font);
 rateSlider=[self slider:card rect:frame(x,54,track,44) low:.5 high:2 action:@selector(change:)];
 flowSlider=[self slider:card rect:frame(x,102,track,44) low:.25 high:4 action:@selector(change:)];
 judgeSlider=[self slider:card rect:frame(x,150,track,44) low:.25 high:2 action:@selector(change:)];
 [self button:@"Reset rates" on:card rect:frame(right,54,modeWidth,44) action:@selector(reset:)];
 flowLock=[self button:@"" on:card rect:frame(right,102,modeWidth,44) action:@selector(flowMode:)];
 winLock=[self button:@"" on:card rect:frame(right,150,modeWidth,44) action:@selector(windowMode:)];
 details=label(card,@"",frame(edge,195,inner,height-250),13);[details setTextColor:accent()];
 [self button:@"Restart" on:card rect:frame(edge,height-52,inner*.32,44) action:@selector(restart:)];
 mainAction=[self button:@"Start" on:card rect:frame(edge+inner*.34,height-52,inner*.66,44) action:@selector(resume:)];
 [mainAction setBackgroundColor:tint(.01,.43,.39,1)];

 // The visible scale and the gesture math use the same 3 x 44 pt rows.
 double span=compact?cardX-safe.origin.x-margin*2:w;
 double center=compact?safe.origin.x+margin+span/2:midX(safe);
 double mid=safe.origin.y+(compact?bound(h*.5,114,h-155):bound(h*.52,margin+height+113,h-126));
 trackWidth=compact?span-52:bound(w*.72,360,w-80);
 timeline=[[UIView alloc]initWithFrame:frame(center-trackWidth/2-26,mid-66,trackWidth+52,132)];
 [shade addSubview:timeline];
 strip(timeline,frame(26,48,trackWidth,36),tint(.78,.82,.86,.5));
 selectedSpan=strip(timeline,frame(0,0,0,0),tint(.98,1,1,.88));
 UIColor *blue=tint(.01,.44,1,1),*red=tint(1,.18,.22,1),*green=tint(.02,.91,.25,1);
 aLine=strip(timeline,frame(0,0,0,0),blue);bLine=strip(timeline,frame(0,0,0,0),red);
 cursorLine=strip(timeline,frame(0,0,0,0),green);
 aKnob=knob(timeline,blue,@"A");bKnob=knob(timeline,red,@"B");cursorKnob=knob(timeline,green,nil);
 UILongPressGestureRecognizer *touch=[[UILongPressGestureRecognizer alloc]initWithTarget:self action:@selector(trackTouch:)];
 [touch setMinimumPressDuration:0];[timeline addGestureRecognizer:touch];
 timeLabel=readout(shade,frame(center-95,mid-107,190,36),18,bright());
 double row=compact?span:468,half=(row-8)/2;
 timeActions=[[UIView alloc]initWithFrame:frame(center-row/2,mid+73,row,compact?74:44)];[shade addSubview:timeActions];
 double third=(row-12)/3;
 [self button:@"−5 s" on:timeActions rect:compact?frame(0,30,third,44):frame(0,0,58,44) action:@selector(earlier:)];
 aLabel=readout(timeActions,compact?frame(0,0,half,26):frame(66,0,128,44),14,tint(.40,.75,1,1));
 bLabel=readout(timeActions,compact?frame(half+8,0,half,26):frame(202,0,128,44),14,tint(1,.52,.52,1));
 [self button:@"+5 s" on:timeActions rect:compact?frame(third+6,30,third,44):frame(338,0,58,44) action:@selector(later:)];
 [self button:@"Clear" on:timeActions rect:compact?frame(2*third+12,30,third,44):frame(404,0,64,44) action:@selector(clear:)];
 [self refresh];
}
-(void)updateTime {
 double a=26+trackWidth*range.a/range.duration,b=26+trackWidth*range.b/range.duration;
 double c=26+trackWidth*range.cursor/range.duration;
 [selectedSpan setFrame:frame(a,48,b-a,36)];
 [aLine setFrame:frame(a-2,22,4,64)];[aKnob setCenter:(Point){a,22}];
 [bLine setFrame:frame(b-2,46,4,64)];[bKnob setCenter:(Point){b,110}];
 [cursorLine setFrame:frame(c-2,46,4,40)];[cursorKnob setCenter:(Point){c,66}];
 NSString *t=clockText(markerTime(range,dragging));
 if(dragging==StartMarker)t=[@"A  " stringByAppendingString:t];
 if(dragging==EndMarker)t=[@"B  " stringByAppendingString:t];
 [timeLabel setText:t];
 [aLabel setText:[@"A  " stringByAppendingString:clockText(range.a)]];
 [bLabel setText:[@"B  " stringByAppendingString:clockText(range.b)]];
 title(mainAction,outsideLoop(range)?(firstStart?@"Start at A":@"Resume at A"):(firstStart?@"Start practice":@"Resume"));
}
-(void)refresh {
 BOOL compact=card.bounds.size.w<400;
 [heading setText:compact?@"PRACTICE":[NSString stringWithFormat:@"PRACTICE    /    %@",songName?:@"Single Play"]];
 [self updateTime];
 [rateSlider setValue:settings.rate];[judgeSlider setValue:settings.window];[flowSlider setValue:settings.flow];
 [rateLabel setText:[NSString stringWithFormat:@"Music   %.2f×",settings.rate]];
 [windowLabel setText:[NSString stringWithFormat:compact?@"Window %.0f%%":@"Judgment   %.0f%%",settings.window*100]];
 [speedLabel setText:[NSString stringWithFormat:@"Flow   %.2f×",settings.flow]];
 title(winLock,settings.lockWindow?@"Keep timing  ✓":@"Song timing");
 title(flowLock,settings.lockFlow?@"Keep flow  ✓":@"Follow music");
 [winLock setTitleColor:settings.lockWindow?accent():bright() forState:0];
 [flowLock setTitleColor:settings.lockFlow?accent():bright() forState:0];
 Mapping m=mapping(settings,baseSpeed);
 Cutoffs c=cutoffs(settings.dynamix,chartBPM,chartTier);
 title(practiceJudge,settings.dynamix?@"Dynamix ⇄":@"Dynamite ⇄");
 [practiceJudge setTitleColor:settings.dynamix?accent():bright() forState:0];
 [details setText:[NSString stringWithFormat:compact?@"Perfect ±%.0f ms  ·  Good ±%.0f ms  ·  Flow %.2f×":@"Perfect ±%.0f ms    Good ±%.0f ms    Flow %.2f×    •    Unscored",c.perfect*m.realWindow,c.good*m.realWindow,m.velocity]];
}
-(void)change:(UISlider*)s {
 changed=YES;
 if(s==rateSlider)settings.rate=round(s.value*20)/20;
 if(s==judgeSlider)settings.window=round(s.value*20)/20;
 if(s==flowSlider)settings.flow=round(s.value*20)/20;
 [self refresh];
}
-(void)reset:(id)s {settings=(Settings){1,1,1,1,1,settings.dynamix};changed=YES;[self refresh];}
-(void)switchPracticeJudge:(id)s {settings.dynamix=!settings.dynamix;changed=YES;[self refresh];}
-(void)windowMode:(id)s {settings.lockWindow=!settings.lockWindow;changed=YES;[self refresh];}
-(void)flowMode:(id)s {settings.lockFlow=!settings.lockFlow;changed=YES;[self refresh];}
-(void)stepBy:(double)seconds {
 if(!active||!editing||scrubbing)return;
 moveMarker(&range,Playhead,range.cursor+seconds);
 changed=YES;pastBoundary=-1;
 enabled(unwrap(hJudge),NO);
 [self positionChart:range.cursor preview:YES];[self updateTime];
}
-(void)earlier:(id)b {[self stepBy:-5];}
-(void)later:(id)b {[self stepBy:5];}
-(void)clear:(id)b {range.a=0;range.b=range.duration;[self updateTime];}
-(void)restart:(id)b {
 if(!active||!editing||scrubbing)return;
 range.cursor=range.a;changed=YES;[self resume:b];
}

-(void)setClock:(double)t {
 float current=gameClock(map,t*1000,offset,delay,localOffset);
 field_static_set_value(timeField,&current);
}
-(void)drawNotes:(int)now seeking:(BOOL)seeking preview:(BOOL)preview {
 int n;Obj *notes=elements(unwrap(hNotes),&n);
 if(!notes||n!=count)return;
 int span=travelTime(0,map.commandSpeed)+4;
 int left=sortedTimes?lowerNote(times,n,(now-span)/map.scale):0;
 int right=sortedTimes?lowerNote(times,n,(now+span)/map.scale):n;
 // Diff the previous and new intervals. Even a jump across the whole
 // song only visits the two short stretches around the playhead.
 BOOL ribbons=!viewsReady;
 BOOL resetHolds=seeking&&(!preview||pastBoundary<0);
 int start=viewsReady&&!resetHolds?viewStart:0,end=viewsReady&&!resetHolds?viewEnd:n;
 for(int i=start;i<end;i++){
  NoteView *v=views+i;
  if(v->head||v->tail){
   if(!v->head)continue;
   if(!viewsReady||resetHolds||(seeking&&(v->time<now||v->time>now+v->travel))){
    if(!viewsReady||isLive(notes[i])){
     setVisible(componentObject(notes[i]),NO);
     setVisible(componentObject(ref(notes[i],"Sub")),NO);
     ribbons=YES;
    }
   }
   continue;
  }
  if(!viewsReady||(v->shown&&(i<left||i>=right))){
   setVisible(componentObject(notes[i]),NO);v->shown=0;
  }
 }
 if(ribbons)clearDetachedRibbons();
 for(int i=left;i<right;i++){
  NoteView *v=views+i;
  if(v->head||v->tail)continue;
  int judged=0;field_get_value(notes[i],judgeField,&judged);
  BOOL show=shouldShow(*v,now,judged,preview);
  if(v->shown!=show||(seeking&&show)){
   setVisible(componentObject(notes[i]),show);v->shown=show;
  }
 }
 viewsReady=YES;viewStart=left;viewEnd=right;
}
// Drive the original playfield during a drag. Only change notes crossed by
// the thumb after the initial seek. No audio seek or queue rebuild here.
-(BOOL)positionChart:(double)seconds preview:(BOOL)preview {
 Obj list=getRef(notesClass,"Instances");int n;Obj *notes=elements(list,&n);
 if(!notes||list!=unwrap(hNotes)||n!=count)return NO;
 double priorScale=map.scale,priorSpeed=map.commandSpeed;
 // Both modes scale the Single Play speed captured before the first reset.
 map=mapping(settings,baseSpeed);
 float speed=map.commandSpeed;
 field_static_set_value(flowField,&speed);
 [self setClock:seconds];
 int now=noteClock(map,seconds*1000,offset,delay,localOffset);
 int boundary=lowerNote(times,n,(now-.5)/map.scale);
 BOOL partial=preview&&sortedTimes&&pastBoundary>=0&&priorScale==map.scale&&priorSpeed==map.commandSpeed;
 int first=partial?(pastBoundary<boundary?pastBoundary:boundary):0;
 int end=partial?(pastBoundary>boundary?pastBoundary:boundary):n;
 float none=0;
 for(int i=first;i<end;i++){
  int t=(int)round(times[i]*map.scale);
  int state=t<now?3:0;
  views[i].time=t;views[i].travel=travelTime(views[i].side,speed);
  if(priorScale!=map.scale)field_set_value(notes[i],noteField,&t);
  field_set_value(notes[i],judgeField,&state);
  field_set_value(notes[i],trashField,&none);
 }
 [self drawNotes:now seeking:YES preview:preview];
 pastBoundary=boundary;
 Obj playback=getRef(controller,"placeHolder");
 int zero=0;
 assign(playback,"oldTime",&now);assign(playback,"maxDelta",&zero);
 songProgress(seconds/audio.duration);
 return YES;
}
-(void)startDrag:(Marker)marker {
 if(!marker||!active||!editing||scrubbing||!flag(pauseField))return;
 if(!enabled(unwrap(hJudge),NO))return;
 rangeAtTouch=range;dragging=marker;
 [shade setTag:1];
 [card setHidden:YES];[timeActions setHidden:YES];[shade setBackgroundColor:tint(0,0,0,0)];
 pastBoundary=-1;scrubbing=previewDirty=changed=YES;
 [self updateTime];
}
-(void)dragTo:(double)seconds {
 if(!scrubbing)return;
 moveMarker(&range,dragging,seconds);previewDirty=YES;[self updateTime];
}
-(void)endDrag:(BOOL)cancelled {
 if(!scrubbing)return;
 if(cancelled)range=rangeAtTouch;
 // Preview the boundary while dragging, then return to green on release.
 if(cancelled||dragging!=Playhead||previewDirty)[self positionChart:range.cursor preview:YES];
 dragging=NoMarker;scrubbing=previewDirty=NO;
 [shade setTag:0];
 [shade setBackgroundColor:tint(.01,.02,.04,.08)];[card setHidden:NO];[timeActions setHidden:NO];[self refresh];
}
-(void)trackTouch:(UILongPressGestureRecognizer*)gesture {
 [self trackAt:[gesture locationInView:timeline] state:gesture.state];
}
-(void)trackAt:(Point)p state:(long)state {
 if(!editing||!active)return;
 if(state==1){
  Marker m=pickMarker(range,trackWidth,p.x-26,p.y-66,&grabOffset);
  [self startDrag:m];
 }
 if(!scrubbing)return;
 if(state==4||state==5){[self endDrag:YES];return;}
 [self dragTo:dragTime(p.x-26,grabOffset,trackWidth,range.duration)];
 if(state==3)[self endDrag:NO];
}
-(void)audioPlayerDidFinishPlaying:(AVAudioPlayer*)player successfully:(BOOL)ok {
 if(player==audio&&ok&&!editing)audioEnded=YES;
}
-(BOOL)resetAt:(double)seconds {
 audioEnded=NO;audioStoppedAt=primingSince=0;
 if(![self positionChart:seconds preview:NO])return NO;
 int now=noteClock(map,seconds*1000,offset,delay,localOffset);
 int zero=0;float full=100;
 // Re-create the same judgment queues used at scene start. Start from
 // the first note inside the engine's look-ahead interval after a seek.
 Obj judge=unwrap(hJudge);
 Cutoffs c=cutoffs(settings.dynamix,chartBPM,chartTier);
 if(!setCutoffs(c,settings.dynamix))return NO;
 if(!call0(judge,"Start"))return NO;
 Obj algo=ref(judge,"Algo");if(!algo)return NO;
 int queueRange[2]={sortedTimes?lowerNote(times,count,(now-c.miss+.5)/map.scale):0,0};
 assign(algo,"PossibleNoteIndexRange",queueRange);
 if(!enabled(judge,YES))return NO;
 for(const char **name=(const char*[]){"mP","mG","mM","Combo","MaxCombo",0};*name;name++)setStatic(controller,*name,&zero);
 setStatic(controller,"HP",&full);
 BOOL no=NO,yes=YES;
 setStatic(controller,"refreshMaxCombo",&yes);setStatic(controller,"refreshPerfect",&yes);setStatic(controller,"refreshGood",&yes);
 setStatic(timeClass,"isAtFinalNote",&no);setStatic(timeClass,"isAnimEnd",customRun?&yes:&no);
 [audio setRate:settings.rate];[audio setCurrentTime:seconds];
 resumeAt=audioStart=seconds;waitingForAudio=YES;playClock=(PlayClock){0};lastSync=lastProgress=0;
 return YES;
}
-(void)finish {
 if(practiceFlag)practiceFlag[2]=0;
 setCutoffs((Cutoffs){0},NO);
 if(customRun&&active)settings=practiceSettings;
 customEnding=customPaused=NO;checkSceneAt=0;
 [audio setDelegate:nil];[audio stop];audio=nil;audioEnded=NO;audioStoppedAt=0;
 [shade removeFromSuperview];shade=nil;card=nil;timeline=nil;
 if(editing)setStatic(command,"Auto",&oldAuto);
 dragging=NoMarker;scrubbing=previewDirty=NO;
 if(previousFPS>0&&targetFPS()!=previousFPS)setTargetFPS(previousFPS);
 [display setPreferredFramesPerSecond:0];
 if(hAudio)volume(unwrap(hAudio),1);
 if(active){
  field_static_set_value(flowField,&baseSpeed);
  setStatic(command,"Bleed",&oldBleed);
  // The result scene's asynchronous callbacks and retries still belong
  // to this attempt. Restore NoSubmit only when back in selection.
 }
 drop(&hClock);drop(&hPause);drop(&hJudge);drop(&hAudio);drop(&hNotes);
 if(times)free(times);times=0;count=0;
 if(views)free(views);views=0;viewsReady=NO;
 map=(Mapping){0};active=editing=armed=wasSelecting=optionsOpen=NO;lastList=0;blocked=YES;
}
-(void)exit:(id)sender {
 if(!active)return;
 Obj actions=findScene(class_from_name(game,"","PlayingActions"),YES);
 Obj failure=findScene(class_from_name(game,"","FailureCanvas"),YES);
 BOOL ok=actions&&call0(actions,"Return");
 if(!ok)ok=failure&&call0(failure,"Back");
 if(ok){
  BOOL off=NO;field_static_set_value(playingField,&off);field_static_set_value(pauseField,&off);
  [self finish];report(@"Exited native practice");
 }else{
  [details setText:@"Use the game's Back button to leave."];
  setVisible(pauseCanvas(),YES);
  [shade removeFromSuperview];shade=nil;card=nil;
 }
}
-(void)pauseAt:(double)t first:(BOOL)initial {
 [audio pause];
 audioEnded=NO;audioStoppedAt=primingSince=0;
 if(!flag(pauseField))call0(unwrap(hPause),"_trigger");
 if(!flag(pauseField)){report(@"Could not pause the game");return;}
 if(!editing)readStatic(command,"Auto",&oldAuto);
 BOOL off=NO;setStatic(command,"Auto",&off);
 setVisible(pauseCanvas(),NO);
 editing=YES;firstStart=changed=initial;
 moveMarker(&range,Playhead,t);
 [self showPause];
 [self refresh];
}
-(void)resume:(id)sender {
 if(!active||!editing||scrubbing)return;
 double t=resumePosition(range);
 if(t!=range.cursor)changed=YES;
 if(changed&&![self resetAt:t]){[details setText:@"Chart changed. Exit practice and try again."];return;}
 if(!changed){
  // Reconcile the decoder only. Rebuilding the chart would erase judgments.
  [audio setCurrentTime:t];resumeAt=audioStart=t;waitingForAudio=YES;
  audioStoppedAt=primingSince=0;audioEnded=NO;
 }
 if(![audio play]){[details setText:@"Audio could not start."];return;}
 if(flag(pauseField))call0(unwrap(hPause),"_trigger");
 if(flag(pauseField)){[audio pause];[details setText:@"Still paused. Tap Resume again."];return;}
 setStatic(command,"Auto",&oldAuto);
 // Unity resumes its muted source as part of _trigger. Avoid a second
 // decoder and repeated seeks. Its progress bar follows the practice clock.
 call0(unwrap(hAudio),"Pause");
 playClock=(PlayClock){0};lastSync=lastProgress=0;
 [shade removeFromSuperview];shade=nil;card=nil;timeline=nil;editing=NO;
 report([NSString stringWithFormat:@"Native practice playing, %d notes, rate %.2f, flow %.2f, window %.2f",count,settings.rate,map.velocity,map.realWindow]);
}
-(void)practiceFailed:(NSString*)reason {
 BOOL custom=customRun;
 if(active)[self finish];
 if(custom)[self endCustom];
 [audio setDelegate:nil];[audio stop];audio=nil;audioEnded=NO;audioStoppedAt=0;
 if(times)free(times);times=0;
 if(views)free(views);views=0;count=0;
 blocked=YES;armed=NO;
 Obj actions=findScene(class_from_name(game,"","PlayingActions"),YES);
 if(call0(actions,"Return")){
  BOOL no=NO;field_static_set_value(playingField,&no);field_static_set_value(pauseField,&no);
 }else{
  setVisible(pauseCanvas(),YES);
 }
 report(reason);[self notice:custom?@"Custom unavailable":@"Practice unavailable" message:reason];
}
-(void)begin {
 if(!practiceFlag||!*practiceFlag){[self practiceFailed:@"Score protection is unavailable. Return to Single Play."];return;}
 Obj clock=findScene(timeClass,NO),pause=findScene(pauseClass,NO),judge=findScene(judgeClass,NO);
 Obj list=getRef(notesClass,"Instances"),src=getRef(controller,"audioSource");
 int n;Obj *notes=elements(list,&n);
 if(!clock||!pause||!judge||!notes||!src||!ref(judge,"Algo")){
  report([NSString stringWithFormat:@"Waiting for scene: clock %d pause %d judge %d notes %d audio %d",!!clock,!!pause,!!judge,n,!!src]);
  return;
 }
 for(int i=0;i<n;i++)if(!notes[i]||object_get_class(notes[i])!=notesClass){[self practiceFailed:@"This note layout is unsupported."];return;}
 if(!flag(pauseField))call0(pause,"_trigger");
 if(!flag(pauseField)){report(@"Pause unavailable");return;}
 NSData *bytes=media(demo?@"Data/Raw/BuiltInSets/001/music.mp3":audioPath,demo);
 if(bytes.length)audio=[[AVAudioPlayer alloc]initWithData:bytes error:0];
 [audio setDelegate:self];[audio setEnableRate:YES];
 if(![audio prepareToPlay]||audio.duration<=0){[self practiceFailed:@"The song audio could not be loaded. Check the imported MP3."];return;}
 times=calloc(n,sizeof(int));views=calloc(n,sizeof(NoteView));
 if(!times||!views){[self practiceFailed:@"Not enough memory to load this chart."];return;}
 count=n;
 sortedTimes=YES;
 for(int i=0;i<n;i++){
  field_get_value(notes[i],noteField,&times[i]);
  if(i&&times[i]<times[i-1])sortedTimes=NO;
  views[i].side=number(notes[i],"Direction")!=0;
  field(notes[i],"isHold",&views[i].head);field(notes[i],"isHoldSub",&views[i].tail);
  if(ref(notes[i],"Sub"))views[i].head=1;
  if(!views[i].head&&!views[i].tail)views[i].tail=[textOf(ref(notes[i],"NoteType")) isEqualToString:@"SUB"];
 }
 if(!enabled(clock,NO)){[self practiceFailed:@"The chart clock is unavailable."];return;}
 hAudio=keep(src);hClock=keep(clock);hPause=keep(pause);hJudge=keep(judge);hNotes=keep(list);
 volume(src,0);
 field_static_get_value(flowField,&baseSpeed);
 if(!(baseSpeed>0&&baseSpeed<100))baseSpeed=1;
 readStatic(command,"Bleed",&oldBleed);
 if(!submitHeld){readStatic(command,"NoSubmit",&oldSubmit);submitHeld=YES;}
 BOOL no=NO,yes=YES;
 if(!customRun)setStatic(command,"Bleed",&no);
 setStatic(command,"NoSubmit",&yes);
 chartBPM=0;readStatic(chartClass,"BPM",&chartBPM);
 chartTier=tierFor(selectedTier);
 if([selectedTier isEqualToString:@"BASIC"]||[selectedTier isEqualToString:@"B"])chartTier=1;
 if([selectedTier isEqualToString:@"N"])chartTier=2;
 if(!selectedTier.length)chartTier=getInt(chartClass,"Difficulty")+1;
 offset=getInt(chartClass,"Offset");localOffset=getInt(chartClass,"DynamiteExtraOffset");
 delay=getInt(command,"ExtraOffset")+200+localOffset;
 active=YES;armed=singleDeparture=NO;range=wholeSong(audio.duration);
 practiceFlag[2]=!customRun;
 previousFPS=targetFPS();
 int fps=(int)[UIScreen mainScreen].maximumFramesPerSecond;
 if(fps>120)fps=120;
 if(fps>=60){
  [display setPreferredFramesPerSecond:fps];
  if(previousFPS>0&&previousFPS<fps)setTargetFPS(fps);
 }
 [self hideSelection];
 if(customRun){
  practiceSettings=settings;settings=customSettings;
  customEnding=customPaused=NO;
  if(![self resetAt:0]||![audio play]){
   [self practiceFailed:@"The song could not be prepared for Custom mode."];return;
  }
  if(flag(pauseField))call0(pause,"_trigger");
  if(flag(pauseField)){[self practiceFailed:@"Could not start the chart."];return;}
  call0(src,"Pause");
  resultText=[NSString stringWithFormat:@"CUSTOM    ·    Song %.2f×    ·    Scroll %.2f× → %.2f    ·    %@    ·    Window %.0f%%",
    settings.rate,settings.flow,baseSpeed*map.velocity,settings.dynamix?@"Dynamix":@"Dynamite",100*settings.window];
  customLoaded=YES;
  report([NSString stringWithFormat:@"%@    BPM %.2f    tier %d",resultText,chartBPM,chartTier]);
  return;
 }
 [self pauseAt:0 first:YES];
 report([NSString stringWithFormat:@"Native practice ready: %d notes, %.1f seconds",n,audio.duration]);
}
// The window may get its final insets after the first view is attached.
// Only relayout an open overlay when its geometry changes. Single Play
// and results already reconcile their positions during scene polling.
-(void)resizeOverlays {
 EZViewport v=viewport(window);
 if(v.safe.size.w<500||v.safe.size.h<284||v.safe.size.w<v.safe.size.h)return;
 if(browser&&!importShade&&(!sameFrame(gridViewport.safe,v.safe)||!sameFrame(gridViewport.game,v.game))){
  double length=tiles.contentSize.h-tiles.bounds.size.h;
  double fraction=length>0?bound(tiles.contentOffset.y/length,0,1):0;
  [self layoutGrid];[tiles reloadData];[tiles layoutIfNeeded];
  length=tiles.contentSize.h-tiles.bounds.size.h;
  [tiles setContentOffset:(Point){0,length>0?fraction*length:0}];
  [self scrollViewDidScroll:tiles];coversPending=YES;
 }
 if(sameFrame(lastViewport.safe,v.safe)&&sameFrame(lastViewport.game,v.game))return;
 if(importShade)[self layoutTransfer];
 else if(toolsShade){
  [self hideSelection];
  if(songMenu(v).fit==FullMenu)[self showSelection];else [self openTools:nil];
 }
 else if(customShade){
  BOOL canStart=[customStart isUserInteractionEnabled];
  [customShade removeFromSuperview];[self presentCustom:canStart];
 }else if(shade&&editing&&!scrubbing){
  [shade removeFromSuperview];shade=nil;[self showPause];
 }
}
-(void)tick:(CADisplayLink*)link {
 double now=link.timestamp;
 if((browser||shade||customShade||toolsShade||importShade)&&now>=layoutCheckAt){
  layoutCheckAt=now+.12;[self resizeOverlays];
 }
 if(!active&&wasSelecting&&!practiceFlag)protectAttempt(NO);
 if(practiceFlag){
  if(!wasSelecting||active){practiceFlag[1]=0;nextOrderAt=0;}
  else if(practiceFlag[1]==3){
   if(!nextOrderAt){ordering=0;nextOrderAt=now+.65;settlingFrames=0;}
   if(++settlingFrames>=6&&now>=nextOrderAt){practiceFlag[1]=1;nextOrderAt=0;}
  }else practiceFlag[1]=1;
 }
 if(!active){
  // Unity presents Files inside its controller, below our window-level
  // views. Never let a polling refresh lift Lab over a system sheet.
  if(wasSelecting&&[self sheetVisible]){
   [self hideSelection];[browser setHidden:YES];return;
  }
  // A provider can keep copying after the sheet disappears. Only its
  // callbacks authorize immediate cleanup. A lost callback must neither
  // lock Browse nor remove the files the provider might still be reading.
  if(outgoing&&exportingZIP&&(!picker||!window.rootViewController.presentedViewController)){
   outgoing->scratch=nil;outgoing=nil;picker=nil;exportingZIP=NO;lastMenu=0;
  }
  if(scanner){[self scanStep];return;}
  if(installer||importShade)return;
  if(pendingResults){
   NSDictionary *paths=pendingResults;pendingResults=nil;
   if(wasSelecting&&!optionsOpen)[self showImportedSongs:paths];
   return;
  }
  if(pendingZIP){
   if([[UIApplication sharedApplication] applicationState]!=0)return;
   DTArchive *pack=pendingZIP;pendingZIP=nil;
   BOOL confirmed=importConfirmed;importConfirmed=NO;
   if(wasSelecting&&!optionsOpen&&findScene(mapClass,NO)&&!findScene(settingsClass,NO)){
    if(confirmed)[self startImport:pack];else [self checkFile:pack];
   }
   return;
  }
  if(now-lastMenu>(wasSelecting?.08:.2)){lastMenu=now;[self poll:now];}
  if(browser.isHidden)[browser setHidden:NO];
  if(browser){[self loadVisibleCover:now];return;}
  if((armed||customRun)&&!wasSelecting&&now-lastSample>.08){
   lastSample=now;
   BOOL playing=flag(playingField);
   BOOL clock=findScene(timeClass,NO)!=0;
   BOOL loading=!clock&&now-lastChart>=35&&findScene(class_from_name(game,"","LoadingAnim"),NO);
   LaunchDecision action=decideLaunch(singleDeparture,customLoaded,playing&&clock&&[self outsideSinglePlay],
        resultStrip!=nil,loading,clock,playing,getInt(command,"PP"),now-lastChart);
   if(action==ReleaseAttempt)[self leaveSinglePlay];
   else if(action==RejectStake)[self practiceFailed:@"This chart has a PP cost. Return to Single Play and set PP Cost to zero."];
   else if(action==AttachToPlay&&(!blocked||customRun)&&(demo||audioPath.length))[self begin];
  }
  return;
 }
 Obj source=0;field_static_get_value(sourceField,&source);
 if(!flag(playingField)||source!=unwrap(hAudio)){
  [self finish];return;
 }
 if(customRun){
  if(now-checkSceneAt>.25){
   checkSceneAt=now;
   if(findScene(timeClass,NO)!=unwrap(hClock)){[self finish];return;}
  }
  if(customEnding){
   double tail=now-endAt;
   double t=range.duration+settings.rate*tail;
   [self setClock:t];songProgress(1);
   [self drawNotes:noteClock(map,t*1000,offset,delay,localOffset) seeking:NO preview:NO];
   BOOL animated=NO;readStatic(timeClass,"isAnimEnd",&animated);
   int total=getInt(controller,"currentChartTotalNoteCount");
   int judged=getInt(controller,"mP")+getInt(controller,"mG")+getInt(controller,"mM");
   if((animated&&judged>=total&&tail>.25)||tail>5)[self openCustomResults];
   return;
  }
  if(flag(pauseField)||[[UIApplication sharedApplication] applicationState]!=0){
   if(!customPaused){
    [audio pause];customPaused=YES;
    resumeAt=resumeSample(playClock,audioStart,audio.currentTime,range.duration,settings.rate);
    audioStoppedAt=primingSince=0;audioEnded=NO;
    if(!flag(pauseField))call0(unwrap(hPause),"_trigger");
   }
   return;
  }
  if(customPaused){
   call0(source,"Pause");
   audioStart=resumeAt;[audio setCurrentTime:resumeAt];
   audioStoppedAt=primingSince=0;audioEnded=NO;
   if(![audio play]){call0(unwrap(hPause),"_trigger");return;}
   waitingForAudio=YES;playClock=(PlayClock){0};lastSync=0;customPaused=NO;
  }
 }
 if(editing){
  if(scrubbing){
   if([[UIApplication sharedApplication] applicationState]!=0){[self endDrag:YES];return;}
   if(previewDirty){previewDirty=NO;[self positionChart:markerTime(range,dragging) preview:YES];}
   return;
  }
  if(!flag(pauseField)&&[[UIApplication sharedApplication] applicationState]==0){
   [self resume:nil];
   // A failed audio restart should leave the game genuinely paused.
   if(editing&&!flag(pauseField)){call0(unwrap(hPause),"_trigger");setVisible(pauseCanvas(),NO);}
  }
  return;
 }
 if(flag(pauseField)||[[UIApplication sharedApplication] applicationState]!=0){
  [self pauseAt:resumeSample(playClock,audioStart,audio.currentTime,range.duration,settings.rate) first:NO];report(@"Native pause detected");return;
 }
 BOOL sample=audioEnded||audioStoppedAt||now-lastSync>=.04||!playClock.stamp||now-playClock.stamp>.2;
 double position=sample?audio.currentTime:-1;
 if(sample)lastSync=now;
 BOOL stopped=audioEnded||(sample&&!audio.isPlaying);
 // The player can reset currentTime to zero a few frames before its
 // completion callback. Do not misclassify that interval as a pause.
 if(stopped&&!audioEnded){
  if(!audioStoppedAt)audioStoppedAt=now;
  if(now-audioStoppedAt<.18)return;
 }else audioStoppedAt=0;
 // Audio output can spend several frames priming on the first play.
 // Do not advance notes during that silent interval.
 if(waitingForAudio&&!stopped&&position<=audioStart+.0001){
  if(!primingSince)primingSince=now;
  if(now-primingSince<1.5)return;
  [audio pause];stopped=YES;position=audioStart;
 }
 primingSince=0;
 waitingForAudio=NO;
 // AVAudioPlayer can report zero instead of duration at natural EOF.
 BOOL eof=audioEnded||(stopped&&playClock.stamp&&playClock.position>=range.duration-.5*settings.rate);
 double t=eof?range.duration:stopped?resumeSample(playClock,audioStart,position,range.duration,settings.rate):advance(&playClock,now,position,settings.rate);
 if(stopped){audioStoppedAt=0;audioEnded=NO;}
 if(stopped&&playClock.position<range.b-.1&&audioStart<range.b-.1&&t<range.b-.1){
  if(customRun){resumeAt=t;call0(unwrap(hPause),"_trigger");customPaused=YES;return;}
  [self pauseAt:t first:NO];[details setText:@"Audio interrupted. Tap Resume to retry."];return;
 }
 if(repeating(range)&&(t>=range.b||stopped||t>=range.duration-.025)){
  if(![self resetAt:range.a]||![audio play]){
   [self pauseAt:range.a first:NO];changed=YES;
   [details setText:@"Loop paused. Tap Resume to retry."];
  }
  return;
 }
 if(stopped||t>=audio.duration-.025){
  if(customRun){
   [audio stop];[self setClock:range.duration];songProgress(1);
   customEnding=YES;endAt=now;
   call0(source,"Pause");
   report(@"Custom song finished");return;
  }
  [self pauseAt:0 first:YES];return;
 }
 [self setClock:t];
 [self drawNotes:noteClock(map,t*1000,offset,delay,localOffset) seeking:NO preview:NO];
 if(now-lastProgress>.05){lastProgress=now;songProgress(t/audio.duration);}
}
@end
__attribute__((constructor)) static void setup(void){
 @autoreleasepool{lab=[DTLab new];[lab performSelector:@selector(boot:) withObject:nil afterDelay:6];}
}

