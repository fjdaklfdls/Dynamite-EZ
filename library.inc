// Local browsing, multi-select and the read-only GitHub catalog share
// a recycled grid. Search, sort and scroll are independent of the store.
-(void)libraryControls {
 [gridTitle setText:inStore?@"Chart Store":selections?@"Export":@"Browse"];
 [gridTitle setFrame:inStore?frame(132,5,121,30):frame(132,12,121,44)];
 [storeSource setHidden:!inStore];
 [songCount setFrame:frame(257,inStore?5:12,window.bounds.size.w*.52-260,inStore?30:44)];
 [gridImport setHidden:inStore||selections];[gridScan setHidden:inStore||selections];
 [coverButton setHidden:!inStore];title(coverButton,coversOff?@"Covers OFF":@"Covers ON");
 [coverButton setBackgroundColor:coversOff?bar():tint(.02,.40,.36,1)];
 [storeButton setHidden:selections!=nil];
 title(storeButton,inStore?@"My Library":@"Chart Store");
 [exportButton setHidden:inStore];
 if(selections){
  title(exportButton,[NSString stringWithFormat:@"Save ZIP (%lu)",selections.count]);
  [songCount setText:[NSString stringWithFormat:@"%lu selected",selections.count]];
 }else title(exportButton,@"Export");
 [exportButton setBackgroundColor:selections?tint(.02,.40,.36,1):bar()];
 [storeButton setBackgroundColor:inStore?tint(.02,.40,.36,1):bar()];
 [emptyGrid setText:inStore&&browseCategory==1?@"No missing songs match this search":@"No matching songs"];
}
-(void)restoreLibraryState {
 [self stopArt];
 storeOrder=browseOrder;storeFilter=browseCategory;storeQuery=searchText;storeScroll=tiles.contentOffset.y;
 browseOrder=libraryOrder;browseCategory=libraryCategory;searchText=localQuery;savedScroll=localScroll;
}
-(void)leaveStore {
 if(!inStore)return;
 [self restoreLibraryState];inStore=NO;
 [search setText:searchText?:@""];[search setPlaceholder:@"Search by song name"];
 if(![self readCatalog:findScene(mapClass,NO)]){[self closeBrowser:nil];return;}
 [self rebuildGrid:YES];
}
-(void)libraryBack:(id)b {
 if(inStore){[self leaveStore];return;}
 if(selections){selections=nil;exportRows=nil;[self libraryControls];[tiles reloadData];return;}
 [self closeBrowser:nil];
}
-(void)openStore:(id)sender {
 if(!browser||selections||importShade||[self sheetVisible])return;
 if(inStore){[self leaveStore];return;}
 [browser endEditing:YES];
 NSArray *songs=archiveCatalog()[@"songs"];
 if(!songs.count){[self notice:@"Chart Store" message:@"The catalog could not be read."];return;}
 NSMutableDictionary *owned=[NSMutableDictionary new];
 NSArray *rows=libraryRows(libraryRoot());
  for(U i=0;i<rows.count;i++){NSDictionary *r=rows[i];if([r[@"B"]length])owned[[r[@"B"]lowercaseString]]=r;}
 NSMutableArray *entries=[NSMutableArray new];
 for(U i=0;i<songs.count;i++)@autoreleasepool{
  NSDictionary *r=songs[i];DTCover *e=[DTCover new];
  e->index=e->original=(int)i;e->name=r[@"N"];e->songPath=r[@"S"];e->storeRow=r;
  e->installed=owned[r[@"B"]]!=nil;e->level=-1;
  if(e->installed&&validLibraryName(owned[r[@"B"]][@"C"],1))e->path=owned[r[@"B"]][@"C"];
  NSArray *grades=[r[@"H"] componentsSeparatedByString:@";"];
  for(U j=0;j<grades.count;j++){
   NSArray *pair=[grades[j] componentsSeparatedByString:@","];if(pair.count!=2)continue;
   int n=chartLevel([pair[1]UTF8String]),tier=tierFor([pair[0]uppercaseString]);
   if(!e->badge||n>e->level||(n==e->level&&tier>e->tier)){
    e->badge=[n<0?pair[0]:grades[j] uppercaseString];e->badge=[e->badge stringByReplacingOccurrencesOfString:@"," withString:@" "];
    e->tier=tier;e->level=n;
   }
  }
  [entries addObject:e];
 }
 libraryOrder=browseOrder;libraryCategory=browseCategory;localQuery=searchText;localScroll=tiles.contentOffset.y;
 inStore=YES;catalog=entries;browseOrder=storeOrder;browseCategory=storeFilter;searchText=storeQuery;savedScroll=storeScroll;
 [search setText:searchText?:@""];[search setPlaceholder:@"Song, artist or charter"];
 [self rebuildGrid:YES];
}
-(void)chooseDownload:(DTCover*)e {
 if(!inStore||!e->storeRow||transfer||[self sheetVisible])return;
 NSDictionary *r=e->storeRow;
 NSArray *files=rowFiles(r);U total=0;
 for(U i=0;i<files.count;i++){NSArray *meta=archiveCatalog()[@"files"][files[i]];total+=[meta[0]unsignedLongValue];}
 NSString *caption=[NSString stringWithFormat:@"%@\nChart by %@\n%@\n\nGitHub · EDTA-gif/dynamite-charts-repository\n%@",
  r[@"W"],r[@"U"],[[r[@"H"]stringByReplacingOccurrencesOfString:@"," withString:@" "]stringByReplacingOccurrencesOfString:@";" withString:@"  "],
  e->installed?@"Already in your library.":[NSString stringWithFormat:@"Download %.1f MB as an unranked song?",total/1e6]];
 [self hideForImport];
 UIAlertController *a=[UIAlertController alertControllerWithTitle:r[@"N"] message:caption preferredStyle:1];
 [a addAction:[UIAlertAction actionWithTitle:e->installed?@"OK":@"Cancel" style:1 handler:0]];
 if(!e->installed)[a addAction:[UIAlertAction actionWithTitle:@"Download" style:0 handler:^(UIAlertAction *act){
  if(!self->inStore||!self->wasSelecting||self->importShade)return;
  DTArchive *pack=[DTArchive new];pack->fromStore=YES;
  [self stopArt];
  [self showImportProgress:@"Connecting to GitHub…"];
  [self fetchRow:r files:files index:0 pack:pack token:++self->transferNumber];
 }]];
 [window.rootViewController presentViewController:a animated:YES completion:0];
}
-(void)fetchRow:(NSDictionary*)row files:(NSArray*)files index:(U)i pack:(DTArchive*)pack token:(unsigned)token {
 if(token!=transferNumber||!importShade)return;
 if(i>=files.count){
  if(!appendLibraryRow(pack,row))[pack fail:@"The archive index does not match the downloaded files."];
  [self cancelImport:nil];
  if(!pack->error)[self leaveStore];
  pendingZIP=pack;importConfirmed=!pack->error;return;
 }
 NSString *name=files[i];NSURL *url=archiveURL(name);
 if(!url){[self cancelImport:nil];[pack fail:@"Invalid catalog entry."];pendingZIP=pack;importConfirmed=NO;return;}
 [importStatus setText:[NSString stringWithFormat:@"%@  ·  Downloading %lu of %lu",row[@"N"],i+1,files.count]];
 U expected=[archiveCatalog()[@"files"][name][0] unsignedLongValue];
 transfer=[[NSURLSession sharedSession]downloadTaskWithURL:url completionHandler:^(NSURL *location,NSHTTPURLResponse *response,id err){
  @autoreleasepool{
   NSData *data=nil;
   if(!err&&location&&response.statusCode==200&&[response.URL.host isEqualToString:@"raw.githubusercontent.com"]&&expected&&expected<=63000000){
    NSDictionary *attr=[[NSFileManager defaultManager]attributesOfItemAtPath:location.path error:0];
    if([attr[@"NSFileSize"]unsignedLongValue]==expected){
     NSData *d=[NSData dataWithContentsOfFile:location.path options:1 error:0];
     if(validDownload(d,name))data=d;
    }
   }
   [[NSOperationQueue mainQueue]addOperationWithBlock:^{
    if(token!=self->transferNumber)return;
    self->transfer=nil;
    if(!data){
     [self cancelImport:nil];
     [pack fail:@"Could not download and verify this song from GitHub. Check your connection and try again. Nothing was installed."];
     self->pendingZIP=pack;self->importConfirmed=NO;return;
    }
    DTZipItem *item=[DTZipItem new];item->original=name;item->download=data;item->part.size=(DWord)data.length;
    pack->items[keyPath(name)]=item;
    [self fetchRow:row files:files index:i+1 pack:pack token:token];
   }];
  }
 }];
 [transfer resume];
}
-(void)toggleExport:(DTCover*)entry {
 NSString *key=entry->songID;
 if(entry->builtIn||!key.length||!exportRows[key]){
  [self notice:@"Cannot export" message:entry->builtIn?@"Built-in demos cannot be exported.":@"This song has a missing or conflicting library entry. Check the song index, then reopen Browse."];return;
 }
 if(selections[key])[selections removeObjectForKey:key];else selections[key]=exportRows[key];
 [self libraryControls];[tiles reloadData];
}
-(void)exportCharts:(id)sender {
 if(!browser||inStore||outgoing||importShade||[self sheetVisible])return;
 [browser endEditing:YES];
 if(!selections){
  NSArray *rows=libraryRows(libraryRoot());
  if(!rows.count){[self notice:@"Export" message:@"No indexed songs found. Import a song first."];return;}
  // A shared soundtrack does not identify a chart. Match the native ID
  // and path against the whole index, including rows hidden by a filter.
  NSMutableDictionary *byID=[NSMutableDictionary new],*unique=[NSMutableDictionary new],*seen=[NSMutableDictionary new];
  for(U i=0;i<rows.count;i++){
   NSDictionary *r=rows[i];NSString *key=[r[@"B"]lowercaseString];
   if(key.length)byID[key]=byID[key]?[NSDictionary new]:r;
  }
  for(U i=0;i<catalog.count;i++){
   DTCover *e=catalog[i];NSString *key=e->songID;
   if(e->builtIn||!key.length)continue;
   if(seen[key]){[unique removeObjectForKey:key];continue;}
   seen[key]=@YES;
   NSDictionary *row=byID[key];
   if(e->songPath.length&&[e->songPath isEqualToString:row[@"S"]])unique[key]=row;
  }
  exportRows=unique;selections=[NSMutableDictionary new];
  [self libraryControls];[tiles reloadData];return;
 }
 if(!selections.count){[self notice:@"Export" message:@"Tap the songs you want, then tap Save ZIP. Back cancels selection."];return;}
 NSMutableArray *batch=[NSMutableArray new];
 for(U i=0;i<catalog.count;i++){
  DTCover *e=catalog[i];if(!e->builtIn&&e->songID.length&&selections[e->songID])[batch addObject:selections[e->songID]];
 }
 if(batch.count!=selections.count){[self notice:@"Export stopped" message:@"The song list changed. Reopen Browse and select the songs again."];return;}
 for(U i=0;i<batch.count;i++){
  NSString *info=batch[i][@"I"];
  if(!info.length||[info isEqualToString:@"Local import"])continue;
  [self hideForImport];
  UIAlertController *dialog=[UIAlertController alertControllerWithTitle:@"Include chart notes?" message:@"This ZIP includes the original chart notes, credits and any links in them. Review this information before sharing." preferredStyle:1];
  [dialog addAction:[UIAlertAction actionWithTitle:@"Cancel" style:1 handler:0]];
  [dialog addAction:[UIAlertAction actionWithTitle:@"Include and export" style:0 handler:^(UIAlertAction *action){
   [self beginExport:batch];
  }]];
  [window.rootViewController presentViewController:dialog animated:YES completion:0];return;
 }
 [self beginExport:batch];
}
-(void)beginExport:(NSArray*)batch {
 if(!wasSelecting||!browser||!selections||inStore||outgoing||importShade||!batch.count)return;
 DTExport *job=[DTExport new];
 if(![job start:batch]){[self notice:@"Export" message:job->error];return;}
 outgoing=job;[self showImportProgress:@"Preparing ZIP…"];
 [self performSelector:@selector(writeExport:) withObject:job afterDelay:.04];
}
-(void)writeExport:(DTExport*)job {
 if(!job||job!=outgoing)return;
 @autoreleasepool{
  if(![job step]){
   NSString *failure=job->error;[self cancelImport:nil];[self notice:@"Export stopped" message:failure];return;
  }
  if(job->cursor<job->rows.count){
   [importStatus setText:[NSString stringWithFormat:@"Exporting  ·  %lu of %lu",job->cursor,job->rows.count]];
   [self performSelector:@selector(writeExport:) withObject:job afterDelay:.012];return;
  }
 }
 [importShade removeFromSuperview];importShade=nil;importStatus=nil;
 [self hideForImport];[picker setDelegate:nil];exportingZIP=YES;
 UIDocumentPickerViewController *sheet=[[UIDocumentPickerViewController alloc]initForExportingURLs:job->urls asCopy:YES];
 picker=sheet;[sheet setDelegate:self];
 [window.rootViewController presentViewController:sheet animated:YES completion:0];
 [sheet.presentationController setDelegate:self];
}
-(void)finishExport {
 [outgoing clean];outgoing=nil;exportingZIP=NO;picker=nil;lastMenu=0;
}
