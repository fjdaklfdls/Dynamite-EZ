// Native grid for Single Play. UIKit recycles cells, and only the visible
// covers are requested from the game. Keep the entire catalog lightweight.
-(BOOL)readCatalog:(Obj)view {
 int n;Obj *songs=elements(ref(view,"songs"),&n);
 Obj list=ref(ref(view,"Refs"),"SongListView");
 if(!list||!ref(view,"songs")||n>10000||number(ref(list,"ItemList"),"_size")!=n)return NO;
 NSMutableArray *entries=[NSMutableArray new];
 NSDictionary *orderMap=defaultPositions(view);
 for(int i=0;i<n;i++){
  if(!songs[i])return NO;
  [entries addObject:coverEntry(songs[i],i,orderMap)];
 }
 catalog=entries;selectedIndex=number(list,"ActiveIndex");
 return YES;
}
-(void)openBrowser:(id)sender {
 if(browser||!wasSelecting||active||optionsOpen||installer||scanner||pendingZIP||[self sheetVisible])return;
 Obj view=findScene(mapClass,NO);
 if(!view||findScene(settingsClass,NO)||![self readCatalog:view])return;
 [self hideSelection];
 browser=strip(window,window.bounds,tint(.044,.069,.107,1));
 Rect button=frame(0,0,96,44);
 gridHeader=strip(browser,window.bounds,tint(.072,.104,.152,1));
 gridBack=[self button:@"‹  Back" on:gridHeader rect:button action:@selector(libraryBack:)];
 gridTitle=label(gridHeader,@"Browse",button,21);
 storeSource=label(gridHeader,@"GitHub · EDTA-gif/dynamite-charts-repository",button,14);
 [storeSource setTextColor:accent()];[storeSource setHidden:YES];
 songCount=label(gridHeader,@"",button,15);[songCount setTextColor:accent()];
 search=[[UISearchBar alloc]initWithFrame:frame(0,0,240,52)];
 [search setOverrideUserInterfaceStyle:2];[search setSearchBarStyle:2];
 [search setAutocorrectionType:1];[search setAutocapitalizationType:0];
 [search setPlaceholder:@"Search by song name"];[search setText:searchText?:@""];[search setDelegate:self];
 [gridHeader addSubview:search];
 category=[self button:@"All songs" on:gridHeader rect:button action:@selector(filterCategory:)];
 gridImport=[self button:@"Import ZIP" on:gridHeader rect:button action:@selector(importZIP:)];
 gridScan=[self button:@"Scan & Fix" on:gridHeader rect:button action:@selector(scanCharts:)];
 coverButton=[self button:@"Covers ON" on:gridHeader rect:button action:@selector(toggleCovers:)];
 storeButton=[self button:@"Chart Store" on:gridHeader rect:button action:@selector(openStore:)];
 exportButton=[self button:@"Export" on:gridHeader rect:button action:@selector(exportCharts:)];
 defaultOrder=[self button:@"Default" on:gridHeader rect:button action:@selector(orderGrid:)];
 titleOrder=[self button:@"Title" on:gridHeader rect:button action:@selector(orderGrid:)];
 levelOrder=[self button:@"Difficulty" on:gridHeader rect:button action:@selector(orderGrid:)];
 gridSort=[self button:@"Sort & filter" on:gridHeader rect:button action:@selector(openGridMenu:)];
 gridFiles=[self button:@"Files" on:gridHeader rect:button action:@selector(openGridMenu:)];
 clearFilter=[self button:@"" on:gridHeader rect:button action:@selector(clearGridFilter:)];
 [clearFilter setAccessibilityLabel:@"Clear filter"];
 UICollectionViewFlowLayout *layout=[UICollectionViewFlowLayout new];
 [layout setMinimumInteritemSpacing:10];[layout setMinimumLineSpacing:10];
 [layout setSectionInset:(Insets){14,16,32,16}];
 tiles=[[UICollectionView alloc]initWithFrame:window.bounds collectionViewLayout:layout];
 gridNavigation=[self listSlider:browser length:140 action:@selector(scrollGrid:)];
 [tiles setBackgroundColor:tint(.044,.069,.107,1)];[tiles setContentInsetAdjustmentBehavior:2];
 [tiles setKeyboardDismissMode:1];[tiles setIndicatorStyle:2];
 [tiles registerClass:[UICollectionViewCell class] forCellWithReuseIdentifier:@"cover"];
 [browser addSubview:tiles];
 emptyGrid=label(browser,@"No matching songs",button,19);
 [emptyGrid setTextAlignment:1];
 [self libraryControls];
 [tiles setDataSource:self];[tiles setDelegate:self];
 if(!coverCache){coverCache=[NSCache new];[coverCache setCountLimit:90];}
 [self rebuildGrid:YES];
}
// A single row on landscape phones. Keep the library and the store in
// the same grid so opening an action menu never moves the user's place.
static BOOL phoneGrid(Rect safe){return safe.size.h<500||safe.size.w<900;}
static void gridStyle(UIButton *b,BOOL small){
 [b.layer setCornerRadius:small?12:21.12];
 [b.layer setBorderWidth:small?.75:1.5];
 [b.layer setBorderColor:[(small?tint(.54,.74,.84,.44):tint(.87,.96,1,.82)) CGColor]];
 [b.titleLabel setFont:[UIFont systemFontOfSize:small?15:16 weight:.55]];
}
-(void)closeGridMenu:(id)sender {
 [gridMenu removeFromSuperview];gridMenu=nil;
}
-(void)clearGridFilter:(id)sender {
 if(!browser||!browseCategory)return;
 browseCategory=0;if(!inStore)shownImports=nil;[self rebuildGrid:NO];
}
-(void)gridMenuAction:(UIButton*)b {
 if(!gridMenu||!browser)return;
 long tag=b.tag;[self closeGridMenu:nil];
 if(tag>=4&&tag<=6){
  if(browseCategory==tag-4)return;
  browseCategory=(int)tag-4;
  if(!inStore)shownImports=nil;
  [self rebuildGrid:NO];return;
 }
 if(tag==1||tag==2||tag==3){
  [self orderGrid:tag==1?defaultOrder:tag==2?titleOrder:levelOrder];return;
 }
 if(inStore||selections)return;
 // Files and confirmation sheets open only after the menu has gone.
 if(tag==7)[self importZIP:nil];
 else if(tag==8)[self scanCharts:nil];
 else if(tag==9)[self exportCharts:nil];
}
-(void)openGridMenu:(UIButton*)button {
 if(!browser||gridMenu||browser.isHidden||importShade||[self sheetVisible])return;
 BOOL files=button==gridFiles;
 if((files&&(inStore||selections))||button.isHidden)return;
 [browser endEditing:YES];
 Rect s=gridViewport.safe;
 gridMenu=strip(browser,browser.bounds,tint(.005,.014,.032,.5));
 [gridMenu setAccessibilityViewIsModal:YES];
 // The backdrop closes the panel without also picking a song underneath.
 UIButton *dismiss=[self button:@"" on:gridMenu rect:gridMenu.bounds action:@selector(closeGridMenu:)];
 [dismiss.layer setBorderWidth:0];[dismiss setBackgroundColor:tint(0,0,0,0)];
 [dismiss setAccessibilityLabel:@"Dismiss menu"];
 double w=files?212:368,h=204;
 double x=files?endX(s)-w-12:bound(midX(s)-w*.5+55,s.origin.x+10,endX(s)-w-10);
 double y=bound(s.origin.y+58,s.origin.y+4,endY(s)-h-6);
 UIView *panel=strip(gridMenu,frame(x,y,w,h),tint(.078,.12,.176,1));
 [panel.layer setCornerRadius:17];[panel.layer setBorderWidth:1];
 [panel.layer setBorderColor:[tint(.45,.67,.78,.55)CGColor]];
 double col=files?w-24:(w-36)/2;
 NSString *items[]={@"Default",browseOrder==1?@"Title ↑":browseOrder==-1?@"Title ↓":@"Title ↕",
    browseOrder==2?@"Difficulty ↑":browseOrder==-2?@"Difficulty ↓":@"Difficulty ↕",
    @"All songs",inStore?@"Available":@"Ranked",inStore?@"Installed":@"Unranked",
    @"Import ZIP",@"Scan & Fix",@"Export"};
 for(int k=files?6:0;k<(files?9:6);k++){
  double left=12+(!files&&k>=3?col+12:0);
  if(k%3==0)[label(panel,files?@"Files":k==0?@"Sort by":@"Show",frame(left+5,6,col-10,30),15) setTextColor:accent()];
  UIButton *action=[self button:items[k] on:panel rect:frame(left,40+(k%3)*52,col,44) action:@selector(gridMenuAction:)];
  [action setTag:k+1];gridStyle(action,YES);
  BOOL selected=k<3?(browseOrder==k||browseOrder==-k):k<6&&browseCategory==k-3;
  if(selected)[action setBackgroundColor:tint(.018,.37,.33,1)];
 }
}
-(void)layoutGrid {
 [self closeGridMenu:nil];
 EZViewport v=viewport(window);gridViewport=v;
 Rect s=v.safe;
 double w=s.size.w,h=s.size.h;
 BOOL small=phoneGrid(s),local=!inStore&&!selections;
 BOOL filtering=small&&browseCategory;
 [browser setFrame:window.bounds];
 [gridSort setHidden:!small];[gridFiles setHidden:!small||!local];
 [clearFilter setHidden:!filtering];
 [gridTitle setText:inStore?@"Chart Store":selections?@"Export":@"Browse"];
 [gridTitle setTextAlignment:filtering?1:0];[songCount setTextAlignment:filtering?1:0];
 [category setHidden:small];[defaultOrder setHidden:small];[titleOrder setHidden:small];[levelOrder setHidden:small];
 [gridImport setHidden:small||!local];[gridScan setHidden:small||!local];
 [storeButton setHidden:selections!=nil||(small&&inStore)];[exportButton setHidden:inStore||(small&&!selections)];
 [coverButton setHidden:!inStore];[storeSource setHidden:!inStore];
 gridStyle(gridBack,small);gridStyle(storeButton,small);gridStyle(coverButton,small);gridStyle(exportButton,small);
 [gridBack setTitleColor:small?accent():bright() forState:0];
 [gridBack setBackgroundColor:small?tint(0,0,0,0):bar()];
 title(gridBack,!small?@"‹  Back":selections?@"Cancel":inStore?@"‹ Library":@"‹ Back");
 double top;
 if(small){
  BOOL tight=w<690;
  double gap=tight?5:10,pad=tight?7:12;
  double back=selections||inStore?76:tight?54:66;
  double textW=tight?bound(w-450,76,100):110;
  double sortW=tight?90:116,actionW=selections?128:tight?98:114;
  double filesW=tight?60:80,x=w-pad;
  top=inStore?80:60;
  [gridBack.layer setBorderWidth:0];
  [gridBack setFrame:frame(pad,8,back,44)];
  double tx=pad+back+gap;
  [gridTitle setFrame:frame(tx,8,textW,23)];
  [gridTitle setFont:[UIFont systemFontOfSize:filtering?15:tight?16:18 weight:.55]];
  [songCount setFrame:frame(tx,31,textW,20)];
  if(filtering){
   // Keep the count visible inside a single 44-point clear-filter target.
   [gridTitle setText:browseCategory==3?@"This ZIP ×":browseCategory==1?(inStore?@"Available ×":@"Ranked ×"):(inStore?@"Installed ×":@"Unranked ×")];
   gridStyle(clearFilter,YES);[clearFilter setFrame:frame(tx,8,textW,44)];
   [clearFilter setBackgroundColor:tint(.06,.7,.61,.09)];
  }
  if(local){
   x-=filesW;gridStyle(gridFiles,YES);[gridFiles setFrame:frame(x,8,filesW,44)];x-=gap;
  }
  x-=actionW;
  UIButton *action=inStore?coverButton:selections?exportButton:storeButton;
  [action setFrame:frame(x,8,actionW,44)];
  if(local)[storeButton setBackgroundColor:tint(.018,.32,.31,1)];
  x-=sortW+gap;
  gridStyle(gridSort,YES);[gridSort setFrame:frame(x,8,sortW,44)];
  title(gridSort,!browseOrder?@"Sort & filter":browseOrder==1?@"Title ↑  ▾":browseOrder==-1?@"Title ↓  ▾":browseOrder==2?@"Level ↑  ▾":@"Level ↓  ▾");
  [gridSort setAccessibilityLabel:@"Sort and filter"];
  [gridSort setBackgroundColor:browseOrder?tint(.075,.224,.25,1):bar()];
  double searchX=tx+textW;
  [search setFrame:frame(searchX,4,x-searchX,52)];
  [search setPlaceholder:x-searchX<190?@"Search":inStore?@"Song or artist":@"Search songs"];
  [storeSource setFrame:frame(tx,56,w-pad-tx,21)];
 }else{
  double pad=14,gap=8,back=92,tx=pad+back+10;
  double tw=126,info=tx+tw+6,searchX=bound(w*.51,info+116,w-180);
  [storeButton setBackgroundColor:inStore?tint(.02,.40,.36,1):bar()];
  [search setPlaceholder:inStore?@"Song, artist or charter":@"Search by song name"];
  [gridBack setFrame:frame(pad,6,back,44)];
  [gridTitle setFrame:frame(tx,inStore?3:6,tw,inStore?28:44)];
  [gridTitle setFont:[UIFont systemFontOfSize:21 weight:.5]];
  [songCount setFrame:frame(info,inStore?3:6,searchX-info-4,inStore?28:44)];
  [storeSource setFrame:frame(tx,31,searchX-tx-4,21)];
  [search setFrame:frame(searchX,2,w-searchX-pad+4,52)];
  UIButton *buttons[]={category,defaultOrder,titleOrder,levelOrder,gridImport,gridScan,coverButton,storeButton,exportButton};
  int n=0;
  for(int i=0;i<9;i++)if(!buttons[i].isHidden)buttons[n++]=buttons[i];
  double step=(w-2*pad+gap)/n;
  for(int i=0;i<n;i++){
   [buttons[i]setFrame:frame(pad+i*step,56,step-gap,44)];
   [buttons[i].titleLabel setFont:[UIFont systemFontOfSize:step<112?14:16 weight:.55]];
  }
  top=108;
 }
 [gridHeader setFrame:frame(s.origin.x,s.origin.y,w,top)];
 double gridWidth=w-56,available=h-top;
 int columns=small?(w<630?3:4):(int)bound((gridWidth-16)/157,4,9);
 double side=(int)((gridWidth-32-(columns-1)*10)/columns);
 // Preserve generous card widths, with room for two rows in landscape.
 double height=small?bound((int)((available-38)/2),110,side):side;
 if(tileSize!=side||tileHeight!=height){
  tileSize=side;tileHeight=height;
  [tiles.collectionViewLayout setSectionInset:(Insets){14,16,small?14:32,16}];
  [tiles.collectionViewLayout setItemSize:(Size){side,height}];
 }
 [tiles setFrame:frame(s.origin.x,s.origin.y+top,gridWidth,available)];
 positionTrack(gridNavigation,frame(endX(s)-50,s.origin.y+top+10,44,available-20));
 [emptyGrid setFrame:frame(s.origin.x+16,s.origin.y+top+14,gridWidth-32,40)];
}
-(void)scrollGrid:(id)sender {
 if(!browser||browser.isHidden||!tiles)return;
 double max=tiles.contentSize.h-tiles.bounds.size.h;
 if(max>0)[tiles setContentOffset:(Point){0,max*gridNavigation.value}];
}
-(void)scrollViewDidScroll:(UICollectionView*)view {
 if(view!=tiles||!gridNavigation)return;
 if(inStore)artAfter=display.timestamp+.16;
 double max=tiles.contentSize.h-tiles.bounds.size.h;
 [gridNavigation setHidden:max<=0];
 if(!gridNavigation.isTracking)[gridNavigation setValue:max>0?bound(tiles.contentOffset.y/max,0,1):0];
}
-(void)closeBrowser:(id)sender {
 if(!browser)return;
 if(installer||scanner||importShade)[self cancelImport:nil];
 savedScroll=inStore?localScroll:tiles.contentOffset.y;
 if(inStore){[self restoreLibraryState];inStore=NO;}
 selections=nil;exportRows=nil;
 [browser endEditing:YES];[search setDelegate:nil];
 [tiles setDelegate:nil];[tiles setDataSource:nil];
 [browser removeFromSuperview];browser=nil;gridNavigation=nil;tiles=nil;search=nil;catalog=results=nil;
 [self closeGridMenu:nil];
 gridHeader=nil;gridBack=nil;gridSort=nil;gridFiles=nil;clearFilter=nil;tileSize=tileHeight=0;
 coversPending=NO;[self showSelection];
}
-(void)rebuildGrid:(BOOL)restore {
 if(!browser)return;
 results=[NSMutableArray new];
 for(U i=0;i<catalog.count;i++){
  DTCover *e=catalog[i];
  if(inStore){
   if((browseCategory==1&&e->installed)||(browseCategory==2&&!e->installed))continue;
  }else if(browseCategory==3){
   if(!shownImports[e->songPath])continue;
  }else if(browseCategory&&(browseCategory==1)!=e->ranked)continue;
  if(searchText.length&&![e->name localizedCaseInsensitiveContainsString:searchText]&&
     !(inStore&&([e->storeRow[@"W"] localizedCaseInsensitiveContainsString:searchText]||[e->storeRow[@"U"] localizedCaseInsensitiveContainsString:searchText])))continue;
  [results addObject:e];
 }
 [results sortUsingFunction:compareCover context:&browseOrder];
 [songCount setText:results.count==1?@"1 song":[NSString stringWithFormat:@"%lu songs",results.count]];
 [emptyGrid setHidden:results.count!=0];
 title(category,browseCategory==3?@"This ZIP  ×":browseCategory==1?@"Ranked  ▸":browseCategory==2?@"Unranked  ▸":@"All songs  ▸");
 if(inStore)title(category,browseCategory==1?@"Available  ▸":browseCategory==2?@"Installed  ▸":@"All songs  ▸");
 [self libraryControls];
 title(titleOrder,browseOrder==1?@"Title ↑":browseOrder==-1?@"Title ↓":@"Title ↕");
 title(levelOrder,browseOrder==2?@"Difficulty ↑":browseOrder==-2?@"Difficulty ↓":@"Difficulty ↕");
 UIColor *on=tint(.02,.40,.36,1);
 [defaultOrder setBackgroundColor:!browseOrder?on:bar()];
 [titleOrder setBackgroundColor:browseOrder==1||browseOrder==-1?on:bar()];
 [levelOrder setBackgroundColor:browseOrder==2||browseOrder==-2?on:bar()];
 [tiles reloadData];[tiles layoutIfNeeded];
 double max=tiles.contentSize.h-tiles.bounds.size.h;
 [tiles setContentOffset:(Point){0,restore&&max>0?bound(savedScroll,0,max):0}];
 [tiles layoutIfNeeded];[self scrollViewDidScroll:tiles];coversPending=YES;
}
-(void)filterCategory:(id)b {
 if(browseCategory==3){browseCategory=0;shownImports=nil;}
 else browseCategory=(browseCategory+1)%3;
 [self rebuildGrid:NO];
}
-(void)showImportedSongs:(NSDictionary*)paths {
 if(!browser)[self openBrowser:nil];
 if(!browser){[self notice:@"Songs saved" message:@"Reopen Single Play to refresh your library."];return;}
 BOOL found=NO;
 for(U i=0;i<catalog.count;i++){
  DTCover *e=catalog[i];
  if(paths[e->songPath]){found=YES;break;}
 }
 if(!found){[self notice:@"Songs saved" message:@"Reopen Single Play to refresh your library."];return;}
 shownImports=paths;browseCategory=3;
 searchText=@"";[search setText:@""];[self rebuildGrid:NO];
 [browser setHidden:NO];
}
-(void)orderGrid:(id)b {
 if(b==defaultOrder)browseOrder=0;
 if(b==titleOrder)browseOrder=browseOrder==1?-1:1;
 if(b==levelOrder)browseOrder=browseOrder==2?-2:2;
 [self rebuildGrid:NO];
}
-(void)searchBar:(UISearchBar*)barView textDidChange:(NSString*)text {
 if(barView!=search)return;
 searchText=text;[self rebuildGrid:NO];
}
-(void)searchBarSearchButtonClicked:(UISearchBar*)barView {[barView resignFirstResponder];}
-(long)collectionView:(UICollectionView*)grid numberOfItemsInSection:(long)section {
 return grid==tiles?(long)results.count:0;
}
-(UICollectionViewCell*)collectionView:(UICollectionView*)grid cellForItemAtIndexPath:(NSIndexPath*)p {
 UICollectionViewCell *cell=[grid dequeueReusableCellWithReuseIdentifier:@"cover" forIndexPath:p];
 UIView *root=cell.contentView;
 UIImageView *image=(UIImageView*)[root viewWithTag:101];
 UILabel *name=(UILabel*)[root viewWithTag:102],*badge=(UILabel*)[root viewWithTag:103];
 if(!image){
  [root setClipsToBounds:YES];[root.layer setCornerRadius:9];[root setBackgroundColor:tint(.11,.18,.26,1)];
  UILabel *fallback=label(root,@"♫",frame(6,0,tileSize-12,tileSize),36);[fallback setTag:105];
  [fallback setTextAlignment:1];[fallback setTextColor:tint(.47,.68,.79,.7)];
  image=[[UIImageView alloc]initWithFrame:frame(0,0,tileSize,tileSize)];
  [image setContentMode:2];[image setClipsToBounds:YES];[image setTag:101];[root addSubview:image];
  [strip(root,frame(0,tileSize-35,tileSize,35),tint(.035,.063,.108,.9)) setTag:106];
  name=label(root,@"",frame(9,tileSize-35,tileSize-18,35),15);
  [name setAdjustsFontSizeToFitWidth:NO];[name setLineBreakMode:4];[name setTag:102];
  badge=readout(root,frame(7,7,96,25),13,bright());[badge setTag:103];
  UILabel *state=readout(root,frame(7,tileSize-65,tileSize-14,24),13,bright());[state setTag:104];
  [badge.layer setCornerRadius:12.5];[badge.layer setBorderColor:[bright() CGColor]];
 }
 // Cells can be recycled across a resize with the old tile dimensions.
 BOOL compact=phoneGrid(gridViewport.safe);
 double footer=compact?30:35,stateH=compact?22:24;
 double stateY=tileHeight-footer-6-stateH;
 [image setFrame:frame(0,0,tileSize,tileHeight)];
 [[root viewWithTag:106]setFrame:frame(0,tileHeight-footer,tileSize,footer)];
 [name setFrame:frame(9,tileHeight-footer,tileSize-18,footer)];
 [[root viewWithTag:104]setFrame:frame(7,stateY,tileSize-14,stateH)];
 DTCover *e=results[p.item];[cell setTag:p.item];
 BOOL selected=inStore?e->installed:selections?(!e->builtIn&&selections[e->songID]!=nil):e->index==selectedIndex;
 UILabel *state=(UILabel*)[root viewWithTag:104],*fallback=(UILabel*)[root viewWithTag:105];
 [state setHidden:!selections&&!inStore];
 [state setText:inStore?(selected?@"✓ Installed":@"↓ Download"):(selected?@"✓ Selected":!e->builtIn&&exportRows[e->songID]?@"＋ Select":@"Unavailable")];
 [state setBackgroundColor:selected?tint(.015,.35,.31,.96):bar()];
 [fallback setText:inStore?[NSString stringWithFormat:@"%@  ·  %@",e->storeRow[@"W"],e->storeRow[@"U"]]:@"♫"];
 [fallback setFont:[UIFont systemFontOfSize:inStore?15:36 weight:.4]];
 [fallback setFrame:frame(6,inStore?32:0,tileSize-12,inStore?stateY-32:tileHeight)];
 [root.layer setBorderWidth:selected?2.5:1];
 [root.layer setBorderColor:[(selected?accent():tint(.84,.94,1,.24)) CGColor]];
 [name setText:e->name];[badge setText:e->badge];[badge setBackgroundColor:difficultyColor(e->tier)];
 [badge setTextColor:e->tier==5?tint(.05,.06,.09,1):bright()];
 [badge.layer setBorderWidth:e->tier==0||e->tier==6?1.5:.6];
 NSString *key=artKey(e);
 UIImage *thumb=key&&!(inStore&&coversOff)?[coverCache objectForKey:key]:nil;
 [image setImage:thumb];
 if(!thumb&&key.length)coversPending=YES;
 return cell;
}
-(void)stopArt {
 ++artGeneration;[artTask cancel];artTask=nil;
}
-(void)toggleCovers:(id)sender {
 if(!inStore)return;
 coversOff=!coversOff;[self stopArt];
 if(!coversOff)for(U i=0;i<catalog.count;i++)((DTCover*)catalog[i])->artFailed=NO;
 [self libraryControls];[tiles reloadData];coversPending=YES;
}
// Never retain a cell in a network completion. Cells are recycled while
// scrolling or searching. Re-resolve visible rows when the cache changes.
-(void)fetchArt:(DTCover*)entry {
 NSString *name=entry->storeRow[@"C"],*key=artKey(entry);
 NSURL *url=archiveURL(name);U size=[archiveCatalog()[@"files"][name][0] unsignedLongValue];
 if(!url||!size||size>2000000){entry->artFailed=YES;return;}
 unsigned token=++artGeneration;
 artTask=[[NSURLSession sharedSession]downloadTaskWithURL:url completionHandler:^(NSURL *location,NSHTTPURLResponse *response,id err){
  NSData *data=nil;
  if(!err&&location&&response.statusCode==200&&[response.URL.host isEqualToString:@"raw.githubusercontent.com"]){
   NSDictionary *attrs=[[NSFileManager defaultManager]attributesOfItemAtPath:location.path error:0];
   if([attrs[@"NSFileSize"]unsignedLongValue]==size){
    NSData *raw=[NSData dataWithContentsOfFile:location.path];
    if(validDownload(raw,name))data=raw;
   }
  }
  [[NSOperationQueue mainQueue]addOperationWithBlock:^{
   if(token!=self->artGeneration)return;
   self->artTask=nil;
   if(!self->inStore||self->coversOff)return;
   UIImage *thumb=data?coverFromBytes([[name lowercaseString]hasSuffix:@".rnx"]?chartBytes(data,NO):data):nil;
   if(thumb)[self->coverCache setObject:thumb forKey:key];else entry->artFailed=YES;
   self->coversPending=YES;
  }];
 }];
 [artTask resume];
}
-(void)loadVisibleCover:(double)now {
 if(installer||scanner||pendingZIP||browser.isHidden)return;
 if(inStore&&(coversOff||now<artAfter||transfer))return;
 if(!coversPending||now-lastCoverTick<.012)return;
 lastCoverTick=now;
 NSArray *visible=tiles.visibleCells;
 for(U i=0;i<visible.count;i++){
  UICollectionViewCell *cell=visible[i];long row=cell.tag;
  if(row<0||(U)row>=results.count)continue;
  UIImageView *image=(UIImageView*)[cell.contentView viewWithTag:101];
  if(!image||image.image)continue;
  DTCover *e=results[row];NSString *key=artKey(e);if(!key.length)continue;
  @autoreleasepool{
   UIImage *thumb=[coverCache objectForKey:key]?:coverThumbnail(e);
   if(thumb){[coverCache setObject:thumb forKey:key];[image setImage:thumb];}
   else{
    e->path=nil;
    if(!inStore||e->artFailed||artTask)continue;
    [self fetchArt:e];
   }
  }
  return;
 }
 if(visible.count||!results.count)coversPending=NO;
}
-(void)collectionView:(UICollectionView*)grid willDisplayCell:(UICollectionViewCell*)cell forItemAtIndexPath:(NSIndexPath*)p {
 if(grid==tiles)coversPending=YES;
}
-(void)snapChosen:(NSNumber*)target {
 if(!wasSelecting||browser||optionsOpen||active||navigation.isTracking||(practiceFlag&&practiceFlag[1]==3))return;
 Obj v=findScene(mapClass,NO),list=ref(ref(v,"Refs"),"SongListView");
 if(number(list,"ActiveIndex")==target.intValue)call0(list,"SnapBack");
}
-(void)gridError:(NSString*)msg {
 if(phoneGrid(gridViewport.safe))[self notice:@"Browse" message:msg];
 else [songCount setText:msg];
}
-(void)collectionView:(UICollectionView*)grid didSelectItemAtIndexPath:(NSIndexPath*)p {
 if(grid!=tiles||p.item<0||(U)p.item>=results.count)return;
 [grid deselectItemAtIndexPath:p animated:NO];
 DTCover *e=results[p.item];
 if(inStore){[self chooseDownload:e];return;}
 if(selections){[self toggleExport:e];return;}
 Obj view=findScene(mapClass,NO),list=ref(ref(view,"Refs"),"SongListView");
 int i=e->index,n,k;
 Obj *songs=elements(ref(view,"songs"),&n),*items=elements(ref(list,"ItemList"),&k);
 if(!songs||!items||i<0||i>=n||n!=k||![e->songPath isEqualToString:textOf(ref(songs[i],"SongPath"))?:@""]){
  savedScroll=grid.contentOffset.y;
  if([self readCatalog:view])[self rebuildGrid:YES];
  [self gridError:@"List changed. Tap again."];return;
 }
 if(!revealSong(view,list,items[i])){[self gridError:@"Clear the song list filter first."];return;}
 BOOL ok=NO;void *args[]={&i};
 // ActivateItem selects the original row. ActiveConfirm would start play.
 invoke(object_get_class(list),list,"ActivateItem",1,8,args,&ok);
 if(!ok||number(list,"ActiveIndex")!=i){[self gridError:@"Could not select song."];return;}
 if(armed)[self remember:view];
 [self closeBrowser:nil];
 [self performSelector:@selector(snapChosen:) withObject:[NSNumber numberWithInt:i] afterDelay:.20];
}
