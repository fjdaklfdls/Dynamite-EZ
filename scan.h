// Discover unindexed assets without modifying the Files directory. Build the
// same import plan used by the ZIP picker. Defer all writes until confirmation.
@interface DTChartScan:NSObject {
@public DTArchive *pack;
 NSMutableArray *dirs;
 NSMutableDictionary *known;
 U cursor,entries;
 DTZipBudget budget;
 NSArray *rows;
 NSDictionary *present;
 DTArchive *library;
 NSString *prefix;
 U rowCursor,indexRows,repairCursor;
 NSArray *existing;
}
@end
@implementation DTChartScan
-(BOOL)prepare:(NSString*)root {
 pack=[DTArchive new];pack->diskRoot=root;pack->zipName=@"Local chart";
 known=[NSMutableDictionary new];dirs=[NSMutableArray new];[dirs addObject:@""];
 NSFileManager *fs=[NSFileManager defaultManager];
 NSString *path=[root stringByAppendingPathComponent:@"__rena_index_2"];
 if(![fs fileExistsAtPath:path])return YES;
 NSDictionary *info=[fs attributesOfItemAtPath:path error:0];
 if(![info[@"NSFileType"] isEqualToString:@"NSFileTypeRegular"]||!under(root,path)||[info[@"NSFileSize"] unsignedLongValue]>16000000)
  return [pack fail:@"Cannot safely read this library index."];
 NSString *text=[NSString stringWithContentsOfFile:path encoding:4 error:0];
 if(!text||(trim(text).length&&![trim(text) hasSuffix:@"E."]))return [pack fail:@"The library index is incomplete. Restore it before scanning."];
 NSArray *lines=[withoutBOM(text) componentsSeparatedByString:@"\n"];
 if([text containsString:@",-1;"]){
  pack->scanIndex=[NSData dataWithContentsOfFile:path];
  pack->repairs=[NSMutableDictionary new];existing=libraryRows(root);
 }
 for(U i=0;i<lines.count;i++){
  NSString *s=indexLineText(lines[i]);
  if(![s hasPrefix:@"S?"]&&![s hasPrefix:@"C?"]&&![s hasPrefix:@"P?"]&&![s hasPrefix:@"M?"])continue;
  NSString *value=[s substringFromIndex:2];
  NSArray *paths=[s hasPrefix:@"M?"]?[value componentsSeparatedByString:@";"]:@[value];
  for(U j=0;j<paths.count;j++){NSString *key=keyPath(paths[j]);if(key)known[key]=@YES;}
 }
 return YES;
}
// Return YES while more folders remain. Symlinks and dotfiles are ignored.
// Never load the media belonging to existing index entries.
-(BOOL)advance {
 NSFileManager *fs=[NSFileManager defaultManager];
 if(repairCursor<existing.count){
  for(int step=0;repairCursor<existing.count&&step<100;step++)@autoreleasepool{
   NSDictionary *r=existing[repairCursor++];
   if(![r[@"H"] containsString:@",-1;"]||![r[@"B"] length]||![r[@"S"] length])continue;
   step+=25;
   NSArray *h=[r[@"H"] componentsSeparatedByString:@";"],*m=[r[@"M"] componentsSeparatedByString:@";"];
   if(h.count!=m.count||h.count>33)continue;
   NSMutableArray *fixed=[NSMutableArray new];
   for(U j=0;j<h.count;j++)@autoreleasepool{
    NSString *grade=h[j];
    if([grade hasSuffix:@",-1"]){
     DTZipItem *item=localItem(pack->diskRoot,m[j],3);
     if(item&&item->part.size<=18000000){
      NSArray *identity=mapIdentity([NSData dataWithContentsOfFile:item->disk options:1 error:0]);
      if(identity&&![identity[0] hasSuffix:@",-1"])grade=identity[0];
     }
    }
    [fixed addObject:grade];
   }
   NSString *next=[fixed componentsJoinedByString:@";"];
   if(![next isEqualToString:r[@"H"]])pack->repairs[[r[@"B"]lowercaseString]]=@[r[@"H"],next,r[@"S"]];
  }
  return YES;
 }
 if(library){
  // Keep scans cancellable, even with thousands of original songs.
  for(U step=0;rowCursor<rows.count&&step<80;step++)@autoreleasepool{
   NSDictionary *r=rows[rowCursor++];
   // An incomplete index row still owns its files. Reserve even when
   // only the second chart folder is present, before validation.
   NSArray *paths=rowFiles(r);BOOL foundMap=NO;
   for(U j=0;j<paths.count;j++){
    NSString *rel=keyPath(paths[j]);
    if(!rel||!validLibraryName(paths[j],j))continue;
    if(j>=3&&present[[rel componentsSeparatedByString:@"/"][0]])foundMap=YES;
    known[[prefix stringByAppendingPathComponent:rel]]=@YES;
   }
   if(!foundMap)continue;
   step+=5;
   if(!appendLibraryRow(library,r)){
    [pack skip:r[@"N"] reason:library->error?:@"Incomplete indexed song. Check the original files."];
    library->error=nil;continue;
   }
  }
  if(rowCursor<rows.count)return YES;
  if(library->songs.count&&![pack merge:library])return NO;
  library=nil;rows=nil;present=nil;
  // Resume the same folder for any files not claimed by its index.
  cursor--;
 }
 for(int step=0;step<24&&cursor<dirs.count;step++)@autoreleasepool{
  NSString *dir=dirs[cursor++],*root=pack->diskRoot;
  NSString *path=dir.length?[root stringByAppendingPathComponent:dir]:root;
  if(dir.length&&(!under(root,path)||![[fs attributesOfItemAtPath:path error:0][@"NSFileType"] isEqualToString:@"NSFileTypeDirectory"]))
   {[pack skip:dir reason:@"Folder changed during scan"];continue;}
  NSArray *names=[fs contentsOfDirectoryAtPath:path error:0];
  if(!names){[pack skip:dir reason:@"Unreadable folder"];continue;}
  if(dir.length&&![prefix isEqualToString:dir]&&[names containsObject:@"__rena_index_2"]){
   rows=libraryRows(path);
   if(rows.count){
    if((indexRows+=rows.count)>50000)return [pack fail:@"Too many indexes. Scan smaller groups of folders."];
    library=[DTArchive new];library->diskRoot=path;library->migrating=YES;
    present=directoryNames(names);rowCursor=0;prefix=dir;
    return YES;
   }
   [pack skip:dir reason:@"Unreadable __rena_index_2. Check the original library."];
  }
  if((entries+=names.count)>120000)return [pack fail:@"Too many files. Import smaller batches with Import ZIP."];
  for(U j=0;j<names.count;j++){
   NSString *leaf=names[j];
   if([leaf hasPrefix:@"."]||[leaf hasPrefix:@"__rena_"]||[[leaf lowercaseString] isEqualToString:@"__macosx"])continue;
   NSString *relative=dir.length?[dir stringByAppendingPathComponent:leaf]:leaf;
   NSString *key=keyPath(relative);if(!key||known[key])continue;
   NSString *file=[path stringByAppendingPathComponent:leaf];
   NSDictionary *attrs=[fs attributesOfItemAtPath:file error:0];
   if([attrs[@"NSFileType"] isEqualToString:@"NSFileTypeDirectory"]){
    if(dirs.count>=16000)return [pack fail:@"Too many folders. Use Import ZIP for smaller batches."];
    if([relative componentsSeparatedByString:@"/"].count<=10)[dirs addObject:relative];
    continue;
   }
   if(![attrs[@"NSFileType"] isEqualToString:@"NSFileTypeRegular"])continue;
   NSString *name=fileKey([key lastPathComponent]);
   BOOL zip=[name hasSuffix:@".zip"];
   if(!zip&&![name isEqualToString:@"info.json"]&&![name hasSuffix:@".xml"]&&![name hasSuffix:@".mp3"]&&
      ![name hasSuffix:@".png"]&&![name hasSuffix:@".jpg"]&&![name hasSuffix:@".jpeg"])continue;
   U size=[attrs[@"NSFileSize"] unsignedLongValue];
   if(pack->items[key]){
    [pack->items removeObjectForKey:key];known[key]=@YES;
    [pack skip:relative reason:@"Ambiguous file names. Rename and rescan."];continue;
   }
   if(!size||budget.files>=2048||size>(zip?160000000:64000000)||(!zip&&size>240000000-budget.expanded)){
    [pack skip:relative reason:@"Empty or exceeds scan limits. Try a smaller batch."];continue;
   }
   budget.files++;if(!zip)budget.expanded+=size;
   DTZipItem *item=[DTZipItem new];item->original=relative;item->disk=file;item->part.size=(unsigned)size;
   pack->items[key]=item;
  }
 }
 if(cursor<dirs.count)return YES;
 return NO;
}
-(void)discoverFiles {
 if(!pack->error&&![pack discover:&budget depth:0]&&!pack->error)[pack fail:@"Check the names and contents of your chart files."];
}
@end
