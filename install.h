#import "packages.h"
#import "placeholders.h"

#import "mapcheck.h"
@interface DTMapCheck:NSObject {
@public DTMap state;
 NSMutableString *value;
}
@end
@implementation DTMapCheck
-(void)parser:(NSXMLParser*)p didStartElement:(NSString*)tag namespaceURI:(NSString*)uri qualifiedName:(NSString*)name attributes:(NSDictionary*)attrs {
 if(!mapEnter(&state,tag.UTF8String)){state.invalid=1;[p abortParsing];return;}
 if(state.field)value=[NSMutableString new];
}
-(void)parser:(NSXMLParser*)p foundCharacters:(NSString*)text {
 if(!value)return;
 if(value.length+text.length>64){state.invalid=1;[p abortParsing];return;}
 [value appendString:text];
}
-(void)parser:(NSXMLParser*)p didEndElement:(NSString*)tag namespaceURI:(NSString*)uri qualifiedName:(NSString*)name {
 if(!mapLeave(&state,value?trim(value).UTF8String:0)){state.invalid=1;[p abortParsing];}
 value=nil;
}
@end
static BOOL mapOK(NSData *data,double *duration){
 if(!data.length||data.length>18000000)return NO;
 NSString *text=[[NSString alloc]initWithData:data encoding:4];
 if(!text||[text containsString:@"<!DOCTYPE"]||[text containsString:@"<!ENTITY"])return NO;
 __attribute__((objc_precise_lifetime)) DTMapCheck *check=[DTMapCheck new];
 NSXMLParser *p=[[NSXMLParser alloc]initWithData:data];
 int capacity=(int)(data.length/24)+1;if(capacity>180000)capacity=180000;
 DTMap *s=&check->state;
 s->capacity=capacity;s->notes=calloc(capacity,sizeof(DTNote));if(!s->notes)return NO;
 [p setDelegate:check];[p setShouldResolveExternalEntities:NO];
 BOOL ok=[p parse]&&mapComplete(s,duration);
 free(s->notes);s->notes=0;[p setDelegate:nil];return ok;
}
static BOOL imageOK(NSData *data){
 if(data.length<10)return NO;
 const Byte *b=data.bytes;
 if(!(b[0]==0xff&&b[1]==0xd8&&b[2]==0xff)&&le32(b)!=0x474e5089)return NO;
 void *source=CGImageSourceCreateWithData((__bridge const void*)data,0);
 if(!source)return NO;
 NSDictionary *opts=@{kCGImageSourceCreateThumbnailFromImageAlways:@YES,kCGImageSourceThumbnailMaxPixelSize:@64,kCGImageSourceShouldCacheImmediately:@YES};
 void *cg=CGImageSourceCreateThumbnailAtIndex(source,0,(__bridge const void*)opts);
 CFRelease(source);if(cg)CFRelease(cg);return cg!=0;
}
static BOOL audioOK(NSData *data){
 if(!data.length)return NO;
 AVAudioPlayer *clip=[[AVAudioPlayer alloc]initWithData:data error:0];
 return clip.duration>0&&clip.duration<7200;
}
static BOOL writeAsset(NSData *data,NSString *file){
 if(!data.length)return NO;
 NSData *wrapped=chartBytes(data,YES);
 return wrapped.length&&wrapped.length<64000000&&[wrapped writeToFile:file atomically:YES];
}
static BOOL folderAt(NSString *s){return [[NSFileManager defaultManager]createDirectoryAtPath:s withIntermediateDirectories:NO attributes:nil error:0];}
static BOOL under(NSString *folder,NSString *s){
 NSString *base=[folder stringByResolvingSymlinksInPath];
 if(!base.length||!s.length)return NO;
 NSString *prefix=[base hasSuffix:@"/"]?base:[base stringByAppendingString:@"/"];
 // iOS tmp can be a link. Resolving a not-yet-created index or song
 // directory as a whole can leave the parent link unresolved.
 NSDictionary *attrs=[[NSFileManager defaultManager] attributesOfItemAtPath:s error:0];
 if([attrs[@"NSFileType"]isEqualToString:@"NSFileTypeSymbolicLink"])return NO;
 if(attrs)return [[s stringByResolvingSymlinksInPath]hasPrefix:prefix];
 NSString *leaf=[s lastPathComponent],*parent=[[s stringByDeletingLastPathComponent]stringByResolvingSymlinksInPath];
 if(!leaf.length||[leaf isEqualToString:@"."]||[leaf isEqualToString:@".."]||!parent.length)return NO;
 return [[parent stringByAppendingPathComponent:leaf]hasPrefix:prefix];
}
@interface NSObject(DTFileDates)
-(double)timeIntervalSinceNow;
@end
static void sweepStaging(void){
 NSString *root=NSTemporaryDirectory();
 if(!root.length)return;
 NSFileManager *fs=[NSFileManager defaultManager];
 NSArray *files=[fs contentsOfDirectoryAtPath:root error:0];
 for(U i=0;i<files.count;i++)@autoreleasepool{
  NSString *name=files[i];if(!stagingName(name.UTF8String))continue;
  NSString *dir=[root stringByAppendingPathComponent:name];
  NSDictionary *info=[fs attributesOfItemAtPath:dir error:0];
  if([info[@"NSFileType"]isEqualToString:@"NSFileTypeDirectory"]&&
     [info[@"NSFileModificationDate"]timeIntervalSinceNow]< -86400&&under(root,dir))
   [fs removeItemAtPath:dir error:0];
 }
}
#include "library.h"
extern NSString *const NSFileSystemFileNumber;
@interface DTInstaller:NSObject {
@public DTArchive *pack,*source;
 NSString *root,*stage,*indexPath,*error,*firstID;
 NSData *before;
 NSMutableString *append;
 NSMutableArray *folders;
 NSMutableArray *movedIDs;
 NSMutableDictionary *ids,*songPaths,*legacy;
 NSString *preferredPath;
 U done,skipped,chartCount,used,existing,omitted,blanks,silent;
}
@end
@implementation DTInstaller
-(BOOL)fail:(NSString*)s {if(!error)error=s;return NO;}
-(BOOL)prepare:(DTArchive*)bundle root:(NSString*)directory {
 pack=bundle;root=directory;
 indexPath=[root stringByAppendingPathComponent:@"__rena_index_2"];
 NSFileManager *fs=[NSFileManager defaultManager];
 if(!under(root,indexPath))return [self fail:@"Invalid song index location."];
 if([fs fileExistsAtPath:indexPath]){
  if([[fs attributesOfItemAtPath:indexPath error:0][@"NSFileSize"] unsignedLongValue]>16000000)
   return [self fail:@"The library index is too large to update safely."];
  before=[NSData dataWithContentsOfFile:indexPath];
  if(!before)return [self fail:@"Cannot read the song index."];
 }
 NSString *prior=before.length?[[NSString alloc]initWithData:before encoding:4]:@"";
 if(!prior||(trim(prior).length&&![trim(prior) hasSuffix:@"E."]))return [self fail:@"The existing index is incomplete. Restore it before importing."];
 ids=[NSMutableDictionary new];songPaths=[NSMutableDictionary new];folders=[NSMutableArray new];append=[NSMutableString new];
 if(pack->repairs.count){
  if(![pack->scanIndex isEqualToData:before])return [self fail:@"The library changed. Please scan again."];
  NSArray *keys=pack->repairs.allKeys;
  for(U i=0;i<keys.count;i++)songPaths[pack->repairs[keys[i]][2]]=@YES;
 }
 NSArray *rows=[withoutBOM(prior) componentsSeparatedByString:@"\n"];
 NSString *key=nil;
 for(U i=0;i<rows.count;i++){
  NSString *s=indexLineText(rows[i]);
  if([s hasPrefix:@"B."]){key=[[s substringFromIndex:2] lowercaseString];ids[key]=@"";existing++;}
  else if(key&&[s hasPrefix:@"S?"])ids[key]=[s substringFromIndex:2];
  else if([s isEqualToString:@"E."])key=nil;
 }
 // Unfinished staging belongs in the system temporary directory, outside
 // Files. It can be reclaimed even if the process dies before cancellation.
 NSString *scratch=[NSTemporaryDirectory() stringByAppendingPathComponent:[@".import-" stringByAppendingString:[[NSUUID UUID]UUIDString]]];
 if(!folderAt(scratch))return [self fail:@"Could not create a temporary import folder."];
 stage=scratch;movedIDs=[NSMutableArray new];return YES;
}
-(void)clean {
 // Until the index commits, return only directories we moved ourselves
 // to staging. Never remove a folder substituted by another file manager.
 NSFileManager *fs=[NSFileManager defaultManager];
 for(U i=0;i<movedIDs.count;i++)@autoreleasepool{
  NSString *dir=folders[i],*target=[root stringByAppendingPathComponent:dir];
  NSDictionary *info=[fs attributesOfItemAtPath:target error:0];
  if([dir hasPrefix:@"Lab-"]&&under(root,target)&&[info[@"NSFileType"]isEqualToString:@"NSFileTypeDirectory"]&&
     info[NSFileSystemFileNumber]&&[info[NSFileSystemFileNumber]unsignedLongValue]==[movedIDs[i]unsignedLongValue])
   [fs moveItemAtPath:target toPath:[stage stringByAppendingPathComponent:dir] error:0];
 }
 movedIDs=nil;
 if(stage&&under(NSTemporaryDirectory(),stage)&&[[stage lastPathComponent]hasPrefix:@".import-"])
  [[NSFileManager defaultManager]removeItemAtPath:stage error:0];
 stage=nil;
}
-(NSData*)asset:(NSString*)key max:(U)max {
 DTZipItem *entry=key&&source?source->items[key]:nil;
 if(!entry||!entry->part.size||entry->part.size>max||entry->part.size>260000000-used){
  error=[NSString stringWithFormat:@"%@ is missing, empty or exceeds the size limit.",[key lastPathComponent]?:@"A file"];return nil;
 }
 NSData *bytes=[source read:key limit:max];
 if(!bytes.length||bytes.length>max||bytes.length>260000000-used){
  error=[NSString stringWithFormat:@"Could not unpack %@. Download a fresh copy of the ZIP.",[key lastPathComponent]];return nil;
 }
 used+=bytes.length;
 return bytes;
}
-(BOOL)duplicate:(NSString*)uid {
 NSString *path=uid.length?ids[uid]:nil;
 if(!path)return NO;
 if(path.length)songPaths[path]=@YES;
 skipped++;return YES;
}
// Only bad source data is recoverable during Scan & Fix. Storage errors
// and index conflicts still cancel the entire transaction, as do bad ZIPs
// explicitly selected in Files.
-(BOOL)invalidSong:(NSString*)why {
 if(!pack->diskRoot)return [self fail:why];
 DTImportSong *s=pack->songs[done-1];
 [pack skip:s->title reason:error?:why];error=nil;return YES;
}
-(BOOL)copyVerified:(NSArray*)bytes original:(NSDictionary*)row {
 // Older scans gave an unindexed copy a local ID. Compare every file
 // before linking it to an archive import. Preserve its ID and scores.
 if(!legacy){
  legacy=[NSMutableDictionary new];NSArray *current=libraryRows(root);
  for(U j=0;j<current.count;j++)@autoreleasepool{
   NSDictionary *r=current[j];
   if(![r[@"S"]hasPrefix:@"Lab-"]||officialRow(r[@"B"]))continue;
   DTZipItem *item=localItem(root,r[@"S"],0);if(!item)continue;
   NSNumber *size=[NSNumber numberWithInt:(int)item->part.size];
   if(!legacy[size])legacy[size]=[NSMutableArray new];
   [legacy[size]addObject:r];
  }
 }
 NSArray *candidates=legacy[[NSNumber numberWithInt:(int)[bytes[0] length]]];
 for(U j=0;j<candidates.count;j++)@autoreleasepool{
  NSDictionary *r=candidates[j];NSArray *paths=rowFiles(r);
  if(paths.count!=bytes.count)continue;
  BOOL same=YES;
  for(U k=0;k<paths.count;k++){
   DTZipItem *item=localItem(root,paths[k],k);
   if(!item||item->part.size!=[bytes[k]length]||
      ![bytes[k]isEqualToData:[NSData dataWithContentsOfFile:item->disk options:1 error:0]]){same=NO;break;}
  }
  if(!same)continue;
  ids[row[@"B"]]=r[@"S"];songPaths[r[@"S"]]=@YES;
  if(!pack->repairs[[r[@"B"]lowercaseString]])skipped++;
  return YES;
 }
 if(existing+folders.count>=10000)return [self fail:@"This would exceed the 10,000-song library limit."];
 NSString *uid=row[@"B"],*folder=[@"Lab-" stringByAppendingString:uid];
 if([[NSFileManager defaultManager]fileExistsAtPath:[root stringByAppendingPathComponent:folder]])
  folder=[NSString stringWithFormat:@"%@-%@",folder,[[NSUUID UUID]UUIDString]];
 NSString *dest=[stage stringByAppendingPathComponent:folder];
 if(!folderAt(dest))return [self fail:@"Could not stage the chart files."];
 DTImportSong *canonical=[DTImportSong new];
 canonical->title=row[@"N"];canonical->artist=row[@"W"];canonical->charter=row[@"U"];
 DTImportSong *original=pack->songs[done-1];
 canonical->information=original->information;
 if(!canonical->information.length||[canonical->information isEqualToString:@"Local import"]){
  // Only a full match of all assets can produce this archive reference.
  canonical->information=[NSString stringWithFormat:@"EDTA-gif archive · %@ · https://github.com/EDTA-gif/dynamite-charts-repository/blob/%@/Charts/__rena_index_2",uid,archiveCatalog()[@"commit"]];
 }
 NSArray *names=rowFiles(row);
 if(!addGrades(canonical,row,names))return [self fail:@"Archive metadata mismatch."];
 NSMutableArray *paths=[NSMutableArray new];
 for(U i=0;i<bytes.count;i++){
  NSString *file=transferPath(folder,i,names[i]);
  if(![bytes[i] writeToFile:[stage stringByAppendingPathComponent:file] atomically:YES])
   return [self fail:@"Cannot copy the song. Check available storage."];
  [paths addObject:file];
 }
 [append appendString:indexLine(uid,canonical,paths)];
 [folders addObject:folder];ids[uid]=paths[0];songPaths[paths[0]]=@YES;
 if(!preferredPath)preferredPath=paths[0];
 chartCount+=canonical->maps.count;if(!firstID)firstID=uid;
 return YES;
}
-(BOOL)stageNext {
 if(done>=pack->songs.count)return NO;
 DTImportSong *s=pack->songs[done++];
 source=s->source;
 if(pack->migrating||source->migrating||source->diskRoot)used=0;
 recoverLevels(s);
 NSArray *verified=verifiedFiles(s);
 if(verified&&[self duplicate:[s->archiveID lowercaseString]])return YES;
 if(verified)return [self copyVerified:verified original:officialRow(s->archiveID)];
 if(pack->fromStore)return [self fail:@"Archive verification failed. No songs were added."];
 if((!s->music||!s->cover)&&!pack->allowPlaceholders){
  if(pack->skipIncomplete){omitted++;return YES;}
  return [self fail:@"The song needs music and a cover. Choose Import with placeholders to supply the missing files."];
 }
 NSData *music=s->music?[self asset:s->music max:63000000]:nil;
 if(s->music&&!audioOK(music))return [self invalidSong:@"This audio file is damaged or unsupported. Use MP3."];
 NSMutableString *fingerprint=[NSMutableString new];
 NSMutableArray *maps=[NSMutableArray new];
 double duration=8;
 U xmlSize=0;
 for(U i=0;i<s->maps.count;i++){
  NSData *d=[self asset:s->maps[i] max:18000000];
  xmlSize+=d.length;
  if(xmlSize>36000000)return [self invalidSong:@"The XML files for one song exceed 36 MB."];
  if(!mapOK(d,&duration))return [self invalidSong:[NSString stringWithFormat:@"%@ is not playable. Check the CMap notes and tempo.",[s->maps[i] lastPathComponent]]];
  [maps addObject:d];
 }
 if(!s->music){
  music=silentSong(duration);
  if(!music||!audioOK(music))return [self invalidSong:@"Could not create a silent track. Check the chart length and tempo."];
  used+=music.length;
  if(used>260000000)return [self fail:@"The silent tracks exceed the import limit. Split the pack."];
 }
 [fingerprint appendString:hashID(music)];
 for(U i=0;i<maps.count;i++)[fingerprint appendString:hashID(maps[i])];
 NSString *uid=hashID([fingerprint dataUsingEncoding:4]);
 if([self duplicate:uid])return YES;
 if(existing+folders.count>=10000)return [self fail:@"This would exceed the 10,000-song library limit."];
 NSString *folder=[@"Lab-" stringByAppendingString:uid];
 // A force-quit after the move but before the atomic index write can leave
 // an unindexed folder. Retry under a fresh name without touching that data.
 if([[NSFileManager defaultManager]fileExistsAtPath:[root stringByAppendingPathComponent:folder]])
  folder=[NSString stringWithFormat:@"%@-%@",folder,[[NSUUID UUID]UUIDString]];
 NSString *dest=[stage stringByAppendingPathComponent:folder];
 if(!folderAt(dest))return [self fail:@"Could not stage the chart files."];
 if(!writeAsset(music,[dest stringByAppendingPathComponent:@"music.mp3.rnx"]))return [self fail:@"Cannot write music. Check available storage."];
 NSData *cover=s->cover?[self asset:s->cover max:18000000]:blackCover();
 if(!imageOK(cover))return [self invalidSong:@"Unreadable cover image. Use a PNG or JPEG."];
 NSString *image=((const Byte*)cover.bytes)[0]==137?@"cover.png.rnx":@"cover.jpg.rnx";
 if(!writeAsset(cover,[dest stringByAppendingPathComponent:image]))return [self fail:@"Could not save the cover."];
 NSData *preview=s->preview?[self asset:s->preview max:63000000]:music;
 if(!audioOK(preview))return [self invalidSong:@"Unreadable preview MP3."];
 if(!writeAsset(preview,[dest stringByAppendingPathComponent:@"preview.mp3.rnx"]))return [self fail:@"Could not write the preview MP3."];
 NSMutableString *h=[NSMutableString new],*m=[NSMutableString new];
 for(U i=0;i<maps.count;i++){
  NSString *filename=[NSString stringWithFormat:@"chart-%lu.xml.rnx",i];
  if(!writeAsset(maps[i],[dest stringByAppendingPathComponent:filename]))return [self fail:@"Could not write the chart XML."];
  [h appendFormat:@"%@,%@;",s->tiers[i],s->levels[i]];[m appendFormat:@"%@/%@;",folder,filename];
 }
 // Never trust archive IDs or rank flags. New local imports are unranked.
 [append appendFormat:@"B.%@\nN?%@\nS?%@/music.mp3.rnx\nC?%@/%@\nP?%@/preview.mp3.rnx\nU?%@\nW?%@\nI?%@\nH?%@\nM?%@\nE.\n\n",
  uid,s->title,folder,folder,image,folder,s->charter?:@"",s->artist?:@"",s->information?:@"Local import",h,m];
 NSString *path=[folder stringByAppendingPathComponent:@"music.mp3.rnx"];
 [folders addObject:folder];ids[uid]=path;songPaths[path]=@YES;chartCount+=maps.count;
 if(!preferredPath)preferredPath=path;
 if(!s->cover)blanks++;
 if(!s->music)silent++;
 if(!firstID)firstID=uid;
 return YES;
}
-(BOOL)moveUpTo:(U)count {
 if(!stage||error||done!=pack->songs.count)return NO;
 NSFileManager *fs=[NSFileManager defaultManager];
 while(movedIDs.count<folders.count&&count--)@autoreleasepool{
  NSString *dir=folders[movedIDs.count],*target=[root stringByAppendingPathComponent:dir];
  NSString *from=[stage stringByAppendingPathComponent:dir];
  NSDictionary *attrs=[fs attributesOfItemAtPath:from error:0];
  NSNumber *node=attrs[NSFileSystemFileNumber];
  if(!node||![attrs[@"NSFileType"]isEqualToString:@"NSFileTypeDirectory"]||
     ![dir hasPrefix:@"Lab-"]||!under(stage,from)||!under(root,target)||[fs fileExistsAtPath:target]||
     ![fs moveItemAtPath:from toPath:target error:0])
   return [self fail:@"The library changed or storage is full. Try importing again."];
  [movedIDs addObject:node];
 }
 return YES;
}
-(BOOL)commit {
 if(!stage||error||done!=pack->songs.count)return NO;
 if(!folders.count&&!pack->repairs.count){[self clean];return YES;}
 NSFileManager *fs=[NSFileManager defaultManager];
 NSData *next=[append dataUsingEncoding:4];
 if(!next)return NO;
 NSMutableData *data=[NSMutableData new];
 if(before.length){
  if(pack->repairs.count){
   // Replace only H? values. Keep the BOM, line endings, order and IDs.
   NSString *text=[[NSString alloc]initWithData:before encoding:4],*key=nil;
   NSArray *lines=[text componentsSeparatedByString:@"\n"];
   NSMutableArray *result=[NSMutableArray new];NSMutableDictionary *seen=[NSMutableDictionary new];
   for(U j=0;j<lines.count;j++){
    NSString *line=lines[j],*s=trim(withoutBOM(line));
    if([s hasPrefix:@"B."])key=[[s substringFromIndex:2]lowercaseString];
    else if([s isEqualToString:@"E."])key=nil;
    else if(key&&pack->repairs[key]&&[s hasPrefix:@"H?"]){
     NSArray *pair=pack->repairs[key];
     if(seen[key]||![[s substringFromIndex:2]isEqualToString:pair[0]])return [self fail:@"Ambiguous difficulty data. Scan again."];
     line=[line stringByReplacingOccurrencesOfString:s withString:[@"H?" stringByAppendingString:pair[1]]];
     seen[key]=@YES;
    }
    [result addObject:line];
   }
   if(seen.count!=pack->repairs.count)return [self fail:@"Could not verify the original difficulty entries."];
   [data appendData:[[result componentsJoinedByString:@"\n"]dataUsingEncoding:4]];
  }else [data appendData:before];
  const Byte *b=before.bytes;
  if(next.length&&b[before.length-1]!='\n')[data appendData:[@"\n" dataUsingEncoding:4]];
  if(next.length&&(before.length<2||b[before.length-2]!='\n'))[data appendData:[@"\n" dataUsingEncoding:4]];
 }
 [data appendData:next];
 if(data.length>16000000)return [self fail:@"The song index would exceed 16 MB."];
 BOOL success=[self moveUpTo:folders.count]&&under(root,indexPath)&&
   (before?[before isEqualToData:[NSData dataWithContentsOfFile:indexPath]]:![fs fileExistsAtPath:indexPath])&&
   [data writeToFile:indexPath atomically:YES];
 if(success)movedIDs=nil;
 else error=@"The library changed or storage is full. No songs were added.";
 [self clean];return success;
}
@end
