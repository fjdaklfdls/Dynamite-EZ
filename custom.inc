// Custom mode starts from the selected native list row. Its settings live
// separately from Practice, even when a user opens the panel with Practice on.
-(void)updateCustom {
 [customRate setValue:customSettings.rate];
 [customFlow setValue:customSettings.flow];
 [customWindow setValue:customSettings.window];
 [customRateText setText:[NSString stringWithFormat:@"%.2f×",customSettings.rate]];
 [customFlowText setText:[NSString stringWithFormat:@"%.2f×",customSettings.flow]];
 [customWindowText setText:[NSString stringWithFormat:@"%.0f%%",customSettings.window*100]];
 title(customJudge,customSettings.dynamix?@"Dynamix  ·  BPM & difficulty  ⇄":@"Dynamite  ·  Fixed timing  ⇄");
 [customJudge setTitleColor:customSettings.dynamix?accent():bright() forState:0];
}
-(void)customValue:(UISlider*)slider {
 double value=round(slider.value*20)/20;
 if(slider==customRate)customSettings.rate=value;
 if(slider==customFlow)customSettings.flow=value;
 if(slider==customWindow)customSettings.window=value;
 [self updateCustom];
}
-(void)customNudge:(UIButton*)b {
 long code=b.tag;
 UISlider *s=code<2?customRate:code<4?customFlow:customWindow;
 [s setValue:s.value+(code%2?.05:-.05)];[self customValue:s];
}
-(void)customReset:(id)sender {customSettings=(Settings){1,1,1,1,1,0};[self updateCustom];}
-(void)customRule:(id)sender {customSettings.dynamix=!customSettings.dynamix;[self updateCustom];}
-(void)openCustom:(id)sender {
 if(!wasSelecting||browser||active||optionsOpen||installer||scanner||pendingZIP||customRun||customShade||[self sheetVisible])return;
 Obj view=findScene(mapClass,NO);if(!view||findScene(settingsClass,NO))return;
 [self remember:view];
 customSongPath=audioPath;
 [self hideSelection];[window endEditing:YES];
 [self presentCustom:song(view)!=0];
}
-(void)presentCustom:(BOOL)canStart {
 EZViewport v=viewport(window);lastViewport=v;
 Rect safe=v.safe;
 double height=bound(safe.size.h-16,0,414),width=bound(safe.size.w-24,0,614);
 BOOL compact=height<390;
 double pad=compact?14:24,inside=width-2*pad;
 customShade=strip(window,window.bounds,tint(.01,.02,.04,.62));
 UIView *panel=strip(customShade,frame(midX(safe)-width/2,midY(safe)-height/2,width,height),tint(.045,.07,.11,.985));
 [panel.layer setCornerRadius:22];[panel.layer setBorderWidth:1.5];[panel.layer setBorderColor:[tint(.63,.83,.91,.65) CGColor]];
 label(panel,@"Custom mode",frame(pad,compact?3:14,inside-108,compact?25:34),compact?20:25);
 [self button:@"Exit" on:panel rect:frame(width-pad-88,compact?6:17,88,44) action:@selector(closeCustom:)];
 NSString *name=songName.length?[NSString stringWithFormat:@"%@    %@",songName,selectedTier?:@""]:@"Select a song in Single Play before starting.";
 UILabel *sub=label(panel,name,frame(pad,compact?28:49,inside-96,compact?21:26),compact?14:15);[sub setTextColor:accent()];
 double first=compact?54:94,footer=height-(compact?52:65),step=bound((footer-first-18)/4,44,54);
 strip(panel,frame(pad,first-(compact?3:10),inside,1),tint(.6,.8,.9,.38));
 NSString *names[]={@"Song speed",@"Scroll factor",@"Window"};
 for(int i=0;i<3;i++){
  double y=first+i*step;
  label(panel,names[i],frame(pad,y,115,44),16);
  UILabel *value=readout(panel,frame(pad+120,y+4,74,36),16,accent());
  UISlider *s=[self slider:panel rect:frame(pad+207,y,inside-310,44) low:i?.25:.5 high:i==1?4:2 action:@selector(customValue:)];
  [s setMaximumTrackTintColor:tint(.37,.49,.59,1)];
  for(int j=0;j<2;j++){
   UIButton *b=[self button:j?@"+":@"−" on:panel rect:frame(width-pad-92+j*48,y,44,44) action:@selector(customNudge:)];
   [b setTag:i*2+j];
  }
  if(i==0){customRate=s;customRateText=value;}
  else if(i==1){customFlow=s;customFlowText=value;}
  else{customWindow=s;customWindowText=value;}
 }
 double ruleY=first+3*step;
 label(panel,@"Judgment",frame(pad,ruleY,115,44),16);
 customJudge=[self button:@"" on:panel rect:frame(pad+120,ruleY,inside-120,44) action:@selector(customRule:)];
 UILabel *hint=label(panel,@"Results are not saved.",frame(pad,ruleY+44,inside,footer-ruleY-44),compact?13:15);
 [hint setTextColor:tint(.77,.86,.91,1)];
 [self button:@"Reset" on:panel rect:frame(pad,footer,130,44) action:@selector(customReset:)];
 customStart=[self button:@"Start" on:panel rect:frame(pad+144,footer,inside-144,44) action:@selector(startCustom:)];
 [customStart setBackgroundColor:tint(.015,.43,.38,1)];
 if(!canStart){[customStart setUserInteractionEnabled:NO];[customStart setAlpha:.4];}
 [self updateCustom];
}
-(void)closeCustom:(id)sender {
 [customShade removeFromSuperview];customShade=nil;customSongPath=nil;
 customJudge=customStart=nil;customRate=customWindow=customFlow=nil;
 customRateText=customWindowText=customFlowText=nil;
 [self showSelection];
}
-(void)releaseCustomArt {
 if(!resultSprite&&!resultTexture)return;
 Obj scene=class_from_name(game,"","MarkScene");
 Obj sprite=unwrap(resultSprite);
 if(sprite&&getRef(scene,"songCover")==sprite)setStatic(scene,"songCover",0);
 Obj cls=class_from_name(core,"UnityEngine","Object");
 Obj objects[]={sprite,unwrap(resultTexture)};
 for(int i=0;i<2;i++)if(objects[i]){void *args[]={objects[i]};invoke(cls,0,"Destroy",1,0,args,0);}
 drop(&resultSprite);drop(&resultTexture);
}
-(BOOL)prepareCustomArt {
 // The selector may already have discarded its cover sprite. Give the
 // blur coroutine a bounded, readable texture until it finishes.
 [self releaseCustomArt];
 Obj item=getRef(class_from_name(game,"","UI0MarkView"),"ThisItem");
 DTCover *entry=[DTCover new];entry->builtIn=demo;
 entry->path=demo?@"Data/Raw/BuiltInSets/001/cover.png":textOf(ref(item,"CoverPath"));
 UIImage *image=coverThumbnail(entry);
 NSData *png=image?UIImagePNGRepresentation(image):blackCover();
 Obj ar=domain_assembly_open(domain_get(),"UnityEngine.ImageConversionModule");
 Obj conversion=ar?class_from_name(assembly_get_image(ar),"UnityEngine","ImageConversion"):0;
 Obj textureClass=class_from_name(core,"UnityEngine","Texture2D");
 if(!conversion||!textureClass||!png.length)return NO;
 Obj bytes=array_new(byteClass,png.length);if(!bytes)return NO;
 memcpy((char*)bytes+32,png.bytes,png.length);
 Obj texture=object_new(textureClass);if(!texture)return NO;
 int size=2;BOOL ok=NO;
 void *dims[]={&size,&size};
 invoke(textureClass,texture,".ctor",2,8,dims,&ok);
 if(!ok)return NO;
 resultTexture=keep(texture);
 void *args[]={texture,bytes};
 Obj loaded=invoke(conversion,0,"LoadImage",2,0,args,0);
 if(!loaded||!*(BOOL*)object_unbox(loaded))return NO;
 void *input[]={texture};
 Obj sprite=invoke(class_from_name(game,"","UI0Helper"),0,"ToStandardSprite",1,0,input,0);
 if(!sprite)return NO;
 resultSprite=keep(sprite);
 Obj scene=class_from_name(game,"","MarkScene");
 setStatic(scene,"songCover",sprite);
 return getRef(scene,"songCover")==sprite;
}
-(void)endCustom {
 [self releaseCustomArt];
 [resultStrip removeFromSuperview];resultStrip=nil;resultText=nil;
 customRun=customLoaded=customEnding=customPaused=waitingHint=NO;
 launchAt=endAt=checkSceneAt=0;
}
-(void)startCustom:(id)sender {
 if(!customShade||customRun||!wasSelecting||active)return;
 Obj v=findScene(mapClass,NO),list=ref(ref(v,"Refs"),"SongListView"),item=song(v);
 int index=number(v,"<CurrentActive>k__BackingField");
 if(!item||!list||index!=number(list,"ActiveIndex")||findScene(settingsClass,NO)||
    number(v,"<DifficultyIndex>k__BackingField")!=selectedDifficulty||
    ![(textOf(ref(item,"SongPath"))?:@"") isEqualToString:customSongPath?:@""]){
  [self closeCustom:nil];[self notice:@"Select a song" message:@"Choose a song and difficulty in Single Play, then open Custom again."];return;
 }
 if([self positiveStake:v]){
  [self closeCustom:nil];[self notice:@"Set PP Cost to zero" message:@"Custom is unscored. Move the PP Cost slider to zero first."];return;
 }
 if(!protectAttempt(YES)){
  [self closeCustom:nil];[self notice:@"Custom unavailable" message:@"Could not verify score protection. The chart was not started."];return;
 }
 priorArmed=armed;waitingHint=NO;
 [self remember:v];armed=NO;blocked=NO;customRun=YES;customLoaded=NO;
 launchAt=display.timestamp;
 [self closeCustom:nil];
 if(!call0(list,"ActiveConfirm")){
  [self endCustom];armed=priorArmed;if(!armed)[self restoreScores];
  [self notice:@"Custom unavailable" message:@"The selected chart could not be opened."];return;
 }
 report(@"Custom mode requested");
}
-(void)updateResult {
 Obj mark=findScene(class_from_name(game,"","UI1MarkView"),NO);
 if(!mark){
  if(resultStrip){[resultStrip removeFromSuperview];resultStrip=nil;}
  return;
 }
 if(!customLoaded)return;
 EZViewport v=viewport(window);
 if(resultStrip&&sameFrame(lastViewport.safe,v.safe)&&sameFrame(lastViewport.game,v.game))return;
 [resultStrip removeFromSuperview];lastViewport=v;
 // Letterboxed tablets have room for two lines above the game. Else use
 // the open band below the profile and counters, above the song title.
 double space=v.game.origin.y-v.safe.origin.y;
 BOOL compact=space<64;
 double width=bound(v.safe.size.w-20,0,compact?790:694);
 double height=compact?bound(.023*v.game.size.w,0,24):54;
 double y=compact?v.game.origin.y+.082*v.game.size.w-height/2:v.safe.origin.y+(space-height)/2;
 resultStrip=strip(window,frame(midX(v.safe)-width/2,y,width,height),tint(.015,.033,.061,.94));
 [resultStrip setUserInteractionEnabled:NO];[resultStrip.layer setCornerRadius:compact?height*.4:12];
 [resultStrip.layer setBorderColor:[tint(.46,.94,.84,.8) CGColor]];[resultStrip.layer setBorderWidth:1];
 NSString *text=compact?[[resultText stringByReplacingOccurrencesOfString:@"    ·    " withString:@" · "]stringByAppendingString:@"   |   Results are not saved."]:resultText;
 UILabel *line=label(resultStrip,text,frame(8,compact?0:3,width-16,compact?height:25),compact?bound(height*.77,0,15):16);
 [line setTextColor:accent()];[line setTextAlignment:1];
 if(!compact){
  UILabel *reminder=label(resultStrip,@"Results are not saved.",frame(12,28,width-24,23),14);
  [reminder setTextAlignment:1];
 }
 report(@"Custom results scene loaded · score protected");
}
-(void)openCustomResults {
 // Keep PlayView alive as the native end coroutine does. Unloading it
 // disposes the note list used for scoring and the sprite used for the
 // background blur before the result coroutine can fade in.
 if(!practiceFlag||!*practiceFlag){[self practiceFailed:@"Score protection is unavailable."];return;}
 Obj textures=getRef(class_from_name(game,"","RuntimeTextureManager"),"Instance");
 if(textures)enabled(textures,YES);
 if(![self prepareCustomArt])[self releaseCustomArt];
 Obj scene=class_from_name(core,"UnityEngine.SceneManagement","SceneManager");
 BOOL no=NO,yes=YES,ok=NO;
 field_static_set_value(playingField,&no);field_static_set_value(pauseField,&yes);
 setCutoffs((Cutoffs){0},NO);
 int additive[2]={1,0};
 void *args[]={string_new("NUI1Mark"),additive};
 invoke(scene,0,"LoadScene",2,14,args,&ok);
 if(!ok){[self practiceFailed:@"The native results screen could not open."];return;}
 [self finish];lastMenu=0;report(@"Opening native Custom results");
}
