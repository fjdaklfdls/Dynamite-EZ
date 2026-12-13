// Shared between archive downloads, original-library migration and Browse export.
// The bundled catalog contains paths, display metadata and hashes, never media.
#include "generated_catalog.h"
#include "zipwrite.h"
extern int uncompress(Byte*,U*,const Byte*,U);
static NSDictionary *archiveCatalog(void){
 static NSDictionary *cache;
 if(!cache){
  U bytes=catalogSize;
  NSMutableData *raw=[NSMutableData dataWithLength:bytes];
  if(uncompress(raw.mutableBytes,&bytes,catalogBytes,sizeof(catalogBytes))||bytes!=catalogSize)return nil;
  NSDictionary *d=[NSJSONSerialization JSONObjectWithData:raw options:0 error:0];
  if([d[@"songs"] count]!=1510||[d[@"files"] count]!=6666)return nil;
  cache=d;
 }
 return cache;
}
static NSDictionary *officialRow(NSString *uid){
 if(uid.length!=24)return nil;
 static NSMutableDictionary *byID;
 if(!byID){
  NSArray *rows=archiveCatalog()[@"songs"];if(!rows)return nil;
  byID=[NSMutableDictionary new];
  for(U i=0;i<rows.count;i++){NSDictionary *row=rows[i];byID[row[@"B"]]=row;}
 }
 return byID[[uid lowercaseString]];
}
static NSString *fileDigest(NSData *bytes){
 if(!bytes.length||bytes.length>63000000)return nil;
 Byte hash[32];CC_SHA256(bytes.bytes,(unsigned)bytes.length,hash);
 NSMutableString *hex=[NSMutableString new];
 for(int i=0;i<32;i++)[hex appendFormat:@"%02x",(unsigned)hash[i]];
 return hex;
}
static BOOL validDownload(NSData *bytes,NSString *name){
 NSArray *file=archiveCatalog()[@"files"][name];
 return file.count==2&&bytes.length==[file[0] unsignedLongValue]&&[fileDigest(bytes) isEqualToString:file[1]];
}
// Match the complete chart bytes, never song titles or filename digits.
// Called on the main thread. Conflicting grades are deliberately ambiguous.
static NSArray *mapIdentity(NSData *raw){
 if(!raw.length||raw.length>18000000)return nil;
 static NSMutableDictionary *table;
 if(!table){
  table=[NSMutableDictionary new];NSArray *songs=archiveCatalog()[@"songs"];
  NSDictionary *meta=archiveCatalog()[@"files"];
  for(U i=0;i<songs.count;i++)@autoreleasepool{
   NSDictionary *r=songs[i];
   NSArray *m=[r[@"M"] componentsSeparatedByString:@";"],*h=[r[@"H"] componentsSeparatedByString:@";"];
   for(U j=0;j<m.count&&j<h.count;j++){
    NSString *hash=meta[m[j]][1];if(!hash||![h[j] length])continue;
    NSArray *old=table[hash];
    if(!old)table[hash]=@[h[j],r[@"B"]];
    else if(!old.count||![old[0]isEqualToString:h[j]])table[hash]=[NSMutableArray new];
    else table[hash]=@[h[j],@""];
   }
  }
 }
 NSArray *match=table[fileDigest(raw)];
 return match.count?match:nil;
}
static void recoverLevels(DTImportSong *s){
 if(![s->levels containsObject:@"-1"])return;
 NSMutableArray *tiers=[NSMutableArray new],*levels=[NSMutableArray new];
 NSString *candidate=nil;
 for(U i=0;i<s->maps.count;i++)@autoreleasepool{
  NSString *name=s->maps[i],*tier=s->tiers[i],*level=s->levels[i];
  if([level isEqualToString:@"-1"]){
   NSData *raw=[s->source rawAsset:name limit:18000000];
   NSArray *identity=mapIdentity(raw);
   if(!identity&&raw.length&&![name hasSuffix:@".rnx"])identity=mapIdentity(chartBytes(raw,YES));
   NSArray *parts=[identity[0] componentsSeparatedByString:@","];
   if(parts.count==2&&[parts[1]intValue]>0){
    tier=parts[0];level=parts[1];candidate=identity[1];
   }
  }
  [tiers addObject:tier];[levels addObject:level];
 }
 s->tiers=tiers;s->levels=levels;
 // An inferred ID is only a hint for verifiedFiles. All other assets must
 // still match before any archive ID is reused or treated as a duplicate.
 if(!s->archiveID.length&&candidate.length)s->archiveID=candidate;
}
static NSURL *archiveURL(NSString *name){
 NSDictionary *c=archiveCatalog();
 if(!c[@"files"][name]||!keyPath(name))return nil;
 NSMutableString *path=[NSMutableString new];
 const Byte *s=(const Byte*)name.UTF8String;
 for(;*s;s++){
  unsigned b=*s;
  if((b>='a'&&b<='z')||(b>='A'&&b<='Z')||(b>='0'&&b<='9')||b=='/'||b=='-'||b=='.'||b=='_'||b=='~')
   [path appendFormat:@"%c",b];
  else [path appendFormat:@"%%%02X",b];
 }
 return [NSURL URLWithString:[NSString stringWithFormat:@"https://raw.githubusercontent.com/EDTA-gif/dynamite-charts-repository/%@/Charts/%@",c[@"commit"],path]];
}
static NSString *libraryRoot(void){return [NSHomeDirectory() stringByAppendingPathComponent:@"Documents"];}
static NSArray *libraryRows(NSString *dir){
 NSString *file=[dir stringByAppendingPathComponent:@"__rena_index_2"];
 NSDictionary *attr=[[NSFileManager defaultManager]attributesOfItemAtPath:file error:0];
 if(![attr[@"NSFileType"]isEqualToString:@"NSFileTypeRegular"]||[attr[@"NSFileSize"]unsignedLongValue]>16000000||!under(dir,file))return nil;
 NSString *text=withoutBOM([NSString stringWithContentsOfFile:file encoding:4 error:0]);
 if(!text)return nil;
 NSArray *lines=[text componentsSeparatedByString:@"\n"];
 NSMutableArray *rows=[NSMutableArray new];NSMutableDictionary *row=nil;
 for(U i=0;i<lines.count;i++){
  NSString *l=lines[i];
  if([l hasSuffix:@"\r"])l=[l substringToIndex:l.length-1];
  if(!l.length)continue;
  if([l hasPrefix:@"B."]&&!row){row=[NSMutableDictionary new];row[@"B"]=safeLabel([l substringFromIndex:2]);}
  else if(row&&[l isEqualToString:@"E."]){
   if(rows.count>=10000)return nil;
   [rows addObject:row];row=nil;
  }else if(row&&l.length>1&&[l characterAtIndex:1]=='?'){
   NSString *key=[l substringToIndex:1];if(row[key])return nil;
   row[key]=[l substringFromIndex:2];
  }else if(trim(l).length)return nil;
 }
 return row?nil:rows;
}
static NSArray *rowFiles(NSDictionary *r){
 NSMutableArray *a=[NSMutableArray new];
 [a addObject:r[@"S"]?:@""];[a addObject:r[@"C"]?:@""];[a addObject:r[@"P"]?:@""];
 NSArray *maps=[r[@"M"]componentsSeparatedByString:@";"];
 for(U i=0;i<maps.count;i++)if([maps[i]length])[a addObject:maps[i]];
 return a;
}
static BOOL addGrades(DTImportSong *s,NSDictionary *row,NSArray *files){
 NSArray *h=[row[@"H"] componentsSeparatedByString:@";"];U j=3;
 for(U i=0;i<h.count;i++){
  if(![h[i] length])continue;
  NSArray *pair=[h[i] componentsSeparatedByString:@","];
  if(pair.count!=2||j>=files.count||![s add:keyPath(files[j++]) tier:pair[0] level:pair[1]])return NO;
 }
 return j==files.count&&j>3;
}
static BOOL validLibraryName(NSString *name,U slot){
 NSString *k=keyPath(name);if(!k||[k containsString:@"__rena_"])return NO;
 NSArray *parts=[k componentsSeparatedByString:@"/"];
 for(U i=0;i<parts.count;i++){
  NSString *v=parts[i];
  if([v hasPrefix:@"."]&&i+1<parts.count)return NO;
  for(U j=0;j<v.length;j++)if([v characterAtIndex:j]<32)return NO;
 }
 NSString *file=fileKey(k);
 if(slot==1)return [file hasSuffix:@".jpg"]||[file hasSuffix:@".jpeg"]||[file hasSuffix:@".png"];
 return [file hasSuffix:slot<3?@".mp3":@".xml"];
}
// A path is resolved relative to the selected root only. Neither the folder
// importer nor export will read score stores, preferences, links or devices.
static DTZipItem *localItem(NSString *dir,NSString *relative,U slot){
 if(!dir||!validLibraryName(relative,slot))return nil;
 NSString *file=dir;
 NSArray *parts=[[relative stringByReplacingOccurrencesOfString:@"\\" withString:@"/"] componentsSeparatedByString:@"/"];
 NSDictionary *attrs=nil;
 for(U j=0;j<parts.count;j++){
  if([parts[j]isEqualToString:@"."])continue;
  file=[file stringByAppendingPathComponent:parts[j]];
  attrs=[[NSFileManager defaultManager]attributesOfItemAtPath:file error:0];
  if(![attrs[@"NSFileType"]isEqualToString:j+1<parts.count?@"NSFileTypeDirectory":@"NSFileTypeRegular"])return nil;
 }
 U size=[attrs[@"NSFileSize"]unsignedLongValue];
 if(!size||size>63000000||!under(dir,file))return nil;
 DTZipItem *item=[DTZipItem new];item->disk=file;item->original=relative;item->part.size=(DWord)size;return item;
}
static BOOL appendLibraryRow(DTArchive *pack,NSDictionary *row){
 NSArray *f=rowFiles(row);
 DTImportSong *song=[DTImportSong new];
 song->archiveID=safeLabel(row[@"B"]);song->title=safeLabel(row[@"N"]);
 song->information=chartInfo(row[@"I"]);
 if(!song->information)return NO;
 song->artist=safeLabel(row[@"W"]);song->charter=safeLabel(row[@"U"]);
 if(!song->archiveID.length||!song->title.length||!addGrades(song,row,f))return NO;
 for(U i=0;i<f.count;i++){
  NSString *p=f[i],*key=keyPath(p);
  if(!p.length&&i<3)continue;
  if(!validLibraryName(p,i))return NO;
  DTZipItem *item=pack->items[key];
  if(item&&![item->original isEqualToString:p])return NO;
  if(!item&&pack->diskRoot){
   item=localItem(pack->diskRoot,p,i);
   if(item)pack->items[key]=item;
  }
  if(!item){if(i>=3||pack->fromStore)return NO;continue;}
  if(i==0)song->music=key;
  if(i==1)song->cover=key;
  if(i==2)song->preview=key;
 }
 return [pack accept:song];
}
// Large ZIPs use a closed allowlist. Only the names, sizes and hashes in
// the built-in catalog can become library entries. Never import a ZIP's
// index or scores. The open descriptor survives removal of the picker copy.
static BOOL loadRepository(DTArchive *pack,NSString *path,U length){
 if(path)pack->repo=[NSFileHandle fileHandleForReadingAtPath:path];
 if(!pack->repo)return [pack fail:@"Download the ZIP in Files and try again."];
 int fd=pack->repo.fileDescriptor;
 NSMutableData *tail=[NSMutableData dataWithLength:65557];
 RepoDirectory d;
 NSString *limit=@"Over 160 MB, select one complete EDTA-gif repository ZIP matching the EZ catalog. For other large libraries, copy the extracted folder into EZ’s Documents and tap Scan & Fix.";
 if(!repoDirectory(&d,length,repoReadAt,&fd,tail.mutableBytes)||d.count<6667)return [pack fail:limit];
 NSMutableData *directory=[NSMutableData dataWithLength:d.bytes];
 if(!repoReadAt(&fd,d.start,directory.mutableBytes,d.bytes))return [pack fail:@"Could not read the ZIP directory."];
 pack->raw=directory;pack->repoEnd=d.start;
 NSDictionary *files=archiveCatalog()[@"files"];
 NSArray *names=files.allKeys,*rows=archiveCatalog()[@"songs"];
 if(names.count!=6666||rows.count!=1510)return [pack fail:@"The EZ catalog is unavailable."];
 NSMutableDictionary *lookup=[NSMutableDictionary new];
 for(U i=0;i<names.count;i++)@autoreleasepool{
  NSString *k=keyPath(names[i]);
  if(!k||lookup[k])return [pack fail:@"Ambiguous EZ catalog path."];
  lookup[k]=names[i];
 }
 NSString *base=nil;
 RepoDirectory cursor=d;
 while(cursor.count)@autoreleasepool{
  RepoFile z;
  if(!repoNext(&cursor,directory.bytes,&z))return [pack fail:limit];
  if(z.part.name[z.part.nameLen-1]=='/')continue;
  NSString *s=[[NSString alloc]initWithData:[NSData dataWithBytes:z.part.name length:z.part.nameLen] encoding:4];
  NSString *key=keyPath(s);
  if(!key)return [pack fail:limit];
  if(![[key lastPathComponent]isEqualToString:@"__rena_index_2"])continue;
  if(base||!z.part.size||z.part.size>16000000)return [pack fail:limit];
  base=[key substringToIndex:key.length-[(NSString*)@"__rena_index_2" length]];
 }
 if(!base)return [pack fail:limit];
 while(d.count)@autoreleasepool{
  RepoFile z;
  if(!repoNext(&d,directory.bytes,&z))return [pack fail:limit];
  if(z.part.name[z.part.nameLen-1]=='/')continue;
  NSString *s=[[NSString alloc]initWithData:[NSData dataWithBytes:z.part.name length:z.part.nameLen] encoding:4];
  NSString *key=keyPath(s);
  if(base.length&&![key hasPrefix:base])continue;
  NSString *k=[key substringFromIndex:base.length],*name=lookup[k];
  if(!name)continue;
  if(pack->items[k]||[files[name][0]unsignedLongValue]!=z.part.size||!z.part.packed)return [pack fail:limit];
  DTZipItem *item=[DTZipItem new];item->part=z.part;item->repoOffset=z.offset;item->repoFlags=z.flags;
  item->original=name;pack->items[k]=item;
 }
 if(pack->items.count!=names.count)return [pack fail:limit];
 pack->fromStore=YES;
 for(U i=0;i<rows.count;i++)@autoreleasepool{
  if(!appendLibraryRow(pack,rows[i]))return [pack fail:@"The repository does not match this catalog."];
 }
 return YES;
}
// A full original index often accompanies just a few copied folders. Do
// not import absent rows or invent placeholders for songs that aren't here.
static NSDictionary *directoryNames(NSArray *names){
 NSMutableDictionary *found=[NSMutableDictionary new];
 for(U i=0;i<names.count;i++){NSString *k=keyPath(names[i]);if(k)found[k]=@YES;}
 return found;
}
// An original server ID is retained only after checking every referenced
// file against the pinned Git blobs. Everything else uses normal validation.
static NSArray *verifiedFiles(DTImportSong *s){
 NSDictionary *row=officialRow(s->archiveID);
 if(!row||!s->music||!s->cover||!s->preview)return nil;
 NSArray *f=rowFiles(row);if(f.count!=3+s->maps.count)return nil;
 NSMutableArray *out=[NSMutableArray new];
 for(U i=0;i<f.count;i++){
  NSString *key=i==0?s->music:i==1?s->cover:i==2?s->preview:s->maps[i-3];
  if(![key hasSuffix:@".rnx"])return nil;
  NSData *d=[s->source rawAsset:key limit:63000000];
  if(!validDownload(d,f[i]))return nil;
  [out addObject:d];
 }
 return out;
}
static NSString *indexLine(NSString *uid,DTImportSong *song,NSArray *paths){
 NSMutableString *grades=[NSMutableString new],*xml=[NSMutableString new];
 for(U i=0;i<song->maps.count;i++){
  [grades appendFormat:@"%@,%@;",song->tiers[i],song->levels[i]];
  [xml appendFormat:@"%@;",paths[3+i]];
 }
 return [NSString stringWithFormat:@"B.%@\nN?%@\nS?%@\nC?%@\nP?%@\nU?%@\nW?%@\nI?%@\nH?%@\nM?%@\nE.\n\n",
   uid,song->title,paths[0],paths[1],paths[2],song->charter?:@"",song->artist?:@"",song->information?:@"",grades,xml];
}
static NSString *transferPath(NSString *folder,U slot,NSString *old){
 NSString *name=slot==0?@"music.mp3":slot==1?([[fileKey([old lowercaseString])lowercaseString]hasSuffix:@".png"]?@"cover.png":@"cover.jpg"):slot==2?@"preview.mp3":[NSString stringWithFormat:@"chart-%lu.xml",slot-3];
 if([[old lowercaseString]hasSuffix:@".rnx"])name=[name stringByAppendingString:@".rnx"];
 return [folder stringByAppendingPathComponent:name];
}
// Stream each batch to private temporary storage. Leave room for the
// central directory and the regenerated unranked index in each part.
@interface DTExport:NSObject {
@public NSString *scratch,*error;
 NSArray *rows;
 NSMutableArray *urls;
 U cursor;
 NSFileHandle *handle;
 NSMutableData *central;
 NSMutableString *index;
 DWord pos,entries,partSongs;
}
@end
@implementation DTExport
-(BOOL)fail:(NSString*)why {if(!error)error=why;return NO;}
-(BOOL)start:(NSArray*)selected {
 if(!selected.count)return [self fail:@"Select at least one song."];
 NSString *dir=[NSTemporaryDirectory() stringByAppendingPathComponent:[@".export-"stringByAppendingString:[[NSUUID UUID]UUIDString]]];
 if(!folderAt(dir))return [self fail:@"Cannot create export folder."];
 scratch=dir;rows=selected;urls=[NSMutableArray new];return YES;
}
-(void)clean {
 [handle closeAndReturnError:0];handle=nil;
 if(scratch&&under(NSTemporaryDirectory(),scratch)&&[[scratch lastPathComponent]hasPrefix:@".export-"])
  [[NSFileManager defaultManager]removeItemAtPath:scratch error:0];
 scratch=nil;
}
-(void)dealloc {[self clean];}
-(BOOL)beginFile {
 NSString *path=[scratch stringByAppendingPathComponent:[NSString stringWithFormat:@"Dynamite-Charts-%03lu.zip",urls.count+1]];
 if(![[NSFileManager defaultManager]createFileAtPath:path contents:nil attributes:nil]||
    !(handle=[NSFileHandle fileHandleForWritingAtPath:path]))return [self fail:@"Cannot create ZIP. Check storage."];
 [urls addObject:[NSURL fileURLWithPath:path]];
 pos=entries=partSongs=0;central=[NSMutableData new];index=[NSMutableString new];return YES;
}
-(BOOL)entry:(NSString*)name bytes:(NSData*)d {
 NSData *path=[name dataUsingEncoding:4];Byte header[30],record[46];
 if(!d.length||d.length>63000000||!zipHeaders(header,record,pos,(DWord)d.length,(DWord)path.length,(DWord)crc32(0,d.bytes,(unsigned)d.length)))
  return [self fail:@"An exported file is too large or unreadable."];
 if(![handle writeData:[NSData dataWithBytes:header length:30] error:0]||
    ![handle writeData:path error:0]||![handle writeData:d error:0])return [self fail:@"Could not write ZIP. Check available storage."];
 pos+=30+path.length+d.length;entries++;
 [central appendData:[NSData dataWithBytes:record length:46]];[central appendData:path];
 return YES;
}
-(BOOL)finishFile {
 if(!handle)return YES;
 Byte last[22];
 if(![self entry:@"__rena_index_2" bytes:[index dataUsingEncoding:4]]||
   !zipFooter(last,entries,pos,(DWord)central.length)||![handle writeData:central error:0]||
   ![handle writeData:[NSData dataWithBytes:last length:22] error:0]||![handle closeAndReturnError:0])
  return [self fail:@"Cannot finish ZIP. Check available storage."];
 handle=nil;return YES;
}
-(BOOL)step {
 if(cursor>=rows.count)return [self finishFile];
 NSDictionary *r=rows[cursor];NSArray *f=rowFiles(r);
 DTImportSong *s=[DTImportSong new];s->title=safeLabel(r[@"N"]);s->artist=safeLabel(r[@"W"]);s->charter=safeLabel(r[@"U"]);
 s->information=chartInfo(r[@"I"]);
 if(!s->information)return [self fail:@"Check the I? chart information before exporting."];
 NSString *uid=safeLabel(r[@"B"]),*root=libraryRoot();
 if(!uid.length||!s->title.length||!addGrades(s,r,f))return [self fail:@"Check the song index. A selected entry is incomplete."];
 NSMutableArray *items=[NSMutableArray new],*out=[NSMutableArray new];U size=0;
 for(U i=0;i<f.count;i++){
  DTZipItem *v=localItem(root,f[i],i);
  if(!v&&i==2&&![(NSString*)f[i] length])v=items[0];
  if(!v)return [self fail:[NSString stringWithFormat:@"Missing or unsupported file in %@. Check the library before exporting.",s->title]];
  [items addObject:v];size+=v->part.size;
  [out addObject:transferPath([NSString stringWithFormat:@"%04lu",cursor+1],i,v->original)];
 }
 if(size>152000000)return [self fail:@"This song exceeds the ZIP import limit."];
 if(handle&&(partSongs>=100||entries+f.count>=2048||pos+size>152000000)&&![self finishFile])return NO;
 if(!handle&&![self beginFile])return NO;
 for(U j=0;j<f.count;j++)@autoreleasepool{
  DTZipItem *v=items[j];
  NSData *data=under(root,v->disk)?[NSData dataWithContentsOfFile:v->disk options:1 error:0]:nil;
  if(data.length!=v->part.size||![self entry:out[j] bytes:data])return [self fail:@"The song changed during export."];
 }
 [index appendString:indexLine(uid,s,out)];cursor++;partSongs++;
 return cursor<rows.count||[self finishFile];
}
@end
