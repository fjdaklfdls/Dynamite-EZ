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
 double w=window.bounds.size.w,h=window.bounds.size.h;
 double width=bound(w-36,0,614),height=414,pad=24,inside=width-2*pad;
 customShade=strip(window,window.bounds,tint(.01,.02,.04,.62));
 UIView *panel=strip(customShade,frame((w-width)/2,(h-height)/2,width,height),tint(.045,.07,.11,.985));
 if(h<height+20){double m=(h-20)/height;[panel setTransform:(Affine){m,0,0,m,0,0}];}
 [panel.layer setCornerRadius:22];[panel.layer setBorderWidth:1.5];[panel.layer setBorderColor:[tint(.63,.83,.91,.65) CGColor]];
 label(panel,@"Custom mode",frame(pad,14,inside-108,36),25);
 [self button:@"Exit" on:panel rect:frame(width-pad-88,17,88,40) action:@selector(closeCustom:)];
 NSString *name=songName.length?[NSString stringWithFormat:@"%@    %@",songName,selectedTier?:@""]:@"Select a song in Single Play before starting.";
 UILabel *sub=label(panel,name,frame(pad,49,inside-96,26),15);[sub setTextColor:accent()];
 strip(panel,frame(pad,84,inside,1),tint(.6,.8,.9,.38));
 NSString *names[]={@"Song speed",@"Scroll factor",@"Window"};
 for(int i=0;i<3;i++){
  double y=94+i*54;
  label(panel,names[i],frame(pad,y,115,42),16);
  UILabel *v=readout(panel,frame(pad+120,y+3,74,36),16,accent());
  UISlider *s=[self slider:panel rect:frame(pad+207,y,inside-310,42) low:i?.25:.5 high:i==1?4:2 action:@selector(customValue:)];
  [s setMaximumTrackTintColor:tint(.37,.49,.59,1)];
  for(int j=0;j<2;j++){
   UIButton *b=[self button:j?@"+":@"−" on:panel rect:frame(width-pad-90+j*48,y,42,42) action:@selector(customNudge:)];
   [b setTag:i*2+j];
  }
  if(i==0){customRate=s;customRateText=v;}
  else if(i==1){customFlow=s;customFlowText=v;}
  else{customWindow=s;customWindowText=v;}
 }
 label(panel,@"Judgment",frame(pad,256,115,42),16);
 customJudge=[self button:@"" on:panel rect:frame(pad+120,256,inside-120,42) action:@selector(customRule:)];
 UILabel *hint=label(panel,@"Results are not saved.",frame(pad,305,inside,35),15);
 [hint setTextColor:tint(.77,.86,.91,1)];
 [self button:@"Reset" on:panel rect:frame(pad,349,130,46) action:@selector(customReset:)];
 customStart=[self button:@"Start" on:panel rect:frame(pad+144,349,inside-144,46) action:@selector(startCustom:)];
 [customStart setBackgroundColor:tint(.015,.43,.38,1)];
 if(!song(view)){[customStart setUserInteractionEnabled:NO];[customStart setAlpha:.4];}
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
 if(resultStrip||!customLoaded)return;
 // Single Play renders its result in a centered 16:9 frame. Use the top
 // margin on iPad, and never take touches away from the original controls.
 double w=window.bounds.size.w,h=window.bounds.size.h,width=bound(w-24,0,694);
 double y=bound(((h-w*9/16)*.5-54)/2,5,32);
 resultStrip=strip(window,frame((w-width)*.5,y,width,54),tint(.015,.033,.061,.94));
 [resultStrip setUserInteractionEnabled:NO];[resultStrip.layer setCornerRadius:12];
 [resultStrip.layer setBorderColor:[tint(.46,.94,.84,.8) CGColor]];[resultStrip.layer setBorderWidth:1];
 UILabel *line=label(resultStrip,resultText,frame(12,3,width-24,25),16);
 [line setTextColor:accent()];[line setTextAlignment:1];
 UILabel *reminder=label(resultStrip,@"Results are not saved.",frame(12,27,width-24,23),14);
 [reminder setTextAlignment:1];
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
