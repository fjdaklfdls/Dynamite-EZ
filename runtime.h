// Unity API adapter for the local 1.0.2 (59) player. All calls on the main thread.
typedef void *Obj;
#define APIS(X) \
 X(Obj,domain_get,(void)) X(Obj,thread_current,(void)) X(Obj,object_new,(Obj)) \
 X(void,runtime_class_init,(Obj)) \
 X(Obj,domain_assembly_open,(Obj,const char*)) X(Obj,assembly_get_image,(Obj)) \
 X(Obj,class_from_name,(Obj,const char*,const char*)) X(Obj,class_get_type,(Obj)) \
 X(Obj,type_get_object,(Obj)) X(Obj,object_get_class,(Obj)) \
 X(Obj,class_get_field_from_name,(Obj,const char*)) X(void,field_get_value,(Obj,Obj,void*)) \
 X(Obj,class_get_methods,(Obj,Obj*)) X(const char*,method_get_name,(Obj)) \
 X(unsigned,method_get_param_count,(Obj)) X(Obj,method_get_param,(Obj,unsigned)) \
 X(int,type_get_type,(Obj)) X(Obj,runtime_invoke,(Obj,Obj,void**,Obj*)) \
 X(unsigned,array_length,(Obj)) X(Obj,array_new,(Obj,U)) \
 X(const unsigned short*,string_chars,(Obj)) X(int,string_length,(Obj)) X(Obj,string_new,(const char*)) \
 X(void,field_static_get_value,(Obj,void*)) X(Obj,get_corlib,(void)) \
 X(void,field_static_set_value,(Obj,void*)) X(void,field_set_value,(Obj,Obj,void*)) \
 X(Obj,object_unbox,(Obj)) X(unsigned,gchandle_new,(Obj,BOOL)) X(Obj,gchandle_get_target,(unsigned)) X(void,gchandle_free,(unsigned))
#define VAR(r,n,p) static r (*n)p;
APIS(VAR)
static Obj game,core,byteClass,mapClass;
static BOOL bindPlayer(void){
 if(mapClass)return YES;
 NSString *file=[[[NSBundle mainBundle] privateFrameworksPath] stringByAppendingPathComponent:@"UnityFramework.framework/UnityFramework"];
 static void *h;
 if(!h)h=dlopen([file UTF8String],0x10|1);
 if(!h)return NO;
 #define LOAD(r,n,p) if(!(n=dlsym(h,"il2cpp_" #n)))return NO;
 APIS(LOAD)
 if(!domain_get()||!thread_current())return NO;
 Obj a=domain_assembly_open(domain_get(),"Assembly-CSharp");
 Obj c=domain_assembly_open(domain_get(),"UnityEngine.CoreModule");
 if(!a||!c)return NO;
 game=assembly_get_image(a);core=assembly_get_image(c);
 byteClass=class_from_name(get_corlib(),"System","Byte");
 mapClass=class_from_name(game,"","UI1MapSetView");
 return mapClass!=0;
}
static Obj invoke(Obj cls,Obj target,const char *name,int arity,int firstType,void **args,BOOL *ok){
 if(ok)*ok=NO;
 if(!cls)return 0;
 Obj it=0,m;
 while((m=class_get_methods(cls,&it))){
  if(strcmp(name,method_get_name(m))||method_get_param_count(m)!=(unsigned)arity)continue;
  if(firstType&&type_get_type(method_get_param(m,0))!=firstType)continue;
  Obj ex=0,result=runtime_invoke(m,target,args,&ex);
  if(ok)*ok=!ex;
  return ex?0:result;
 }
 return 0;
}
static Obj findScene(Obj cls,BOOL inactive){
 if(!bindPlayer())return 0;
 Obj kind=cls?type_get_object(class_get_type(cls)):0;
 if(!kind)return 0;unsigned char include=inactive;
 void *args[]={kind,&include};
 return invoke(class_from_name(core,"UnityEngine","Object"),0,"FindObjectOfType",2,0,args,0);
}
static void field(Obj o,const char*n,void*v){
 if(o){ Obj f=class_get_field_from_name(object_get_class(o),n);if(f)field_get_value(o,f,v); }
}
static Obj ref(Obj o,const char*n){Obj v=0;field(o,n,&v);return v;}
static int number(Obj o,const char*n){int v=-1;field(o,n,&v);return v;}
static NSString *textOf(Obj s){
 if(!s||string_length(s)<0||string_length(s)>8192)return nil;
 return [NSString stringWithCharacters:string_chars(s) length:string_length(s)];
}
static NSData *chartBytes(NSData *raw,BOOL encode){
 if(!raw.length||raw.length>64000000||!bindPlayer()||!byteClass)return nil;
 Obj data=array_new(byteClass,raw.length);
 if(!data)return nil;
 memcpy((char*)data+32,raw.bytes,raw.length);
 void *args[]={data};
 Obj result=invoke(class_from_name(game,"","Encrypting"),0,encode?"EncryptBytes":"DecryptBytes",1,0,args,0);
 return result?[NSData dataWithBytes:(char*)result+32 length:array_length(result)]:nil;
}
static NSData *media(NSString *path,BOOL demo){
 if(![path isKindOfClass:[NSString class]]||![path length])return nil;
 if(demo)return [NSData dataWithContentsOfFile:[[[NSBundle mainBundle] bundlePath] stringByAppendingPathComponent:path]];
 NSString *dir=[[NSHomeDirectory() stringByAppendingPathComponent:@"Documents"] stringByResolvingSymlinksInPath];
 NSString *file=[[dir stringByAppendingPathComponent:path] stringByResolvingSymlinksInPath];
 NSString *key=[path lowercaseString];
 BOOL plain=[key hasSuffix:@".mp3"]||[key hasSuffix:@".jpg"]||[key hasSuffix:@".jpeg"]||[key hasSuffix:@".png"];
 if(![file hasPrefix:[dir stringByAppendingString:@"/"]]||(!plain&&![key hasSuffix:@".mp3.rnx"]&&![key hasSuffix:@".xml.rnx"]&&![key hasSuffix:@".ogg.rnx"]&&![key hasSuffix:@".jpg.rnx"]&&![key hasSuffix:@".jpeg.rnx"]&&![key hasSuffix:@".png.rnx"]))return nil;
 U size=[[[NSFileManager defaultManager] attributesOfItemAtPath:file error:0][@"NSFileSize"] unsignedLongValue];
 if(!size||size>64000000)return nil;
 NSData *raw=[NSData dataWithContentsOfFile:file];
 return plain?raw:chartBytes(raw,NO);
}

