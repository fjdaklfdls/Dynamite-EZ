#import "zipread.h"
#include "repozip.h"
extern long pread(int,void*,U,long long);
static int repoReadAt(void *ctx,ROffset offset,Byte *dst,DWord count){
 int fd=*(int*)ctx;
 while(count){
  long got=pread(fd,dst,count,(long long)offset);
  if(got<=0||got>count)return 0;
  count-=(DWord)got;offset+=got;dst+=got;
 }
 return 1;
}
// All external filenames are lookup keys inside the archive. The installer
// only writes generated filenames and IDs, never paths from a manifest.
static NSString *strValue(id value){
 if([value isKindOfClass:[NSNumber class]])return [value stringValue];
 return [value isKindOfClass:[NSString class]]?value:@"";
}
static NSString *trim(NSString *s){return [s stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];}
static NSString *withoutBOM(NSString *s){return s.length&&[s characterAtIndex:0]==0xfeff?[s substringFromIndex:1]:s;}
static NSString *indexLineText(NSString *line){
 // The separator is part of the file format. Spaces after it are data.
 if([line hasSuffix:@"\r"])line=[line substringToIndex:line.length-1];
 if([line hasPrefix:@"M?"]||[line hasPrefix:@"S?"]||[line hasPrefix:@"C?"]||[line hasPrefix:@"P?"])return line;
 return trim(line);
}
static NSString *safeLabel(id value){
 NSString *s=trim(strValue(value));
 if(s.length>300)return @"";
 for(U i=0;i<s.length;i++){
  unsigned n=[s characterAtIndex:i];
  if(n<32||n==127||n==0x2028||n==0x2029)return @"";
 }
 return s;
}
// Chart notes may be longer than display labels. Keep a single index field
// and reject control characters instead of creating another record or tag.
static NSString *chartInfo(NSString *value){
 if(!value.length)return @"";
 if(value.length>4096)return nil;
 for(U i=0;i<value.length;i++){
  unsigned c=[value characterAtIndex:i];
  if(c<32||c==127||c==0x2028||c==0x2029)return nil;
 }
 return value;
}
static NSString *keyPath(NSString *input){
 NSString *s=[[input stringByReplacingOccurrencesOfString:@"\\" withString:@"/"] precomposedStringWithCanonicalMapping];
 while([s hasPrefix:@"./"])s=[s substringFromIndex:2];
 if(!s.length||s.length>1024||[s hasPrefix:@"/"]||
    (s.length>=3&&[s characterAtIndex:1]==':'&&[s characterAtIndex:2]=='/'))return nil;
 NSArray *parts=[s componentsSeparatedByString:@"/"];
 for(U i=0;i<parts.count;i++){
  NSString *p=parts[i];if(!p.length||[p isEqualToString:@"."]||[p isEqualToString:@".."])return nil;
 }
 return [s lowercaseString];
}
static NSString *fileKey(NSString *path){return [path hasSuffix:@".rnx"]?[path stringByDeletingPathExtension]:path;}
static BOOL mediaFolder(NSString *folder){
 NSString *name=[folder lastPathComponent];
 return [@[@"audio",@"music",@"art",@"assets",@"covers",@"images",@"maps",@"charts",@"map",@"chart",@"xml"] containsObject:name];
}
// Accept compact difficulty filenames such as G15.xml and [M12] Title.xml.
static NSString *shortGrade(NSString *stem){
 NSString *s=[stem uppercaseString];
 if([s hasPrefix:@"["]&&[s containsString:@"]"])s=[[[s componentsSeparatedByString:@"]"] objectAtIndexedSubscript:0] substringFromIndex:1];
 if(s.length<2||s.length>4)return nil;
 for(U j=1;j<s.length;j++)if([s characterAtIndex:j]<'0'||[s characterAtIndex:j]>'9')return nil;
 return s;
}
static NSString *hashID(NSData *d){
 Byte digest[32];CC_SHA256(d.bytes,(unsigned)d.length,digest);
 NSMutableString *s=[NSMutableString new];for(int i=0;i<12;i++)[s appendFormat:@"%02x",(unsigned)digest[i]];return s;
}
static NSString *tierFrom(NSString *s){
 NSArray *names=@[@"CASUAL",@"NORMAL",@"HARD",@"MEGA",@"GIGA",@"TERA"];
 NSString *u=[s uppercaseString];
 NSString *shortName=shortGrade(u);
 if(shortName)u=[shortName substringToIndex:1];
 for(U i=0;i<names.count;i++){
  NSString *name=names[i];
  if([u containsString:name]||[u isEqualToString:[name substringToIndex:1]]||
     [u hasSuffix:[@"_" stringByAppendingString:[name substringToIndex:1]]])return name;
 }
 return nil;
}
static NSString *levelDigits(NSString *s){
 U i=0;while(i<s.length&&([s characterAtIndex:i]<'0'||[s characterAtIndex:i]>'9'))i++;
 U start=i;
 while(i<s.length&&[s characterAtIndex:i]>='0'&&[s characterAtIndex:i]<='9')i++;
 return i>start&&i-start<=3?[[s substringToIndex:i] substringFromIndex:start]:@"";
}
@interface DTZipItem:NSObject {
@public ZipPart part;
 ROffset repoOffset;
 DWord repoFlags;
 NSString *original,*disk;
 NSData *download;
}
@end
@implementation DTZipItem
@end
@class DTArchive;
static BOOL loadRepository(DTArchive*,NSString*,U);
typedef struct { U files,expanded,archives,compressed; } DTZipBudget;
@interface DTImportSong:NSObject {
@public NSString *title,*artist,*charter,*music,*cover,*preview,*archiveID,*information;
 __weak DTArchive *source;
 NSMutableArray *maps,*tiers,*levels;
}
@end
@implementation DTImportSong
-(id)init {
 self=[super init];if(self){maps=[NSMutableArray new];tiers=[NSMutableArray new];levels=[NSMutableArray new];}
 return self;
}
-(BOOL)add:(NSString*)path tier:(NSString*)name level:(NSString*)value {
 NSString *kind=[safeLabel(name) uppercaseString],*level=safeLabel(value);
 if(!path||!kind.length||kind.length>28||level.length>16||maps.count>=32||
    [kind containsString:@","]||[kind containsString:@";"]||[level containsString:@","]||[level containsString:@";"]||
    ![fileKey(path) hasSuffix:@".xml"]||[maps containsObject:path])return NO;
 [maps addObject:path];[tiers addObject:kind];[levels addObject:level.length?level:@"-1"];return YES;
}
@end
@interface DTArchive:NSObject {
@public NSData *raw;
 NSMutableDictionary *items,*mediaByFolder;
 NSMutableArray *songs,*children;
 NSMutableDictionary *repairs;
 NSData *scanIndex;
 BOOL allowPlaceholders,skipIncomplete;
 BOOL migrating,fromStore;
 NSFileHandle *repo;
 ROffset repoEnd;
 NSMutableArray *captured;
 NSString *error,*zipName,*diskRoot;
 U missingCovers,missingAudio,incomplete,ignored;
 NSString *firstIssue;
}
@end
static BOOL under(NSString *folder,NSString *s);
@implementation DTArchive
-(id)init {
 self=[super init];
 if(self){items=[NSMutableDictionary new];songs=[NSMutableArray new];children=[NSMutableArray new];}
 return self;
}
-(BOOL)fail:(NSString*)why {if(!error)error=why;return NO;}
-(void)skip:(NSString*)name reason:(NSString*)reason {
 ignored++;
 if(!firstIssue)firstIssue=[NSString stringWithFormat:@"%@ — %@",name.length?name:@"Files",reason?:@"Unrecognized chart"];
}
-(NSData*)rawAsset:(NSString*)key limit:(U)limit {
 if(!key)return nil;
 DTZipItem *item=items[key];if(!item||!item->part.size||item->part.size>limit)return nil;
 NSData *bytes;
 if(item->download)return item->download.length==item->part.size?item->download:nil;
 if(item->disk){
  if(!diskRoot||!under(diskRoot,item->disk))return nil;
  bytes=[NSData dataWithContentsOfFile:item->disk options:1 error:0];
  if(bytes.length!=item->part.size)return nil;
 }else{
  NSMutableData *out=[NSMutableData dataWithLength:item->part.size];
  ZipPart part=item->part;
  __attribute__((objc_precise_lifetime)) NSMutableData *input=nil;
  if(repo){
   int fd=repo.fileDescriptor;
   input=[NSMutableData dataWithLength:part.packed];
   if(!repoReadFile((RepoFile){part,item->repoOffset,item->repoFlags},repoEnd,repoReadAt,&fd,input.mutableBytes))return nil;
   part.payload=input.bytes;
  }
  if(!unpackPart(part,[out mutableBytes]))return nil;
  bytes=out;
 }
 return bytes;
}
-(NSData*)read:(NSString*)key limit:(U)limit {
 NSData *bytes=[self rawAsset:key limit:limit];
 return [key hasSuffix:@".rnx"]?chartBytes(bytes,NO):bytes;
}
-(NSString*)exact:(NSString*)file in:(NSString*)folder {
 NSString *rel=keyPath(file);if(!rel)return nil;
 NSString *path=folder.length?[folder stringByAppendingPathComponent:rel]:rel;
 if(items[path])return path;
 NSString *wrapped=[path stringByAppendingString:@".rnx"];
 if(items[wrapped])return wrapped;
 if([rel containsString:@"/"])return nil;
 // A bare name can point to one unambiguous file in a media subdirectory.
 NSString *match=nil;NSArray *keys=mediaByFolder[folder];
 for(U i=0;i<keys.count;i++){
  NSString *key=keys[i],*dir=[key stringByDeletingLastPathComponent];
  if(![[fileKey(key) lastPathComponent] isEqualToString:rel]||!mediaFolder(dir)||
     ![[dir stringByDeletingLastPathComponent] isEqualToString:folder])continue;
  if(match)return nil;
  match=key;
 }
 return match;
}
-(NSString*)find:(id)file in:(NSString*)folder {
 NSString *rawName=strValue(file),*clean=trim(rawName);
 NSString *hit=[self exact:rawName in:folder];
 return hit||[clean isEqualToString:rawName]?hit:[self exact:clean in:folder];
}
-(NSArray*)in:(NSString*)folder suffix:(NSString*)suffix {
 NSMutableArray *found=[NSMutableArray new];NSArray *keys=mediaByFolder[folder];
 for(U i=0;i<keys.count;i++){
  NSString *s=keys[i];
  if(![fileKey(s) hasSuffix:suffix])continue;
  NSString *dir=[s stringByDeletingLastPathComponent];
  if([dir isEqualToString:folder]||(mediaFolder(dir)&&[[dir stringByDeletingLastPathComponent] isEqualToString:folder]))[found addObject:s];
 }
 return [found sortedArrayUsingSelector:@selector(localizedStandardCompare:)];
}
-(BOOL)accept:(DTImportSong*)song {
 if(!song->title.length)return [self fail:@"Give the song a title in info.json or the folder name."];
 NSString *issue=nil;
 if(!song->maps.count)issue=@"Include a playable CMap XML chart.";
 else if(song->music&&![fileKey(song->music) hasSuffix:@".mp3"])issue=@"Use an MP3 for the song.";
 else if(song->preview&&![fileKey(song->preview) hasSuffix:@".mp3"])issue=@"Use an MP3 for the preview or omit it.";
 if(issue)return [self fail:[NSString stringWithFormat:@"%@\n%@",song->title,issue]];
 if(songs.count>=100&&!diskRoot&&!repo)return [self fail:@"Import up to 100 songs per ZIP."];
 if(!song->cover)missingCovers++;
 if(!song->music)missingAudio++;
 if(!song->cover||!song->music)incomplete++;
 song->source=self;[songs addObject:song];return YES;
}
-(BOOL)merge:(DTArchive*)child {
 if(songs.count+child->songs.count>100&&!diskRoot)return [self fail:@"Import up to 100 songs at once."];
 ignored+=child->ignored;if(!firstIssue)firstIssue=child->firstIssue;
 [children addObject:child];
 for(U i=0;i<child->songs.count;i++)[songs addObject:child->songs[i]];
 missingCovers+=child->missingCovers;missingAudio+=child->missingAudio;incomplete+=child->incomplete;
 return YES;
}
-(BOOL)index:(NSString*)index {
 NSData *bytes=[self read:index limit:4000000];NSString *text=bytes?[[NSString alloc]initWithData:bytes encoding:4]:nil;
 NSString *folder=[index stringByDeletingLastPathComponent];
 NSArray *lines=[withoutBOM(text) componentsSeparatedByString:@"\n"];
 NSMutableDictionary *row=nil;U start=songs.count;
 for(U i=0;i<lines.count;i++){
  NSString *s=indexLineText(lines[i]);if(!s.length)continue;
  if([s hasPrefix:@"B."]&&!row){row=[NSMutableDictionary new];row[@"id"]=[s substringFromIndex:2];continue;}
  if(!row)return NO;
  if([s isEqualToString:@"E."]){
   NSArray *levels=[row[@"H"] componentsSeparatedByString:@";"],*maps=[row[@"M"] componentsSeparatedByString:@";"];
   BOOL included=NO;
   for(U j=0;j<maps.count;j++)if([maps[j] length]&&[self find:maps[j] in:folder]){included=YES;break;}
   if(!included&&maps.count){row=nil;continue;}
   DTImportSong *a=[DTImportSong new];a->title=safeLabel(row[@"N"]);a->artist=safeLabel(row[@"W"]);a->charter=safeLabel(row[@"U"]);
   a->archiveID=safeLabel(row[@"id"]);
   a->information=chartInfo(row[@"I"]);
   if(!a->information)return [self fail:@"Invalid chart information. Check the I? line in the song index."];
   a->music=[self find:row[@"S"] in:folder];a->preview=[self find:row[@"P"] in:folder];a->cover=[self find:row[@"C"] in:folder];
   U m=0;
   for(U j=0;j<levels.count;j++){
    if(![levels[j] length])continue;
    NSArray *pair=[levels[j] componentsSeparatedByString:@","];
    if(pair.count!=2||m>=maps.count||![a add:[self find:maps[m++] in:folder] tier:pair[0] level:pair[1]])return NO;
   }
   for(;m<maps.count;m++)if([maps[m] length])return NO;
   if(![self accept:a])return NO;row=nil;
  }else if(s.length>=2&&[s characterAtIndex:1]=='?')row[[s substringToIndex:1]]=[s substringFromIndex:2];
  else return NO;
 }
 return !row&&songs.count>start;
}
-(BOOL)folder:(NSString*)folder manifest:(NSString*)manifest {
 NSDictionary *info=nil;
 if(manifest){
  NSData *json=[self read:manifest limit:512000];
  if(json)info=[NSJSONSerialization JSONObjectWithData:json options:0 error:0];
  if(![info isKindOfClass:[NSDictionary class]])return [self fail:@"Could not read info.json. Check the ZIP and its text encoding."];
 }
 NSArray *maps=[self in:folder suffix:@".xml"],*mp3=[self in:folder suffix:@".mp3"];
 NSString *name=folder.length?[folder lastPathComponent]:zipName;
 // Keep capitalization for titles inferred from folders. Lookup keys are
 // normalized independently so case differences in manifests still work.
 if(folder.length){
  DTZipItem *example=manifest?items[manifest]:(maps.count?items[maps[0]]:nil);
  if(example){
   NSString *dir=[example->original stringByDeletingLastPathComponent];
   if(![keyPath(dir) isEqualToString:folder])dir=[dir stringByDeletingLastPathComponent];
   if([keyPath(dir) isEqualToString:folder])name=[dir lastPathComponent];
  }
 }
 NSString *tag=@"";
 if([name hasPrefix:@"["]&&[name containsString:@"]"]){
  tag=[[name componentsSeparatedByString:@"]"][0] substringFromIndex:1];
  name=trim([name substringFromIndex:tag.length+2]);
  tag=[tag uppercaseString];
 }
 NSArray *nameParts=[name componentsSeparatedByString:@" - "];
 DTImportSong *a=[DTImportSong new];
 a->title=safeLabel(info[@"musicName"]?:info[@"title"]?:info[@"name"]?:nameParts[0]);
 a->artist=safeLabel(info[@"musicComposer"]?:info[@"composer"]?:info[@"artist"]?:(nameParts.count>1?nameParts[1]:@""));
 a->charter=safeLabel(info[@"noterName"]?:info[@"charter"]?:info[@"noter"]);
 id sound=info[@"musicFile"]?:info[@"music"]?:info[@"audio"];
 id picture=info[@"cover"]?:info[@"coverFile"]?:info[@"image"];
 a->music=[self find:sound in:folder];a->cover=[self find:picture in:folder];
 a->preview=[self find:info[@"previewFile"]?:info[@"preview"] in:folder];
 if(!strValue(sound).length){
  a->music=[self find:@"music.mp3" in:folder];
  for(U j=0;j<mp3.count;j++){
   NSString *f=mp3[j];
   if([[f lastPathComponent] containsString:@"preview"]){if(!a->preview)a->preview=f;continue;}
   if([[fileKey(a->music) lastPathComponent] isEqualToString:@"music.mp3"])continue;
   if([a->preview isEqualToString:f])continue;
   if(a->music)return [self fail:@"Multiple MP3 files. Specify musicFile in info.json."];
   a->music=f;
  }
 }
 if(!strValue(picture).length){
  NSArray *ext=@[@".png",@".jpg",@".jpeg"];
  for(U i=0;i<ext.count;i++){
   NSArray *images=[self in:folder suffix:ext[i]];
   for(U j=0;j<images.count;j++){
    NSString *s=images[j];
    if(!a->cover||[[s lastPathComponent] hasPrefix:@"cover."])a->cover=s;
   }
  }
 }
 id d=info[@"difficulties"]?:info[@"charts"];
 BOOL dict=[d isKindOfClass:[NSDictionary class]],array=[d isKindOfClass:[NSArray class]];
 if(d&&!array&&!dict)return NO;
 if((dict||array)&&[d count]){
  if([d count]>32)return NO;
  NSArray *keys=dict?[[d allKeys] sortedArrayUsingSelector:@selector(localizedStandardCompare:)]:d;
  // Keep the usual tier order even if JSON keys were shuffled.
  for(int pass=0;pass<=6;pass++)for(U j=0;j<keys.count;j++){
   id spec=dict?d[keys[j]]:keys[j];
   NSDictionary *obj=[spec isKindOfClass:[NSDictionary class]]?spec:nil;
   NSString *tier=[safeLabel(dict?keys[j]:obj[@"difficulty"]?:obj[@"name"]?:obj[@"type"]) uppercaseString];
   if(!tier.length)return NO;
   if((tierFor(tier)?:7)!=pass+1)continue;
   NSString *lv=strValue(obj?obj[@"level"]?:obj[@"rating"]:spec);
   id explicit=obj[@"file"]?:obj[@"path"]?:obj[@"map"]?:obj[@"mapFile"];
   NSString *path=[self find:explicit in:folder];
   if(!explicit){
    path=[self find:[tier stringByAppendingString:@".xml"] in:folder];
    if(!path&&maps.count==1&&keys.count==1)path=maps[0];
    if(!path)for(U k=0;k<maps.count;k++){
     NSString *stem=[[fileKey(maps[k]) lastPathComponent] stringByDeletingPathExtension];
     if([tierFrom(stem) isEqualToString:tier]){if(path)return NO;path=maps[k];}
    }
   }
   if(!path)return [self fail:[NSString stringWithFormat:@"%@\nCheck the %@ XML filename in info.json.",a->title,tier]];
   if(![a add:path tier:tier level:lv])return NO;
  }
 }else{
  for(U j=0;j<maps.count;j++){
   NSString *stem=[[fileKey(maps[j]) lastPathComponent] stringByDeletingPathExtension];
   NSString *tier=tierFrom(stem);
   NSString *hint=[stem uppercaseString];
   if(!tier&&maps.count==1&&tag.length)tier=tierFrom([tag substringToIndex:1]);
   NSString *lv=maps.count==1?levelDigits(tag):@"";
   if(!lv.length&&shortGrade(stem))lv=levelDigits(shortGrade(stem));
   if(!lv.length&&tier&&[hint containsString:tier]){
    NSArray *parts=[hint componentsSeparatedByString:tier];lv=levelDigits(parts[parts.count-1]);
   }
   if(![a add:maps[j] tier:tier?:@"CUSTOM" level:lv])return NO;
  }
 }
 return [self accept:a];
}
// A known media basename outranks the one-track folder fallback. Check it
// both when routing a pack and when deciding whether to strip the suffix.
-(NSString*)sharedBase:(NSString*)stem in:(NSString*)folder {
 NSArray *bits=[stem componentsSeparatedByString:@"_"];
 if(bits.count<2)return nil;
 NSString *suffix=bits[bits.count-1];
 if(!tierFrom(suffix)||[self find:[stem stringByAppendingString:@".mp3"] in:folder])return nil;
 NSString *base=[stem substringToIndex:stem.length-suffix.length-1];
 if(!base.length)return nil;
 NSArray *exts=@[@".mp3",@".png",@".jpg",@".jpeg"];
 for(U i=0;i<exts.count;i++)if([self find:[base stringByAppendingString:exts[i]] in:folder])return base;
 return nil;
}
// Flat packs use one basename per song. Tier-only names such as GIGA.xml
// still belong to a single folder-based chart unless the media match.
-(BOOL)loose:(NSString*)folder {
 NSArray *maps=[self in:folder suffix:@".xml"],*audio=[self in:folder suffix:@".mp3"];
 BOOL paired=NO,grades=YES;
 for(U i=0;i<maps.count;i++){
  NSString *stem=[[fileKey(maps[i]) lastPathComponent] stringByDeletingPathExtension];
  if(!tierFrom(stem))grades=NO;
  if([self sharedBase:stem in:folder]){paired=YES;break;}
  NSArray *exts=@[@".mp3",@".png",@".jpg",@".jpeg"];
  for(U j=0;j<exts.count;j++){
   if([self find:[stem stringByAppendingString:exts[j]] in:folder]){paired=YES;break;}
  }
  if(paired)break;
 }
 U tracks=0;
 for(U i=0;i<audio.count;i++)if(![[audio[i] lastPathComponent] containsString:@"preview"])tracks++;
 if(!paired&&((grades&&(folder.length||!diskRoot))||((maps.count==1||tracks==1)&&!diskRoot.length)))
  return [self folder:folder manifest:nil];
 if(!paired&&tracks==1&&folder.length)return [self folder:folder manifest:nil];
 NSMutableDictionary *group=[NSMutableDictionary new];
 for(U i=0;i<maps.count;i++){
  DTZipItem *file=items[maps[i]];
  NSString *stem=[[fileKey(maps[i]) lastPathComponent] stringByDeletingPathExtension];
  NSString *original=[file->original lastPathComponent];
  if([[original lowercaseString] hasSuffix:@".rnx"])original=[original stringByDeletingPathExtension];
  original=[original stringByDeletingPathExtension];
  NSString *base=stem,*tier=nil,*level=@"";
  NSArray *bits=[stem componentsSeparatedByString:@"_"];
  NSString *suffix=bits[bits.count-1];
  NSString *shorter=[self sharedBase:stem in:folder];
  if(shorter){
    base=shorter;tier=tierFrom(suffix);level=levelDigits(suffix);
    NSArray *parts=[original componentsSeparatedByString:@"_"];
    original=[original substringToIndex:original.length-[parts[parts.count-1] length]-1];
  }
  DTImportSong *a=group[base];
  if(!a){
   a=[DTImportSong new];group[base]=a;
   a->title=safeLabel(original);
   a->music=[self find:[base stringByAppendingString:@".mp3"] in:folder];
   a->preview=[self find:[base stringByAppendingString:@"_preview.mp3"] in:folder];
   a->cover=[self find:[base stringByAppendingString:@".png"] in:folder]?:
            [self find:[base stringByAppendingString:@".jpg"] in:folder]?:
            [self find:[base stringByAppendingString:@".jpeg"] in:folder];
   if(maps.count==1&&!a->cover)a->cover=[self find:@"cover.png" in:folder]?:[self find:@"cover.jpg" in:folder];
   if(maps.count==1&&!a->music)a->music=[self find:@"music.mp3" in:folder];
  }
  if(!tier&&shortGrade(stem)){tier=tierFrom(stem);level=levelDigits(shortGrade(stem));}
  if(![a add:maps[i] tier:tier?:@"CUSTOM" level:level])return [self fail:@"Check the XML filenames in the pack."];
 }
 NSArray *keys=[[group allKeys] sortedArrayUsingSelector:@selector(localizedStandardCompare:)];
 for(U i=0;i<keys.count;i++)if(![self accept:group[keys[i]]])return NO;
 return YES;
}
-(BOOL)open:(NSString*)path {
 DTZipBudget limits={0};return [self openPath:path budget:&limits];
}
// Retain the mapped files (or an open descriptor for a repository ZIP)
// before returning from the picker. Parsing happens on a serial queue.
-(BOOL)captureURLs:(NSArray*)urls {
 DTZipBudget limits={0};
 if(!urls.count||urls.count>100)return [self fail:@"Select between 1 and 100 ZIP files."];
 if(urls.count==1){
  NSString *path=[urls[0] path];
  NSDictionary *attrs=[[NSFileManager defaultManager]attributesOfItemAtPath:path error:0];
  U size=[attrs[@"NSFileSize"] unsignedLongValue];
  if(size>160000000){
   if(![attrs[@"NSFileType"]isEqualToString:@"NSFileTypeRegular"])return [self fail:@"Select a local ZIP file."];
   repo=[NSFileHandle fileHandleForReadingAtPath:path];repoEnd=size;
   if(!repo)return [self fail:@"Download the ZIP in Files and try again."];
   return YES;
  }
 }
 captured=[NSMutableArray new];
 for(U i=0;i<urls.count;i++){
  DTArchive *part=[DTArchive new];
  if(![part capturePath:[urls[i] path] budget:&limits])return [self fail:[NSString stringWithFormat:@"%@\n%@",[[urls[i] path] lastPathComponent],part->error?:@"Check the song files."]];
  [captured addObject:part];
 }
 return YES;
}
-(BOOL)inspectFiles {
 if(repo)return loadRepository(self,nil,repoEnd);
 DTZipBudget limits={0};
 for(U i=0;i<captured.count;i++)@autoreleasepool{
  DTArchive *part=captured[i];
  if(![part unpack:&limits depth:0])return [self fail:[NSString stringWithFormat:@"%@.zip\n%@",part->zipName,part->error?:@"Check the song files."]];
  if(![self merge:part])return NO;
 }
 captured=nil;
 return YES;
}
-(BOOL)openURLs:(NSArray*)urls {
 return [self captureURLs:urls]&&[self inspectFiles];
}
-(BOOL)capturePath:(NSString*)path budget:(DTZipBudget*)budget {
 zipName=[[path lastPathComponent] stringByDeletingPathExtension];
 U size=[[[NSFileManager defaultManager] attributesOfItemAtPath:path error:0][@"NSFileSize"] unsignedLongValue];
 if(!size)return [self fail:@"The ZIP is empty or unavailable. Download it in Files, then try again."];
 if(size>160000000-budget->compressed)return [self fail:@"Select up to 160 MB of ZIPs at once."];
 budget->compressed+=size;
 raw=[NSData dataWithContentsOfFile:path options:1 error:0];
 if(raw.length!=size)return [self fail:@"Could not read the complete ZIP. Download the file and try again."];
 return YES;
}
-(BOOL)openPath:(NSString*)path budget:(DTZipBudget*)budget {
 return [self capturePath:path budget:budget]&&[self unpack:budget depth:0];
}
-(BOOL)unpack:(DTZipBudget*)budget depth:(U)depth {
 ZipReader r;
 if(!openZip(&r,raw.bytes,(unsigned)raw.length))return [self fail:@"Could not read this ZIP. Check the download or create a standard ZIP without a password."];
 if(depth>3||++budget->archives>128||(budget->files+=r.count)>2048)return [self fail:@"Too many nested archives or files. Split the pack."];
 while(r.count){
  DTZipItem *item=[DTZipItem new];
  if(!nextPart(&r,&item->part))return [self fail:@"Invalid or oversized ZIP. Use Store or Deflate without a password."];
  if((budget->expanded+=item->part.size)>240000000)return [self fail:@"The batch expands beyond 240 MB. Split the pack."];
  NSData *name=[NSData dataWithBytes:item->part.name length:item->part.nameLen];
  NSString *filename=[[NSString alloc]initWithData:name encoding:4];
  if(!filename&&!item->part.utf8)filename=[[NSString alloc]initWithData:name encoding:0x80000632];
  filename=[filename stringByReplacingOccurrencesOfString:@"\\" withString:@"/"];
  if([filename hasSuffix:@"/"])continue;
  NSString *key=keyPath(filename);
  if(!key||items[key])return [self fail:@"Unsafe or duplicate ZIP filename."];
  if([key hasPrefix:@"__macosx/"]||[key containsString:@"/__macosx/"])continue;
  NSString *dir=[key stringByDeletingLastPathComponent],*leaf=[key lastPathComponent];
  if([dir hasPrefix:@"."]||[dir containsString:@"/."]||[leaf hasPrefix:@"._"])continue;
  // Some indexed titles have an empty basename, e.g. .mp3.rnx.
  // Keep only media, reachable by an explicit name, never loose matches.
  if([leaf hasPrefix:@"."]){
   NSString *kind=fileKey(leaf);
   if(![kind hasSuffix:@".mp3"]&&![kind hasSuffix:@".jpg"]&&![kind hasSuffix:@".jpeg"]&&![kind hasSuffix:@".png"]&&![kind hasSuffix:@".xml"])continue;
  }
  item->original=filename;
  items[key]=item;
 }
 return [self discover:budget depth:depth];
}
-(BOOL)discover:(DTZipBudget*)budget depth:(U)depth {
 NSMutableArray *indices=[NSMutableArray new],*manifests=[NSMutableArray new],*dirs=[NSMutableArray new];
 NSArray *keys=[[items allKeys] sortedArrayUsingSelector:@selector(localizedStandardCompare:)];
 mediaByFolder=[NSMutableDictionary new];
 for(U i=0;i<keys.count;i++){
  NSString *key=keys[i],*leaf=[key lastPathComponent];
  if([leaf hasPrefix:@"."])continue;
  // Index each visible file once, with one extra lookup for media
  // subfolders. Loose matching no longer walks the entire library.
  NSString *dir=[key stringByDeletingLastPathComponent];
  if(!mediaByFolder[dir])mediaByFolder[dir]=[NSMutableArray new];
  [mediaByFolder[dir] addObject:key];
  if(mediaFolder(dir)){
   NSString *parent=[dir stringByDeletingLastPathComponent];
   if(!mediaByFolder[parent])mediaByFolder[parent]=[NSMutableArray new];
   [mediaByFolder[parent] addObject:key];
  }
  if([leaf hasSuffix:@".zip"]){
   DTZipItem *file=items[key];
   DTArchive *nested=[DTArchive new];
   nested->zipName=[[file->original lastPathComponent] stringByDeletingPathExtension];
   if(file->disk){
    DTZipBudget attempt=*budget;
    if(!under(diskRoot,file->disk)||![nested openPath:file->disk budget:&attempt]){
     [self skip:leaf reason:nested->error?:@"Cannot read ZIP"];continue;
    }
    *budget=attempt;
   }else{
    if(depth>=3)return [self fail:@"Use at most three levels of nested ZIPs."];
    nested->raw=[self read:key limit:160000000];
    if(!nested->raw||![nested unpack:budget depth:depth+1])
     return [self fail:[NSString stringWithFormat:@"%@\n%@",leaf,nested->error?:@"Damaged nested ZIP."]];
   }
   if(![self merge:nested])return NO;
  }
  if([leaf isEqualToString:@"__rena_index_2"])[indices addObject:key];
  if([leaf isEqualToString:@"info.json"])[manifests addObject:key];
  if([fileKey(key) hasSuffix:@".xml"]){
   NSString *f=[key stringByDeletingLastPathComponent];if(![dirs containsObject:f])[dirs addObject:f];
  }
 }
 {
  NSMutableArray *covered=[NSMutableArray new];
  for(U i=0;i<indices.count;i++){
   U begin=songs.count;
   if(![self index:indices[i]])return [self fail:@"Incomplete __rena_index_2. Include the referenced charts and media in the ZIP."];
   for(U k=begin;k<songs.count;k++){
    DTImportSong *song=songs[k];
    for(U j=0;j<song->maps.count;j++)[covered addObject:[song->maps[j] stringByDeletingLastPathComponent]];
   }
  }
  for(U i=0;i<manifests.count;i++){
   NSString *folder=[manifests[i] stringByDeletingLastPathComponent];
   if([covered containsObject:folder])continue;
   if(diskRoot&&![self in:folder suffix:@".xml"].count)continue;
   if(![self folder:folder manifest:manifests[i]]){
    if(!diskRoot)return [self fail:@"Check the difficulty names and XML paths in info.json."];
    [self skip:folder reason:error?:@"Check info.json"];error=nil;[covered addObject:folder];continue;
   }
   [covered addObject:folder];
   DTImportSong *song=songs[songs.count-1];
   for(U j=0;j<song->maps.count;j++)[covered addObject:[song->maps[j] stringByDeletingLastPathComponent]];
  }
  for(U i=0;i<dirs.count;i++){
   NSString *f=dirs[i];
   if([covered containsObject:f])continue;
   if(mediaFolder(f)&&![self in:f suffix:@".mp3"].count)f=[f stringByDeletingLastPathComponent];
   if([covered containsObject:f])continue;
   if(![self loose:f]){
    if(!diskRoot)return NO;
    [self skip:f reason:error];error=nil;
   }
   [covered addObject:f];
  }
 }
 // Explicit metadata wins. Report every unclaimed chart instead of
 // silently treating the scanned archive as completely imported.
 if(indices.count||manifests.count){
  NSMutableDictionary *claimed=[NSMutableDictionary new];
  for(U i=0;i<songs.count;i++){
   DTImportSong *song=songs[i];if(song->source!=self)continue;
   for(U j=0;j<song->maps.count;j++)claimed[song->maps[j]]=@YES;
  }
  for(U i=0;i<keys.count;i++)if(![[keys[i]lastPathComponent] hasPrefix:@"."]&&[fileKey(keys[i]) hasSuffix:@".xml"]&&!claimed[keys[i]])
   [self skip:keys[i] reason:@"Not referenced by the pack metadata"];
 }
 if(repairs.count)return YES;
 if(!songs.count&&firstIssue)return [self fail:firstIssue];
 return songs.count>0||[self fail:diskRoot?@"No unlisted charts were found.":@"No gameplay XML found. Export a playable CMap from your chart editor."];
}
@end
