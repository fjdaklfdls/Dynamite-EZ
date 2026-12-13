// Snapshot only value data. No Unity pointers survive across grid callbacks.
@interface DTCover:NSObject {
@public
 NSString *name,*path,*songPath,*songID,*difficulty,*badge;
 NSDictionary *storeRow;
 BOOL installed,artFailed;
 int index,original,level,tier;
 BOOL builtIn,ranked;
}
@end
@implementation DTCover
@end

static int tierFor(NSString *d){
 if([d isEqualToString:@"CASUAL"])return 1;
 if([d isEqualToString:@"NORMAL"])return 2;
 if([d isEqualToString:@"HARD"])return 3;
 if([d isEqualToString:@"MEGA"])return 4;
 if([d isEqualToString:@"GIGA"])return 5;
 if([d isEqualToString:@"TERA"])return 6;
 return 0;
}
static UIColor *difficultyColor(int tier){
 // Single Play uses a white outline for custom tiers, including TERA.
 switch(tier){
  case 1:return tint(56./255,142./255,60./255,1);
  case 2:return tint(0,145./255,234./255,1);
  case 3:return tint(244./255,67./255,54./255,1);
  case 4:return tint(106./255,27./255,154./255,1);
  case 5:return tint(.67,.67,.67,1);
  default:return tint(.04,.055,.09,.86);
 }
}
static DTCover *coverEntry(Obj item,int index,NSDictionary *ordinals){
 DTCover *e=[DTCover new];e->index=index;
 e->name=textOf(ref(item,"Name"))?:@"Untitled";
 e->songPath=textOf(ref(item,"SongPath"))?:@"";
 e->songID=[textOf(ref(item,"ID")) lowercaseString]?:@"";
 field(item,"isBuiltIn",&e->builtIn);field(item,"Ranked",&e->ranked);
 e->path=e->builtIn?@"Data/Raw/BuiltInSets/001/cover.png":textOf(ref(item,"CoverPath"));
 NSNumber *original=ordinals[e->songPath];
 e->original=original?original.intValue:index;
 int n,k;Obj *levels=elements(ref(item,"Level"),&n),*types=elements(ref(item,"Difficulty"),&k);
 e->level=-1;
 for(int i=0;i<n;i++){
  NSString *type=i<k?[textOf(types[i]) uppercaseString]:nil;
  int value=chartLevel([textOf(levels[i]) UTF8String]),tier=tierFor(type);
  if(!e->difficulty||value>e->level||(value==e->level&&tier>e->tier)){
   e->difficulty=type.length?type:@"LV";e->tier=tier;e->level=value;
  }
 }
 if(e->difficulty&&e->level>=0)e->badge=[NSString stringWithFormat:@"%@ %d",e->difficulty,e->level];
 else e->badge=e->difficulty?:@"LV ?";
 return e;
}
static NSDictionary *defaultPositions(Obj view){
 // If Unity is already sorted by title, its model indices no longer
 // represent library order. Recover it from the same local song index.
 short ord=0;field(view,"OrdState",&ord);
 if(!ord)return nil;
 NSString *file=[NSHomeDirectory() stringByAppendingPathComponent:@"Documents/__rena_index_2"];
 NSArray *lines=[[NSString stringWithContentsOfFile:file encoding:4 error:0] componentsSeparatedByString:@"\n"];
 NSMutableDictionary *positions=[NSMutableDictionary new];int n=0;
 for(U i=0;i<lines.count;i++){
  NSString *line=lines[i];if(![line hasPrefix:@"S?"])continue;
  NSString *path=[line substringFromIndex:2];
  if([path hasSuffix:@"\r"])path=[path componentsSeparatedByString:@"\r"][0];
  positions[path]=[NSNumber numberWithInt:n++];
 }
 return positions;
}
static long compareCover(id lhs,id rhs,void *context){
 DTCover *a=lhs,*b=rhs;int mode=*(int*)context;
 if(mode==2||mode==-2){
  if(a->level<0&&b->level>=0)return 1;
  if(b->level<0&&a->level>=0)return -1;
  if(a->level!=b->level)return (a->level>b->level?1:-1)*(mode==2?1:-1);
 }
 if(mode){
  long value=[a->name localizedStandardCompare:b->name];
  if(value)return mode==-1?-value:value;
 }
 if(a->original!=b->original)return a->original>b->original?1:-1;
 return (a->index>b->index)-(a->index<b->index);
}
static UIImage *coverFromBytes(NSData *bytes){
 if(!bytes.length)return nil;
 void *source=CGImageSourceCreateWithData((__bridge const void*)bytes,0);
 if(!source)return nil;
 NSDictionary *options=@{kCGImageSourceCreateThumbnailFromImageAlways:@YES,
                         kCGImageSourceThumbnailMaxPixelSize:@384,
                         kCGImageSourceCreateThumbnailWithTransform:@YES,
                         kCGImageSourceShouldCacheImmediately:@YES};
 void *cg=CGImageSourceCreateThumbnailAtIndex(source,0,(__bridge const void*)options);
 CFRelease(source);if(!cg)return nil;
 UIImage *image=[UIImage imageWithCGImage:cg];CFRelease(cg);
 return image;
}
static UIImage *coverThumbnail(DTCover *entry){
 return entry->path.length?coverFromBytes(media(entry->path,entry->builtIn)):nil;
}
static NSString *artKey(DTCover *e){
 return e->storeRow?[@"catalog/" stringByAppendingString:e->storeRow[@"B"]]:e->path;
}
static BOOL inNativeList(Obj pair){
 for(int i=0;i<2;i++){
  Obj go=ref(pair,i?"Active":"Inactive");
  Obj v=go?invoke(object_get_class(go),go,"get_activeInHierarchy",0,0,0,0):0;
  if(v&&*(BOOL*)object_unbox(v))return YES;
 }
 return NO;
}
static BOOL revealSong(Obj view,Obj list,Obj pair){
 if(inNativeList(pair))return YES;
 // Remove an incompatible native filter only when it hides the choice.
 if(textOf(ref(list,"_searchFilter")).length){
  void *args[]={string_new("")};
  Obj ar=domain_assembly_open(domain_get(),"UnityEngine.UI");
  Obj input=ar?findScene(class_from_name(assembly_get_image(ar),"UnityEngine.UI","InputField"),NO):0;
  if(input)invoke(object_get_class(input),input,"SetTextWithoutNotify",1,14,args,0);
  invoke(object_get_class(list),list,"SearchFilter",1,14,args,0);
 }
 if(inNativeList(pair))return YES;
 short cat=2;field(view,"CatState",&cat);
 for(int i=0;i<2&&cat!=2;i++){
  if(!call0(view,"NextCategory"))break;
  field(view,"CatState",&cat);
 }
 return inNativeList(pair);
}
