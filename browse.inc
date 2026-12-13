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
 double w=window.bounds.size.w,h=window.bounds.size.h;
 browser=strip(window,window.bounds,tint(.044,.069,.107,1));
 double top=w>=1050?119:166;
 UIView *header=strip(browser,frame(0,0,w,top),tint(.072,.104,.152,1));
 [self button:@"‹  Back" on:header rect:frame(18,14,96,40) action:@selector(libraryBack:)];
 gridTitle=label(header,@"Browse",frame(132,12,121,44),22);
 storeSource=label(header,@"GitHub · EDTA-gif/dynamite-charts-repository",frame(133,34,w*.52-148,22),14);
 [storeSource setTextColor:accent()];[storeSource setHidden:YES];
 songCount=label(header,@"",frame(257,12,w*.52-260,44),15);[songCount setTextColor:accent()];
 search=[[UISearchBar alloc]initWithFrame:frame(w*.52,8,w*.48-12,52)];
 [search setOverrideUserInterfaceStyle:2];[search setSearchBarStyle:2];
 [search setAutocorrectionType:1];[search setAutocapitalizationType:0];
 [search setPlaceholder:@"Search by song name"];[search setText:searchText?:@""];[search setDelegate:self];
 [header addSubview:search];
 BOOL wide=top==119;
 double u=wide?(w-410)/5:browseScale(w)*142,y=wide?67:114;
 double x=wide?18+3*u:18,b=wide?u:(w-28)/2;
 category=[self button:@"All songs" on:header rect:frame(wide?18:8,67,u-8,38) action:@selector(filterCategory:)];
 gridImport=[self button:@"Import ZIP" on:header rect:frame((wide?18:8)+u,67,u-8,38) action:@selector(importZIP:)];
 gridScan=[self button:@"Scan & Fix" on:header rect:frame((wide?18:8)+2*u,67,u-8,38) action:@selector(scanCharts:)];
 coverButton=[self button:@"Covers ON" on:header rect:frame((wide?18:8)+u,67,u*1.35-8,38) action:@selector(toggleCovers:)];
 storeButton=[self button:@"Chart Store" on:header rect:frame(x,y,b-8,38) action:@selector(openStore:)];
 exportButton=[self button:@"Export" on:header rect:frame(x+b,y,b-8,38) action:@selector(exportCharts:)];
 defaultOrder=[self button:@"Default" on:header rect:frame(w-386,67,112,38) action:@selector(orderGrid:)];
 titleOrder=[self button:@"Title" on:header rect:frame(w-264,67,112,38) action:@selector(orderGrid:)];
 levelOrder=[self button:@"Difficulty" on:header rect:frame(w-142,67,124,38) action:@selector(orderGrid:)];
 UICollectionViewFlowLayout *layout=[UICollectionViewFlowLayout new];
 double gridWidth=w-54;
 int columns=(int)bound((gridWidth-16)/157,4,9);
 tileSize=(int)((gridWidth-32-(columns-1)*10)/columns);
 [layout setItemSize:(Size){tileSize,tileSize}];[layout setMinimumInteritemSpacing:10];
 [layout setMinimumLineSpacing:10];[layout setSectionInset:(Insets){14,16,32,16}];
 tiles=[[UICollectionView alloc]initWithFrame:frame(0,top,gridWidth,h-top) collectionViewLayout:layout];
 [tiles setShowsVerticalScrollIndicator:NO];
 gridNavigation=[self listSlider:browser length:h-top-48 action:@selector(scrollGrid:)];
 [gridNavigation setCenter:(Point){w-31,(h+top)/2}];
 [tiles setBackgroundColor:tint(.044,.069,.107,1)];[tiles setContentInsetAdjustmentBehavior:2];
 [tiles setKeyboardDismissMode:1];[tiles setIndicatorStyle:2];
 [tiles registerClass:[UICollectionViewCell class] forCellWithReuseIdentifier:@"cover"];
 [tiles setDataSource:self];[tiles setDelegate:self];[browser addSubview:tiles];
 emptyGrid=label(browser,@"No matching songs",frame(20,182,w-40,40),19);
 [emptyGrid setTextAlignment:1];
 if(!coverCache){coverCache=[NSCache new];[coverCache setCountLimit:90];}
 [self rebuildGrid:YES];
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
  strip(root,frame(0,tileSize-35,tileSize,35),tint(.035,.063,.108,.9));
  name=label(root,@"",frame(9,tileSize-35,tileSize-18,35),15);
  [name setAdjustsFontSizeToFitWidth:NO];[name setLineBreakMode:4];[name setTag:102];
  badge=readout(root,frame(7,7,96,25),13,bright());[badge setTag:103];
  UILabel *state=readout(root,frame(7,tileSize-65,tileSize-14,24),13,bright());[state setTag:104];
  [badge.layer setCornerRadius:12.5];[badge.layer setBorderColor:[bright() CGColor]];
 }
 DTCover *e=results[p.item];[cell setTag:p.item];
 BOOL selected=inStore?e->installed:selections?(!e->builtIn&&selections[e->songID]!=nil):e->index==selectedIndex;
 UILabel *state=(UILabel*)[root viewWithTag:104],*fallback=(UILabel*)[root viewWithTag:105];
 [state setHidden:!selections&&!inStore];
 [state setText:inStore?(selected?@"✓ Installed":@"↓ Download"):(selected?@"✓ Selected":!e->builtIn&&exportRows[e->songID]?@"＋ Select":@"Unavailable")];
 [state setBackgroundColor:selected?tint(.015,.35,.31,.96):bar()];
 [fallback setText:inStore?[NSString stringWithFormat:@"%@  ·  %@",e->storeRow[@"W"],e->storeRow[@"U"]]:@"♫"];
 [fallback setFont:[UIFont systemFontOfSize:inStore?15:36 weight:.4]];
 [fallback setFrame:frame(6,inStore?32:0,tileSize-12,inStore?bound(tileSize-100,16,tileSize):tileSize)];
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
  [songCount setText:@"List changed. Tap again."];return;
 }
 if(!revealSong(view,list,items[i])){[songCount setText:@"Clear the song list filter first."];return;}
 BOOL ok=NO;void *args[]={&i};
 // ActivateItem selects the original row. ActiveConfirm would start play.
 invoke(object_get_class(list),list,"ActivateItem",1,8,args,&ok);
 if(!ok||number(list,"ActiveIndex")!=i){[songCount setText:@"Could not select song."];return;}
 if(armed)[self remember:view];
 [self closeBrowser:nil];
 [self performSelector:@selector(snapChosen:) withObject:[NSNumber numberWithInt:i] afterDelay:.20];
}
