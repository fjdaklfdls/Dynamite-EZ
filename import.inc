// Lab's controls are UIWindow children, whereas UIKit sheets are presented
// by Unity's root controller. Keep the grid alive but out of hit testing.
-(void)hideForImport {
 lastMenu=0;
 [window endEditing:YES];
 [self hideSelection];
 [browser setHidden:YES];
}
-(void)notice:(NSString*)text message:(NSString*)message {
 [self hideForImport];
 UIAlertController *alert=[UIAlertController alertControllerWithTitle:text message:message preferredStyle:1];
 [alert addAction:[UIAlertAction actionWithTitle:@"OK" style:0 handler:0]];
 [window.rootViewController presentViewController:alert animated:YES completion:0];
}
-(void)importZIP:(id)sender {
 if(!wasSelecting||active||optionsOpen||installer||scanner||pendingZIP||!window.rootViewController||[self sheetVisible])return;
 [self hideForImport];
 // Ignore stale results if the previous picker is retained by Files.
 [picker setDelegate:nil];
 UIDocumentPickerViewController *sheet=[[UIDocumentPickerViewController alloc]initForOpeningContentTypes:@[[UTType typeWithFilenameExtension:@"zip"]] asCopy:YES];
 picker=sheet;exportingZIP=NO;
 [sheet setAllowsMultipleSelection:YES];[sheet setDelegate:self];
 [window.rootViewController presentViewController:sheet animated:YES completion:0];
 [sheet.presentationController setDelegate:self];
}
-(void)presentationControllerDidDismiss:(UIPresentationController*)controller {
 // Looking up picker.presentationController after dismissal can yield nil
 // or a new controller. Ask the controller that delivered the callback.
 if(controller.presentedViewController==picker){
  if(exportingZIP)[self finishExport];else picker=nil;
 }
 lastMenu=0;
}
-(void)popoverPresentationControllerDidDismissPopover:(UIPresentationController*)controller {
 [self presentationControllerDidDismiss:controller];
}
-(void)documentPickerWasCancelled:(UIDocumentPickerViewController*)sender {
 if(picker==sender){if(exportingZIP)[self finishExport];else picker=nil;lastMenu=0;}
}
-(void)documentPicker:(UIDocumentPickerViewController*)sender didPickDocumentsAtURLs:(NSArray*)urls {
 if(picker!=sender)return;
 if(exportingZIP){
  [self finishExport];
  if(urls.count&&selections)[self libraryBack:nil];
  return;
 }
 picker=nil;if(!wasSelecting||!urls.count)return;
 // The Files picker owns the temporary copy. Read it before the delegate
 // returns. Keep its mapped bytes alive through the confirmation sheet.
 DTArchive *pack=[DTArchive new];
 BOOL ready=[pack captureURLs:urls];
 // Only unlink the picker's temporary copies. The mapped bytes remain
 // readable. Never remove the user's originals, including local ZIPs.
 for(U i=0;i<urls.count;i++){
  NSString *tmp=[urls[i] path];NSFileManager *fs=[NSFileManager defaultManager];
  if(under(NSTemporaryDirectory(),tmp)&&[[tmp lowercaseString] hasSuffix:@".zip"]&&
     [[fs attributesOfItemAtPath:tmp error:0][@"NSFileType"] isEqualToString:@"NSFileTypeRegular"])
    [fs removeItemAtPath:tmp error:0];
 }
 if(!ready){importConfirmed=NO;pendingZIP=pack;return;}
 if(pack->repo)archiveCatalog(); // Populate the read-only cache on the main thread.
 [self showImportProgress:@"Checking ZIP files…"];
 [self inspectArchive:pack scan:nil];
}
-(void)inspectArchive:(DTArchive*)pack scan:(DTChartScan*)scan {
 if(!inspectionQueue){inspectionQueue=[NSOperationQueue new];[inspectionQueue setMaxConcurrentOperationCount:1];}
 unsigned token=++transferNumber;
 [inspectionQueue addOperationWithBlock:^{
  @autoreleasepool{
   // Only ZIP headers, manifests and directory lookup run here. No
   // game calls, UI updates, or writes to the song library.
   if(scan)[scan discoverFiles];
   else if(![pack inspectFiles]&&!pack->error)pack->error=@"The song information is incomplete.";
   [[NSOperationQueue mainQueue]addOperationWithBlock:^{
    if(self->transferNumber!=token)return;
    [self cancelImport:nil];
    if(scan)[self finishScan:pack];
    else {self->importConfirmed=NO;self->pendingZIP=pack;}
   }];
  }
 }];
}
-(void)showImportProgress:(NSString*)msg {
 [self hideForImport];
 importShade=strip(window,window.bounds,tint(.02,.04,.08,.91));
 importStatus=label(importShade,msg,frame(0,0,500,48),22);
 [importStatus setTextAlignment:1];
 cancelTransfer=[self button:@"Cancel" on:importShade rect:frame(0,0,140,44) action:@selector(cancelImport:)];
 [self layoutTransfer];
}
-(void)layoutTransfer {
 lastViewport=viewport(window);
 Rect s=lastViewport.safe;
 double width=bound(s.size.w-28,0,500);
 [importShade setFrame:window.bounds];
 [importStatus setFrame:frame(midX(s)-width/2,midY(s)-55,width,48)];
 [cancelTransfer setFrame:frame(midX(s)-70,midY(s)+18,140,44)];
}
-(void)scanCharts:(id)sender {
 if(!wasSelecting||active||optionsOpen||installer||scanner||pendingZIP||!window.rootViewController||[self sheetVisible])return;
 scanner=[DTChartScan new];
 [self showImportProgress:@"Checking the song directory…"];
}
-(void)scanStep {
 if([[UIApplication sharedApplication] applicationState]!=0)return;
 if(!scanner->pack){
  if([scanner prepare:[NSHomeDirectory() stringByAppendingPathComponent:@"Documents"]])return;
 }else if([scanner advance]){
  [importStatus setText:[NSString stringWithFormat:@"Checking folders  ·  %lu of %lu",scanner->cursor,scanner->dirs.count]];return;
 }
 DTChartScan *finished=scanner;scanner=nil;
 [importStatus setText:@"Checking folders and ZIP files…"];
 [self inspectArchive:finished->pack scan:finished];
}
-(void)finishScan:(DTArchive*)pack {
 if(pack->error||(!pack->songs.count&&!pack->repairs.count)){
  if([pack->error isEqualToString:@"No unlisted charts were found."]&&wasSelecting&&(!practiceFlag||practiceFlag[1]!=3)){
   Obj v=findScene(mapClass,NO);
   if(v&&libraryRows(libraryRoot()).count)[self reloadAfterImport:v path:nil];
  }
  [self notice:@"Scan & Fix" message:pack->error?:@"No unlisted charts were found."];return;
 }
 importConfirmed=NO;pendingZIP=pack;
}
-(void)checkFile:(DTArchive*)pack {
 if(pack->error){
  [self notice:pack->repo?@"Repository ZIP":pack->fromStore?@"Chart Store":@"Cannot import ZIP" message:pack->error];return;
 }
 if(!pack->songs.count&&!pack->repairs.count){[self notice:@"Import" message:@"No charts found in this selection."];return;}
 DTImportSong *first=pack->songs.count?pack->songs[0]:nil;
 if(first)recoverLevels(first);
 U mapsTotal=0;for(U i=0;i<pack->songs.count;i++)mapsTotal+=((DTImportSong*)pack->songs[i])->maps.count;
 NSMutableArray *tags=[NSMutableArray new];
 for(U i=0;first&&i<first->tiers.count;i++)[tags addObject:[NSString stringWithFormat:@"%@ %@",first->tiers[i],first->levels[i]]];
 NSString *summary=!first?@"No additional song files needed.":pack->songs.count==1?
  [NSString stringWithFormat:@"%@\n%@\n%@",first->title,first->artist?:@"",[tags componentsJoinedByString:@"  ·  "]]:
  [NSString stringWithFormat:@"%lu songs  ·  %lu charts\n%@ and %lu more",pack->songs.count,mapsTotal,first->title,pack->songs.count-1];
 if(pack->repairs.count)summary=[summary stringByAppendingString:[NSString stringWithFormat:@"\n\nRepair missing difficulties for %lu songs matched to the catalog. IDs and scores stay the same.",pack->repairs.count]];
 if(pack->repo)summary=[summary stringByAppendingString:@"\n\nEDTA-gif/dynamite-charts-repository\nImports the full EZ catalog only (8.41 GB). Keep EZ open while it verifies each file. Extra files and score data are ignored."];
 else if(pack->diskRoot)summary=[summary stringByAppendingString:@"\n\nFix adds playable copies to the library. Original files stay in Files."];
 if(pack->ignored)summary=[summary stringByAppendingString:[NSString stringWithFormat:@"\n\nSkipped %lu. First issue: %@",pack->ignored,pack->firstIssue]];
 summary=[summary stringByAppendingString:@"\n\nImports are unranked. Existing entries and scores are kept. Identical imports are skipped."];
 if(pack->incomplete){
  summary=[summary stringByAppendingString:[NSString stringWithFormat:@"\n\n%lu incomplete  ·  %lu missing covers  ·  %lu missing tracks\nPlaceholders use black covers and silence through the last note.",pack->incomplete,pack->missingCovers,pack->missingAudio]];
 }
 UIAlertController *alert=[UIAlertController alertControllerWithTitle:pack->repo?@"Import full catalog?":pack->diskRoot?@"Fix detected charts?":@"Add to Single Play?" message:summary preferredStyle:1];
 [alert addAction:[UIAlertAction actionWithTitle:@"Cancel" style:1 handler:0]];
 if(pack->incomplete&&pack->incomplete<pack->songs.count){
  [alert addAction:[UIAlertAction actionWithTitle:@"Import complete songs only" style:0 handler:^(UIAlertAction *action){
   pack->skipIncomplete=YES;self->importConfirmed=YES;self->pendingZIP=pack;
  }]];
 }
 NSString *actionName=pack->incomplete?@"Import with placeholders":(pack->diskRoot?@"Fix & Add":@"Import");
 [alert addAction:[UIAlertAction actionWithTitle:actionName style:0 handler:^(UIAlertAction *action){
   pack->allowPlaceholders=pack->incomplete>0;
   self->importConfirmed=YES;self->pendingZIP=pack;
 }]];
 [self hideForImport];
 [window.rootViewController presentViewController:alert animated:YES completion:0];
}
-(void)startImport:(DTArchive*)pack {
 DTInstaller *job=[DTInstaller new];
 if(![job prepare:pack root:[NSHomeDirectory() stringByAppendingPathComponent:@"Documents"]]){
  [self notice:@"Import stopped" message:job->error];return;
 }
 installer=job;[self showImportProgress:@"Checking chart files…"];
 [self performSelector:@selector(importNext:) withObject:job afterDelay:.06];
}
-(void)cancelImport:(id)sender {
 transferNumber++;[transfer cancel];transfer=nil;
 if(outgoing)[self finishExport];
 scanner=nil;[installer clean];installer=nil;[importShade removeFromSuperview];importShade=nil;importStatus=nil;cancelTransfer=nil;
 lastMenu=0;
}
-(void)importResult:(DTInstaller*)job refreshed:(BOOL)refreshed {
 U n=job->folders.count;
 NSString *titleText=n?@"Import complete":job->pack->repairs.count?@"Difficulties repaired":job->pack->ignored?@"No new songs added":@"Already in your library";
 NSMutableString *summary=[NSMutableString new];
 if(n)[summary appendFormat:@"%lu %@ added · %lu %@",n,n==1?@"song":@"songs",job->chartCount,job->chartCount==1?@"chart":@"charts"];
 if(job->pack->repairs.count)[summary appendFormat:@"%@Updated missing levels for %lu songs.",n?@"\n":@"",job->pack->repairs.count];
 if(job->skipped)[summary appendFormat:@"%@%lu %@ skipped.",summary.length?@"\n":@"",job->skipped,job->skipped==1?@"duplicate":@"duplicates"];
 if(job->omitted)[summary appendFormat:@"\n%lu incomplete songs skipped.",job->omitted];
 if(job->pack->ignored)[summary appendFormat:@"\n%lu skipped. First issue: %@",job->pack->ignored,job->pack->firstIssue];
 if(job->blanks||job->silent)[summary appendFormat:@"\nBlack covers created: %lu  ·  Silent tracks: %lu",job->blanks,job->silent];
 if(!refreshed)[summary appendString:@"\nReopen Single Play to see your songs."];
 NSDictionary *paths=job->songPaths;
 if(!refreshed||!paths.count){[self notice:titleText message:summary];return;}
 [self hideForImport];
 UIAlertController *alert=[UIAlertController alertControllerWithTitle:titleText message:summary preferredStyle:1];
 [alert addAction:[UIAlertAction actionWithTitle:@"Done" style:1 handler:0]];
 [alert addAction:[UIAlertAction actionWithTitle:@"Show in Browse" style:0 handler:^(UIAlertAction *action){
  self->pendingResults=paths;
 }]];
 [window.rootViewController presentViewController:alert animated:YES completion:0];
}
-(void)importNext:(DTInstaller*)job {
 if(job!=installer)return;
 BOOL failedSong=NO;
 @autoreleasepool{
  if(job->done<job->pack->songs.count){
   if([job stageNext]){
    [importStatus setText:job->done==job->pack->songs.count?@"Finishing import…":[NSString stringWithFormat:@"Preparing song %lu of %lu",job->done+1,job->pack->songs.count]];
    [self performSelector:@selector(importNext:) withObject:job afterDelay:.001];return;
   }
   failedSong=YES;
  }
 }
 // Wait for the native order animation before committing and refreshing.
 // The display link continues to advance the gate while the sheet is up.
 if(!failedSong&&wasSelecting&&!active&&practiceFlag&&practiceFlag[1]==3){
  [self performSelector:@selector(importNext:) withObject:job afterDelay:.08];return;
 }
 Obj v=findScene(mapClass,NO);
 BOOL ready=!failedSong&&v&&wasSelecting&&!active&&!findScene(settingsClass,NO);
 if(ready&&job->folders.count>job->movedIDs.count+16&&[job moveUpTo:16]){
  [importStatus setText:[NSString stringWithFormat:@"Adding folders  ·  %lu of %lu",job->movedIDs.count,job->folders.count]];
  [self performSelector:@selector(importNext:) withObject:job afterDelay:.001];return;
 }
 BOOL ok=ready&&!job->error&&[job commit];
 [self cancelImport:nil];
 if(!ok){
  NSString *why=job->error?:@"Return to Single Play and try again.";
  if(failedSong&&job->done&&job->done<=job->pack->songs.count){
   DTImportSong *s=job->pack->songs[job->done-1];
   why=[NSString stringWithFormat:@"%@\n%@\n\nNo songs were added.",s->title,why];
  }
  [self notice:@"Import stopped" message:why];return;
 }
 if(!job->folders.count&&!job->pack->repairs.count){[self importResult:job refreshed:YES];return;}
 NSString *path=job->preferredPath?:job->songPaths.allKeys[0];
 [self importResult:job refreshed:[self reloadAfterImport:v path:path]];
}
-(BOOL)reloadAfterImport:(Obj)v path:(NSString*)path {
 if(!path)path=textOf(ref(song(v),"SongPath"));
 call0(ref(ref(v,"Refs"),"SongListScroller"),"StopMovement");
 if(practiceFlag){practiceFlag[1]=3;nextOrderAt=0;settlingFrames=0;}
 BOOL refreshed=call0(v,"RefreshSongList");
 if(refreshed){
  ordering=0;lastList=0;
  if(!path.length){NSArray *rows=libraryRows(libraryRoot());if(rows.count)path=rows[0][@"S"];}
  if(path.length){
   [self focusImported:path];
   [self performSelector:@selector(focusImported:) withObject:path afterDelay:.24];
   [self performSelector:@selector(focusImported:) withObject:path afterDelay:.60];
  }
  if(browser){
   savedScroll=tiles.contentOffset.y;
   if(browseCategory==3){browseCategory=0;shownImports=nil;}
   refreshed=[self readCatalog:v];
   if(refreshed)[self rebuildGrid:YES];
  }
 }
 return refreshed;
}
-(void)focusImported:(NSString*)path {
 if(!wasSelecting||active||optionsOpen||navigation.isTracking||installer||scanner)return;
 Obj view=findScene(mapClass,NO),list=ref(ref(view,"Refs"),"SongListView");
 int n,k;Obj *songs=elements(ref(view,"songs"),&n),*items=elements(ref(list,"ItemList"),&k);
 if(!view||!list||!songs||!items||n!=k||n>10000)return;
 for(int i=0;i<n;i++){
  if(![path isEqualToString:textOf(ref(songs[i],"SongPath"))])continue;
  if(!revealSong(view,list,items[i]))return;
  if(number(list,"ActiveIndex")!=i||number(view,"<CurrentActive>k__BackingField")!=i||!inNativeList(items[i])){
   BOOL ok=NO;void *args[]={&i};
   invoke(object_get_class(list),list,"ActivateItem",1,8,args,&ok);
   if(!ok)return;
  }
  call0(list,"RequestRefreshLayout");call0(list,"SnapBack");
  if(armed)[self remember:view];
  selectedIndex=i;return;
 }
}
