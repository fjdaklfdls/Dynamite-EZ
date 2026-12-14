// Game-facing work runs on Unity's player thread. The UI only receives copied strings and values.
#include <jni.h>
#include <dlfcn.h>
#include <android/log.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <atomic>
#include <chrono>
#include "timing.h"
#include "launch.h"
#define LOG(...) __android_log_print(ANDROID_LOG_INFO,"DynamiteEZ",__VA_ARGS__)
using Obj=void*;
using U=uintptr_t;
using BOOL=bool;
#include "api.h"
#define VAR(r,n,p) static r (*n)p;
APIS(VAR)
static Obj (*thread_attach)(Obj);
static void (*thread_detach)(Obj);
static Obj (*class_get_parent)(Obj);
static Obj game,core,mapClass,command,notesClass,behaviour,component,clockClass,controller,pauseClass,chartClass,judgeClass;
static Obj klass(const char *name){return class_from_name(game,"",name);}
static Obj module(const char *name){
    Obj a=domain_assembly_open(domain_get(),name);
    return a?assembly_get_image(a):nullptr;
}
static std::atomic<bool> ready(false);
static bool init(){
    if(ready.load())return true;
    static void *h=nullptr;
    if(!h)h=dlopen("libil2cpp.so",RTLD_NOW|RTLD_NOLOAD);
    if(!h)return false;
    #define LOAD(r,n,p) if(!(n=(decltype(n))dlsym(h,"il2cpp_" #n))){LOG("Missing Unity API " #n);return false;}
    APIS(LOAD)
    LOAD(,thread_attach,) LOAD(,thread_detach,) LOAD(,class_get_parent,)
    // On 6000.3 domain_get initializes an object using System.Object.
    // The library is mapped before the runtime populates that type. Only
    // the passive core image query is safe in that early startup interval.
    if(!get_corlib()||!domain_get()||!thread_current())return false;
    game=module("Assembly-CSharp");core=module("UnityEngine.CoreModule");
    Obj dn=module("DnArchived");
    if(!game||!core||!dn)return false;
    mapClass=klass("UI1MapSetView");
    command=class_from_name(dn,"","Command");notesClass=class_from_name(dn,"","NoteData");
    behaviour=class_from_name(core,"UnityEngine","Behaviour");
    component=class_from_name(core,"UnityEngine","Component");
    clockClass=klass("TimeControlSystem");controller=klass("PlaybackSystem");pauseClass=klass("PauseButton");
    chartClass=klass("ChartInfoManager");judgeClass=klass("NJudge");
    if(!command||!notesClass||!mapClass||!component||!behaviour||!clockClass||!controller||!pauseClass||!judgeClass||!chartClass)return false;
    ready.store(true);LOG("EZ ready on player thread");return true;
}
static Obj call(Obj c,Obj self,const char *name,int n=0,void **args=nullptr,int type=0,bool *ok=nullptr){
    if(ok)*ok=false;
    // IL2CPP method metadata stays valid for this player domain. Reuse a
    // successful lookup when visiting thousands of rows or advancing notes.
    struct Cached {Obj cls,method;const char *key;int n,type;};
    static thread_local Cached entries[128]{};
    auto &entry=entries[((U(c)>>4)^(U(name)>>1)^U(n*71+type))&127];
    if(c&&entry.cls==c&&entry.key==name&&entry.n==n&&entry.type==type){
        Obj error=nullptr,result=runtime_invoke(entry.method,self,args,&error);
        if(error)return nullptr;
        if(ok)*ok=true;
        return result;
    }
    Obj origin=c;
    for(;c;c=class_get_parent(c)){
        Obj it=nullptr,m;
        while((m=class_get_methods(c,&it))){
            if(strcmp(method_get_name(m),name)||int(method_get_param_count(m))!=n)continue;
            if(type&&type_get_type(method_get_param(m,0))!=type)continue;
            Obj error=nullptr,result=runtime_invoke(m,self,args,&error);
            if(error){LOG("Game declined %s",name);return nullptr;}
            entry={origin,m,name,n,type};
            if(ok)*ok=true;
            return result;
        }
    }
    return nullptr;
}
static bool act(Obj o,const char *name,int n=0,void **args=nullptr,int type=0){
    if(!o)return false;
    bool ok=false;call(object_get_class(o),o,name,n,args,type,&ok);return ok;
}
static Obj get(Obj o,const char *name){return o?call(object_get_class(o),o,name):nullptr;}
static Obj scene(Obj c){
    if(!c)return nullptr;
    static Obj unity=class_from_name(core,"UnityEngine","Object");
    int inactive=0,sort=0;void *args[]={type_get_object(class_get_type(c)),&inactive,&sort};
#if defined(__aarch64__)
    bool ok=false;
    Obj obj=call(unity,nullptr,"FindFirstObjectByType",1,args,0,&ok);
    if(!ok)obj=call(unity,nullptr,"FindFirstObjectByType",2,args,0,&ok);
    if(ok)return obj;
    Obj all=call(unity,nullptr,"FindObjectsByType",3,args);
    return all&&array_length(all)?static_cast<Obj*>(all)[4]:nullptr;
#else
    return call(unity,nullptr,"FindObjectOfType",2,args);
#endif
}
// Field and method names here are string literals. Cache metadata only,
// never references to scene objects whose lifetime is controlled by Unity.
static Obj fieldOf(Obj cls,const char *key){
    if(!cls)return nullptr;
    struct Entry {Obj cls,field;const char *key;};
    static thread_local Entry slots[256]{};
    unsigned index=((U(cls)>>5)^(U(key)*2654435761u>>11))&127;
    Entry *slot=&slots[index*2];
    for(int i=0;i<2;i++)
        if(slot[i].cls==cls&&slot[i].key==key)return slot[i].field;
    Obj f=class_get_field_from_name(cls,key);
    if(f){slot[1]=slot[0];slot[0]={cls,f,key};}
    return f;
}
template<class T>static T value(Obj o,const char *name,T d={}){
    Obj f=o?fieldOf(object_get_class(o),name):nullptr;
    if(f)field_get_value(o,f,&d);
    return d;
}
static Obj ref(Obj o,const char *name){return value<Obj>(o,name);}
template<class T>static T stat(Obj c,const char *name,T d={}){
    Obj f=fieldOf(c,name);
    if(f)field_static_get_value(f,&d);
    return d;
}
template<class T>static bool set(Obj c,const char *name,T v){
    Obj f=fieldOf(c,name);
    if(!f)return false;
    field_static_set_value(f,&v);return true;
}
template<class T>static T unbox(Obj o,T d={}){return o?*static_cast<T*>(object_unbox(o)):d;}
static Obj* data(Obj a){return static_cast<Obj*>(a)+4;}
struct List {
    Obj *p=nullptr;int n=0;
    explicit List(Obj list){
        Obj a=ref(list,"_items");int size=value<int>(list,"_size");
        if(a&&size>0&&size<=200000&&array_length(a)>=unsigned(size)){n=size;p=data(a);}
    }
    Obj operator[](int i)const{return i>=0&&i<n?p[i]:nullptr;}
};
static Obj songList(Obj v){return ref(ref(v,"Refs"),"SongListView");}
static int activeIndex(Obj v){return value<int>(v,"<CurrentActive>k__BackingField",-1);}
static Obj current(Obj v){return List(ref(v,"songs"))[activeIndex(v)];}
static jstring str(JNIEnv *env,Obj s){
    if(!s||string_length(s)<0||string_length(s)>8192)return env->NewStringUTF("");
    return env->NewString(string_chars(s),string_length(s));
}
static int level(Obj s){
    if(!s||string_length(s)>12)return -1;
    char text[13]={};auto chars=string_chars(s);
    for(int j=0;j<string_length(s);j++)text[j]=chars[j]<128?chars[j]:'?';
    return chartLevel(text);
}
static bool selectSong(Obj v,int index){
    Obj ls=songList(v);List items(ref(ls,"ItemList")),songs(ref(v,"songs"));
    if(!ls||items.n!=songs.n||!items[index]||!songs[index])return false;
    auto visible=[&](){return unbox<bool>(get(ref(items[index],"Active"),"get_activeInHierarchy"))||
        unbox<bool>(get(ref(items[index],"Inactive"),"get_activeInHierarchy"));};
    if(!visible()){
        void *empty[]={string_new("")};act(ls,"SearchFilter",1,empty,14);
        for(int step=0;step<2&&!visible()&&value<short>(v,"CatState",2)!=2;step++)act(v,"NextCategory");
    }
    void *args[]={&index};
    if(!act(ls,"ActivateItem",1,args,8)||value<int>(ls,"ActiveIndex",-1)!=index)return false;
    act(ls,"RequestRefreshLayout");return true;
}
static int order=0;
// Use the player's own Comparison<SongListItem> on a copy of the row
// indexes. A stable merge keeps equal items in the original order. Managed
// list indexes, event handlers, song data and selected difficulty stay put.
using Rows=std::vector<std::pair<int,int>>;
static bool compareSongs(Obj comparison,List songs,Rows &rows){
    if(!comparison||rows.size()<2)return comparison!=nullptr;
    Rows scratch(rows.size());
    Obj c=object_get_class(comparison);
    for(int span=1;span<songs.n;span*=2){
        for(int pos=0;pos<songs.n;pos+=span*2){
            int mid=std::min(pos+span,songs.n),end=std::min(pos+2*span,songs.n);
            int l=pos,r=mid;
            for(int k=pos;k<end;k++){
                bool takeLeft=r==end;
                if(l<mid&&r<end){
                    void *args[]={songs[rows[l].second],songs[rows[r].second]};
                    Obj result=call(c,comparison,"Invoke",2,args);
                    if(!result)return false;
                    takeLeft=unbox<int>(result)<=0;
                }
                scratch[k]=takeLeft?rows[l++]:rows[r++];
            }
        }
        rows.swap(scratch);
    }
    return true;
}
static Obj sortedList=nullptr;
static bool sortRows(Obj v,int next,int nativeOrder=-1){
    Obj ls=songList(v);List items(ref(ls,"ItemList")),songs(ref(v,"songs"));
    if(!items.n||items.n!=songs.n||items.n>10000)return false;
    Rows rows;rows.reserve(items.n);
    if(nativeOrder<0&&next==0)nativeOrder=value<short>(v,"OrdState");
    std::vector<Obj> transforms;
    for(int i=0;i<items.n;i++){
        for(auto side:{"Active","Inactive"}){
            Obj t=get(ref(items[i],side),"get_transform");
            if(!t)return false;
            transforms.push_back(t);
        }
        int best=100000;
        if(next){
            List levels(ref(songs[i],"Level"));
            for(int j=0;j<levels.n;j++){int x=level(levels[j]);if(x>=0)best=std::min(best,next*x);}
        }
        rows.emplace_back(next?best:0,i);
    }
    act(ref(ref(v,"Refs"),"SongListScroller"),"StopMovement");
    if(nativeOrder>0){
        List comparisons(ref(v,"OrdCompares"));
        if(!compareSongs(comparisons[nativeOrder],songs,rows))return false;
    }else if(next)std::sort(rows.begin(),rows.end());
    for(auto i=rows.rbegin();i!=rows.rend();++i)
        for(int k=0;k<2;k++)if(!act(transforms[i->second*2+k],"SetAsFirstSibling")){
            act(v,"RefreshSongList");order=0;return false;
        }
    act(ls,"RequestRefreshLayout");order=next;sortedList=items[0];return true;
}
#define JNI(name) Java_org_dynamiteez_android_EZActivity_##name
// Slow only hidden Unity frames under the opaque grid or a stationary
// paused scene. The Android controls use the display's normal vsync.
static int playHz=60;
static bool idleFrames=false;
static void applyRate(){
    static Obj app=class_from_name(core,"UnityEngine","Application");
    if(!app)return;
    Obj current=call(app,nullptr,"get_targetFrameRate");
    int requested=idleFrames?15:playHz;
    if(!current||unbox<int>(current)==requested)return;
    void *args[]={&requested};bool ok=false;
    call(app,nullptr,"set_targetFrameRate",1,args,8,&ok);
    if(ok)LOG("Unity requested %d fps",requested);
}
static void covered(bool on){
    if(idleFrames==on)return;
    idleFrames=on;
    applyRate();
}
extern "C" JNIEXPORT void JNICALL JNI(covered)(JNIEnv*,jclass,jboolean on){
    if(ready.load())covered(on);
}
// An import, removal, reorder or scene replacement invalidates the snapshot.
// A weak reference prevents the cache from keeping a previous scene alive.
static U browseList=0;
static int browseVersion=-1;
extern "C" JNIEXPORT jobjectArray JNICALL JNI(readRows)(JNIEnv *e,jclass,jint index,jboolean reuse){
    if(!init())return nullptr;
    Obj view=scene(mapClass),list=ref(view,"songs");List songs(list);
    if(!view||songs.n>10000||index < -1)return nullptr;
    // A launch reads just the selected row, even with thousands of songs.
    if(index>=0&&(!songs[index]||activeIndex(view)!=index))return nullptr;
    int version=value<int>(list,"_version",-1);
    bool cached=index<0&&reuse&&songs.n>0&&browseList&&gchandle_get_target(browseList)==list&&
        version!=-1&&version==browseVersion;
    int count=cached?0:(index<0?songs.n:1);
    auto rowType=e->FindClass("[Ljava/lang/String;"),text=e->FindClass("java/lang/String");
    auto rows=e->NewObjectArray(count,rowType,nullptr);
    for(int i=0;i<count;i++){
        if(e->PushLocalFrame(15)<0)return nullptr;
        Obj o=songs[index<0?i:index];List levels(ref(o,"Level")),tiers(ref(o,"Difficulty"));
        int size=std::min(32,std::min(levels.n,tiers.n));
        auto row=e->NewObjectArray(7+size*2,text,nullptr);int k=0;
        for(auto name:{"Name","ID","SongPath","CoverPath","Composer","Noter"})
            e->SetObjectArrayElement(row,k++,str(e,ref(o,name)));
        e->SetObjectArrayElement(row,6,e->NewStringUTF(value<bool>(o,"isBuiltIn")?"built":value<bool>(o,"Ranked")?"ranked":"local"));
        k=7;
        for(int j=0;j<size;j++){
            e->SetObjectArrayElement(row,k++,str(e,tiers[j]));
            e->SetObjectArrayElement(row,k++,str(e,levels[j]));
        }
        e->SetObjectArrayElement(rows,i,row);e->PopLocalFrame(nullptr);
    }
    if(index<0&&!cached){
        if(browseList)gchandle_free(browseList);
        browseList=list&&songs.n?gchandle_new_weakref(list,false):0;
        browseVersion=version;
    }
    // A single null row is the cache hit marker. A real empty library
    // still returns an empty array so clearing the last track is visible.
    return cached?e->NewObjectArray(1,rowType,nullptr):rows;
}
// Only pure file format conversions are called from the library worker.
extern "C" JNIEXPORT jbyteArray JNICALL JNI(convert)(JNIEnv *e,jclass,jbyteArray src,jboolean encode){
    if(!ready.load()||!src)return nullptr;
    int n=e->GetArrayLength(src);if(n<=0||n>64000000)return nullptr;
    Obj thread=thread_attach(domain_get());if(!thread)return nullptr;
    Obj a=array_new(class_from_name(get_corlib(),"System","Byte"),n);
    jbyteArray b=nullptr;
    if(a){
        e->GetByteArrayRegion(src,0,n,(jbyte*)data(a));
        void *args[]={a};Obj res=call(klass("Encrypting"),nullptr,encode?"EncryptBytes":"DecryptBytes",1,args);
        if(res&&array_length(res)>0&&array_length(res)<=64000000){
            b=e->NewByteArray(array_length(res));
            if(b)e->SetByteArrayRegion(b,0,array_length(res),(jbyte*)data(res));
        }
    }
    thread_detach(thread);return b;
}
#include "play.h"
// Use the engine's frame counter rather than Android UI callbacks or the
// requested display mode. One read per half second, only when enabled.
static float measuredFPS(double now,bool enabled){
    static double since=0;
    static int previous=0;
    if(!enabled){since=0;return -1;}
    if(since&&now-since<.49)return -1;
    static Obj time=class_from_name(core,"UnityEngine","Time");
    int count=unbox<int>(call(time,nullptr,"get_frameCount"),-1);
    double elapsed=now-since;
    float hz=(since>0&&elapsed<1.6&&previous>=0&&count>=previous)?
        float((count-previous)/elapsed):-1;
    previous=count;since=now;return hz;
}
extern "C" JNIEXPORT jint JNICALL JNI(pulse)(JNIEnv *env,jclass,jint event,jint arg,jfloatArray values){
    if(!init())return 0;
    float x[16]={};
    env->GetFloatArrayRegion(values,0,16,x);
    if(event==0){
        // The base player can replace the target on a scene change.
        // Avoid polling IL2CPP properties in the per-note loop.
        static double verifyAt=0;
        double now=nowSec();
        x[14]=measuredFPS(now,x[14]>0);
        int hz=x[15]>=30&&x[15]<=120?int(x[15]):playHz;
        if(playHz!=hz||now>=verifyAt){
            playHz=hz;verifyAt=now+0.75;
            applyRate();
        }
    }
    if(event==6||event==7||event==8||event==10)covered(false);
    int result=step(event,arg,x);
    if(result!=Select&&result!=Paused&&result!=Summary&&result!=-1)covered(false);
    env->SetFloatArrayRegion(values,0,16,x);
    return result;
}
