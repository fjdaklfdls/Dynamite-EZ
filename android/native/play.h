// A special round is launched explicitly with a prepared track and the same
// selection. Never attach a stale toggle to another scene or enter MarkStorage.
static double nowSec(){
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}
template<class T>static bool assign(Obj o,const char *key,T v){
    Obj f=o?class_get_field_from_name(object_get_class(o),key):nullptr;
    if(f)field_set_value(o,f,&v);
    return f!=nullptr;
}
static bool toggle(Obj o,bool on){
    if(!o)return false;
    bool ok=false;void *args[]={&on};call(behaviour,o,"set_enabled",1,args,2,&ok);return ok;
}
static void visible(Obj go,bool on){void *args[]={&on};act(go,"SetActive",1,args,2);}
static void showNote(Obj note,bool on){
    visible(note?call(component,note,"get_gameObject"):nullptr,on);
}
// A hold creates a separate renderer. After a seek the two endpoints
// can already be hidden while their old ribbon remains in the scene.
static void releaseRibbons(){
    auto cls=klass("HoldNScaling");
    if(!cls)return;
    auto unity=class_from_name(core,"UnityEngine","Object");
    int inactive=0,sort=0;void *args[]={type_get_object(class_get_type(cls)),&inactive,&sort};
#if defined(__aarch64__)
    Obj all=call(unity,nullptr,"FindObjectsByType",3,args);
    if(!all)all=call(unity,nullptr,"FindObjectsByType",2,args);
#else
    Obj all=call(unity,nullptr,"FindObjectsOfType",2,args);
#endif
    if(!all)return;
    for(unsigned i=0;i<array_length(all);++i){
        Obj r=data(all)[i],begin=ref(r,"Begin"),end=ref(r,"End");
        if(!begin||!end)continue;
        Obj head=ref(r,"mBeginData");
        if(head&&unbox<bool>(get(head,"get_isActiveAndEnabled"))&&!ref(r,"mDestroyCoroutine"))continue;
        Obj body=get(r,"get_gameObject");
        if(!body||body==get(begin,"get_gameObject")||body==get(end,"get_gameObject"))continue;
        visible(body,false);void *one[]={body};call(unity,nullptr,"Destroy",1,one);
    }
}
static void canvas(bool on){
    visible(ref(stat<Obj>(klass("GlobalObjectRefs"),"Instance"),"Canvas"),on);
}
static void volume(Obj src,float v){void *args[]={&v};act(src,"set_volume",1,args,12);}
static bool externalMode(){
    return stat<bool>(command,"IsTutorial")||stat<bool>(klass("MultiplayManager"),"MultiplayMode")||
        stat<bool>(klass("AssessmentPlayManager"),"IsAssessmentPlaying");
}
static bool pp(Obj v){
    Obj slider=ref(ref(v,"Refs"),"PPSlider");
    return !slider||unbox<float>(get(slider,"get_value"),1.f)>.0001f;
}
struct Pin {
    U id=0;
    void reset(Obj o=nullptr){
        if(id)gchandle_free(id);
        id=o?gchandle_new(o,false):0;
    }
    Obj operator()()const{return id?gchandle_get_target(id):nullptr;}
};
enum Screen {Inactive,Select,Paused,Playing,Summary,Fault,Waiting,ResultView};
// Engine data belongs to this exact player. Revert before leaving the
// protected round, even if Unity rejects a reset or return request.
static int *engineData(){
#if defined(__aarch64__)
    static int *words=[]()->int*{
        Dl_info info{};
        if(!dladdr((void*)domain_get,&info)||!info.dli_fbase)return nullptr;
        auto base=(uint8_t*)info.dli_fbase;
        if(memcmp(base+0x2df32d0,"EZRATE04",8))return nullptr;
        return (int*)(base+0x337dbd0);
    }();
    return words;
#else
    return nullptr;
#endif
}
static bool blockScores(bool on){
    if(auto p=engineData()){
        __atomic_store_n(p+3,int(on),__ATOMIC_RELEASE);
        return __atomic_load_n(p+3,__ATOMIC_ACQUIRE)==int(on);
    }
    return false;
}
static bool setThresholds(Cutoffs c){
    if(auto words=engineData()){
        __atomic_store_n(words,c.perfect,__ATOMIC_RELAXED);
        __atomic_store_n(words+1,c.good,__ATOMIC_RELAXED);
        __atomic_store_n(words+2,c.miss,__ATOMIC_RELAXED);
        return true;
    }
    return !c.perfect;
}
// A bounded cover prepared on the media worker. A native results coroutine
// reads this sprite after the selector's original texture has gone away.
static std::vector<uint8_t> coverPng;
extern "C" JNIEXPORT void JNICALL JNI(stageResultArt)(JNIEnv *e,jclass,jbyteArray src){
    int n=src?e->GetArrayLength(src):0;
    coverPng.clear();if(n<1||n>2097152)return;
    coverPng.resize(n);e->GetByteArrayRegion(src,0,n,(jbyte*)coverPng.data());
}
struct Attempt {
    Screen state=Inactive;
    Pin audio,clock,pause,judge,notes;
    Settings opts={1,1,1,1,1,0};
    Mapping map={};
    PlayClock timing={};
    std::vector<int> times;
    std::vector<NoteView> views;
    Obj judgeField=nullptr,timeField=nullptr,trashField=nullptr;
    int offset=0,local=0,delay=0,first=0,last=0;
    float baseSpeed=1,bpm=0;
    int tier=0;
    bool oldBleed=false,oldAuto=false,oldNo=false,custom=false,sorted=true,changed=false,departed=false;
    double launch=0,position=0,duration=0,progressTime=0,tailAt=0;
    Pin resultSprite,resultTexture;
    bool resultSeen=false;
    double resultsAt=0;
    void releaseArt(){
        Obj cls=klass("MarkScene");
        if(resultSprite()&&stat<Obj>(cls,"songCover")==resultSprite()){
            Obj field=fieldOf(cls,"songCover");
            if(field)field_static_set_value(field,nullptr);
        }
        for(auto pin:{&resultSprite,&resultTexture}){
            if(Obj obj=(*pin)()){
                void *args[]={obj};
                call(class_from_name(core,"UnityEngine","Object"),nullptr,"Destroy",1,args);
                pin->reset();
            }
        }
    }
    bool loadArt(){
        if(coverPng.empty())return false;
        Obj mod=module("UnityEngine.ImageConversionModule");
        if(!mod)return false;
        Obj convert=class_from_name(mod,"UnityEngine","ImageConversion");
        Obj tc=class_from_name(core,"UnityEngine","Texture2D");
        Obj raw=array_new(class_from_name(get_corlib(),"System","Byte"),coverPng.size());
        if(!convert||!tc||!raw)return false;
        memcpy(data(raw),coverPng.data(),coverPng.size());
        Obj texture=object_new(tc);
        int sz=2;void *dims[]={&sz,&sz};
        if(!texture||!act(texture,".ctor",2,dims,8))return false;
        resultTexture.reset(texture);
        void *args[]={texture,raw};
        if(!unbox<bool>(call(convert,nullptr,"LoadImage",2,args)))return false;
        Obj sprite=call(klass("UI0Helper"),nullptr,"ToStandardSprite",1,args);
        Obj cls=klass("MarkScene"),field=fieldOf(cls,"songCover");
        if(!sprite||!field)return false;
        resultSprite.reset(sprite);
        field_static_set_value(field,sprite);
        return stat<Obj>(cls,"songCover")==sprite;
    }
    bool openResult(){
        if(!custom||!blockScores(true))return false;
        Obj manager=class_from_name(core,"UnityEngine.SceneManagement","SceneManager");
        if(!manager||!loadArt()){releaseArt();LOG("Result cover unavailable");return false;}
        Obj textures=stat<Obj>(klass("RuntimeTextureManager"),"Instance");
        if(textures)toggle(textures,true);
        setThresholds({});
        set(clockClass,"mIsPlaying",false);
        set(clockClass,"isAnimEnd",true);
        set(pauseClass,"isPausing",true);
        set(command,"Auto",oldAuto);set(command,"NoSubmit",true);
        int mode[2]={1,0};void *args[]={string_new("NUI1Mark"),mode};
        bool ok=false;call(manager,nullptr,"LoadScene",2,args,14,&ok);
        if(!ok){
            set(clockClass,"mIsPlaying",true);set(clockClass,"isAnimEnd",false);
            releaseArt();return false;
        }
        resultSeen=false;resultsAt=nowSec();
        LOG("Opening native Custom results, saves blocked");
        return true;
    }
    bool paused(){return stat<bool>(pauseClass,"isPausing");}
    void clear(){
        setThresholds({});
        if(audio()){
            volume(audio(),1);
            set(command,"Speed",baseSpeed);set(command,"Auto",oldAuto);set(command,"Bleed",oldBleed);
        }
        if(state!=Inactive)set(command,"NoSubmit",oldNo);
        releaseArt();coverPng.clear();
        blockScores(false);
        audio.reset();clock.reset();pause.reset();judge.reset();notes.reset();
        times.clear();views.clear();state=Inactive;
    }
    int leave(){
        setThresholds({});
        Obj actions=scene(klass("PlayingActions"));
        if(!actions||!act(actions,"Return")){
            canvas(true);state=Fault;return Fault;
        }
        set(clockClass,"mIsPlaying",false);set(pauseClass,"isPausing",false);
        clear();return Inactive;
    }
    int fail(const char *why){
        setThresholds({});
        LOG("Stopped special round: %s",why);
        if(pause()&&!paused())act(pause(),"_trigger");
        state=Fault;return Fault;
    }
    bool begin(Obj tm,Obj src,Obj p,Obj j,Obj ls,List n){
        judgeField=class_get_field_from_name(notesClass,"Judge");
        timeField=class_get_field_from_name(notesClass,"Time");
        trashField=class_get_field_from_name(notesClass,"TrashCounter");
        if(!judgeField||!timeField||!trashField||!class_get_field_from_name(clockClass,"timeCur"))return false;
        if(!paused()&&!act(p,"_trigger"))return false;
        if(!paused()||!toggle(tm,false))return false;
        audio.reset(src);clock.reset(tm);pause.reset(p);judge.reset(j);notes.reset(ls);
        oldBleed=stat<bool>(command,"Bleed");oldAuto=stat<bool>(command,"Auto");
        bpm=stat<float>(chartClass,"BPM");
        baseSpeed=stat<float>(command,"Speed",1);
        if(!(baseSpeed>0&&baseSpeed<100))baseSpeed=1;
        set(command,"NoSubmit",true);set(command,"Auto",false);set(command,"Bleed",false);
        volume(src,0);act(src,"Pause");canvas(false);
        offset=stat<int>(chartClass,"Offset");local=stat<int>(chartClass,"DynamiteExtraOffset");
        delay=stat<int>(command,"ExtraOffset")+200+local;
        times.resize(n.n);views.assign(n.n,{});sorted=true;
        for(int i=0;i<n.n;i++){
            if(!n[i]||object_get_class(n[i])!=notesClass)return false;
            field_get_value(n[i],timeField,&times[i]);
            if(i&&times[i]<times[i-1])sorted=false;
            views[i].side=value<int>(n[i],"Direction")!=0;
            views[i].head=value<bool>(n[i],"isHold")||ref(n[i],"Sub");
            views[i].tail=value<bool>(n[i],"isHoldSub");
        }
        map={};timing={};first=0;last=n.n;position=0;tailAt=0;changed=true;
        state=Paused;
        LOG("Ready: %d events, %.2f seconds, native scroll %.2f, offsets %d %d %d",n.n,duration,baseSpeed,offset,delay,local);
        return true;
    }
    int writeClock(double t){
        set(clockClass,"timeCur",float(gameClock(map,t*1000,offset,delay,local)));
        return noteClock(map,t*1000,offset,delay,local);
    }
    void progress(double t){
        Obj image=ref(stat<Obj>(controller,"placeHolder"),"SongProgress");
        Obj tr=image?call(component,image,"get_transform"):nullptr;
        int axis=0;float width=960*bound(t/duration,0,1);void *args[]={&axis,&width};
        act(tr,"SetSizeWithCurrentAnchors",2,args);
    }
    void draw(List n,int now,bool reset,bool preview){
        bool stale=reset;
        int span=travelTime(0,map.commandSpeed)+4;
        int left=sorted?lowerNote(times.data(),n.n,(now-span)/map.scale):0;
        int right=sorted?lowerNote(times.data(),n.n,(now+span)/map.scale):n.n;
        for(int i=reset?0:first;i<(reset?n.n:last);i++){
            NoteView &v=views[i];
            if(v.head||v.tail){
                if(v.head&&(reset||(preview&&(v.time<now||v.time>now+v.travel)))){
                    showNote(n[i],false);showNote(ref(n[i],"Sub"),false);stale=true;
                }
                continue;
            }
            if(reset||(v.shown&&(i<left||i>=right))){showNote(n[i],false);v.shown=0;}
        }
        if(stale)releaseRibbons();
        for(int i=left;i<right;i++){
            NoteView &v=views[i];if(v.head||v.tail)continue;
            int judged=0;field_get_value(n[i],judgeField,&judged);
            bool show=shouldShow(v,now,judged,preview);
            if(v.shown!=show){showNote(n[i],show);v.shown=show;}
        }
        first=left;last=right;
    }
    int boundary=-1;
    bool seek(double t,bool preview){
        if(!toggle(judge(),false))return false;
        List n(notes());if(n.n!=int(times.size())||!n.n)return false;
        Mapping m=mapping(opts,baseSpeed);
        // A preview owns the entire note state until playback resumes.
        // Only update crossed notes on consecutive seeks. A pause after live
        // play requires a full pass, since real judgments have changed.
        bool partial=preview&&sorted&&boundary>=0&&map.scale==m.scale&&map.commandSpeed==m.commandSpeed;
        map=m;set(command,"Speed",float(m.commandSpeed));
        position=bound(t,0,duration);int now=writeClock(position);
        int cut=lowerNote(times.data(),n.n,(now-.5)/m.scale);
        float zero=0;
        for(int i=partial?std::min(boundary,cut):0;i<(partial?std::max(boundary,cut):n.n);i++){
            int tt=int(round(times[i]*m.scale)),result=tt<now?3:0;
            views[i].time=tt;views[i].travel=travelTime(views[i].side,m.commandSpeed);
            field_set_value(n[i],timeField,&tt);field_set_value(n[i],judgeField,&result);
            field_set_value(n[i],trashField,&zero);
        }
        draw(n,now,!partial,preview);boundary=preview?cut:-1;
        Obj playback=stat<Obj>(controller,"placeHolder");
        assign(playback,"oldTime",now);assign(playback,"maxDelta",0);progress(position);
        if(preview){changed=true;return true;}
        Cutoffs limits=cutoffs(opts.dynamix,bpm,tier);
        if(!setThresholds(opts.dynamix?limits:Cutoffs{}))return false;
        LOG("Timing %s, BPM %.2f tier %d, cutoffs %d/%d/%d",opts.dynamix?"Dynamix":"Dynamite",bpm,tier,limits.perfect,limits.good,limits.miss);
        if(!act(judge(),"Start"))return false;
        Obj algo=ref(judge(),"Algo");
        Obj f=algo?class_get_field_from_name(object_get_class(algo),"PossibleNoteIndexRange"):nullptr;
        int range[]={sorted?lowerNote(times.data(),n.n,(now-limits.miss+.5)/m.scale):0,0};
        if(!f)return false;
        field_set_value(algo,f,range);
        for(auto name:{"mP","mG","mM","Combo","MaxCombo"})set(controller,name,0);
        for(auto name:{"refreshMaxCombo","refreshPerfect","refreshGood"})set(controller,name,true);
        set(controller,"HP",1.f);set(clockClass,"isAtFinalNote",false);set(clockClass,"isAnimEnd",false);
        changed=false;return toggle(judge(),true);
    }
    void settings(float *x){
        opts={bound(x[1],.5,2),bound(x[3],.5,2),bound(x[2],.5,3),1,1,int(x[8]>0)};
        tier=x[9]>=1&&x[9]<=6?int(x[9]):0;
    }
    int pauseRound(){
        if(!paused())act(pause(),"_trigger");
        if(!paused())return fail("Pause not available");
        set(command,"Auto",false);canvas(false);state=Paused;return state;
    }
    int tick(int event,float *x){
        if(state==ResultView){
            Obj result=scene(klass("UI1MarkView"));
            if(result&&(!resultSeen||!stat<bool>(clockClass,"mIsPlaying"))){
                if(!resultSeen)LOG("Native result view ready");
                resultSeen=true;
                if(event==10)act(result,"Back");
                return ResultView;
            }
            if(scene(mapClass)||scene(klass("HomeController"))||scene(klass("UI1TitleScreen"))){
                set(pauseClass,"isPausing",false);set(clockClass,"isAnimEnd",false);
                clear();return Inactive;
            }
            if(resultSeen&&stat<bool>(clockClass,"mIsPlaying")){
                LOG("Custom Retry detected");
                // Retry can reuse the same Instances list. Reattach without letting
                // the old round write any results or compound the scroll speed.
                set(command,"Speed",baseSpeed);set(command,"Auto",oldAuto);set(command,"Bleed",oldBleed);
                releaseArt();launch=nowSec();departed=true;state=Waiting;
                return Waiting;
            }
            if(nowSec()-resultsAt>12&&!resultSeen){
                set(clockClass,"mIsPlaying",true);set(clockClass,"isAnimEnd",false);
                state=Summary;releaseArt();
            }else return ResultView;
        }
        if(event==10)return leave();
        if(state==Waiting){
            if(externalMode()){clear();return Inactive;}
            if(!departed){
                if(scene(mapClass)){
                    if(nowSec()-launch>8){clear();return Inactive;}
                    return Waiting;
                }
                departed=true;
            }
            if(scene(klass("HomeController"))||scene(klass("UI1TitleScreen"))||scene(mapClass)){clear();return Inactive;}
            if(nowSec()-launch>35)return fail("Loading timed out");
            if(!stat<bool>(clockClass,"mIsPlaying"))return Waiting;
            Obj tm=scene(clockClass),j=scene(judgeClass),p=scene(pauseClass),src=stat<Obj>(controller,"audioSource");
            Obj ls=stat<Obj>(notesClass,"Instances");List n(ls);
            if(!tm||!p||!j||!src||!n.n||!ref(j,"Algo"))return Waiting;
            if(!begin(tm,src,p,j,ls,n))return fail("Cannot enter practice");
            boundary=-1;
        }
        if(state==Fault)return Fault;
        if(!stat<bool>(clockClass,"mIsPlaying")||stat<Obj>(notesClass,"Instances")!=notes()){
            if(scene(mapClass)||scene(klass("HomeController"))){clear();return Inactive;}
            return fail("Chart changed");
        }
        if(event==7||event==8){
            if(state!=Paused&&state!=Summary&&!(event==7&&state==Playing))return -1;
            Settings prev=opts;settings(x);
            if(event==8){
                if(custom||!seek(x[0],true))return fail("Preview unavailable");
            }else{
                bool reset=changed||fabs(position-x[0])>.05||state!=Paused||prev.rate!=opts.rate||prev.window!=opts.window||prev.flow!=opts.flow||prev.dynamix!=opts.dynamix||x[10]>0;
                if(reset&&!seek(x[0],false))return fail("Chart could not reset");
                if(paused())act(pause(),"_trigger");
                if(paused())return fail("Resume unavailable");
                set(command,"Auto",oldAuto);act(audio(),"Pause");
                state=Playing;timing={};tailAt=0;position=x[0];
                LOG("Playing: %.2fx flow %.2fx window %.2fx at %.2fs",opts.rate,opts.flow,opts.window,position);
            }
        }else if(event==9&&state==Playing){
            pauseRound();
        }else if(state==Playing){
            double now=nowSec();
            if(paused()&&!tailAt)pauseRound();
            else if(x[0]>=0){
                if(!timing.stamp)timing={now,position,0};
                if(x[1]>0&&custom&&!tailAt)tailAt=now;
                position=tailAt?duration+(now-tailAt)*opts.rate:advance(&timing,now,x[0],opts.rate);
                int v=writeClock(position);
                {
                    List n(notes());if(n.n!=int(times.size()))return fail("Notes changed");
                    draw(n,v,false,false);
                }
                if(now>=progressTime){progress(position);progressTime=now+.06;}
                if(tailAt&&now>tailAt+.45){
                    if(pauseRound()!=Paused)return Fault;
                    state=openResult()?ResultView:Summary;
                }
            }
        }
        x[0]=float(position);x[1]=baseSpeed;x[2]=oldAuto?1:0;
        if(state==Summary){
            x[3]=stat<int>(controller,"mP");x[4]=stat<int>(controller,"mG");x[5]=stat<int>(controller,"mM");
            x[6]=stat<int>(controller,"MaxCombo");
            x[7]=unbox<int>(call(controller,nullptr,"get_Score"),-1);
        }
        return state;
    }
};
static Attempt run;
static int step(int event,int arg,float *x){
    if(run.state!=Inactive)return run.tick(event,x);
    if(event>=7&&event!=11)return Inactive;
    // Playback flags and AudioSource survive a normal pause -> Return.
    // Check for a live selection scene even when those statics are stale.
    Obj v=scene(mapClass),list=songList(v);
    if(!v||!list||!ref(list,"ItemList")||scene(klass("UI1SettingsPanel")))return event?-1:Inactive;
    bool ok=true;
    if(event==1)ok=sortRows(v,order==0?1:order>0?-1:0);
    if(event==2)ok=selectSong(v,arg);
    if(event==3){Obj scroll=ref(ref(v,"Refs"),"SongListScroller");act(scroll,"StopMovement");float p=1-x[0];void *a[]={&p};act(scroll,"set_verticalNormalizedPosition",1,a,12);}
    if(event==4)ok=act(list,"SnapBack");
    if(event==5){order=0;ok=act(v,"RefreshSongList");}
    if(event==11){
        List labels(ref(v,"OrderDisps")),comparisons(ref(v,"OrdCompares")),items(ref(list,"ItemList"));
        int currentOrder=value<short>(v,"OrdState",-1);
        int desired=labels.n?(currentOrder+1)%labels.n:-1;
        Obj display=ref(v,"OrdDisp");
        LOG("Order %d to %d labels=%d compares=%d",currentOrder,desired,labels.n,comparisons.n);
        bool knownDefault=sortedList==items[0]||currentOrder==0;
        bool fast=currentOrder>=0&&labels.n>1&&labels.n==comparisons.n&&labels[desired]&&display&&knownDefault;
        if(fast&&sortRows(v,0,desired)){
            void *text[]={labels[desired]};
            ok=act(display,"set_text",1,text,14)&&assign(v,"OrdState",short(desired));
        }else{
            order=0;sortedList=nullptr;ok=act(v,"NextOrder");LOG("Order via game rebuild");
        }
    }
    if(event==6){
        if(externalMode()||!current(v)||arg!=activeIndex(v)||arg!=value<int>(list,"ActiveIndex",-1)||
           int(x[4])!=value<int>(v,"<DifficultyIndex>k__BackingField",-1)||pp(v)||!(x[0]>0&&x[0]<86400))return -1;
        run.settings(x);run.custom=x[5]>0;run.duration=x[0];
        run.oldNo=stat<bool>(command,"NoSubmit");
        if(!set(command,"NoSubmit",true))return -1;
#if defined(__aarch64__)
        if(!blockScores(true)){set(command,"NoSubmit",run.oldNo);return -1;}
#endif
        run.launch=nowSec();run.departed=false;run.state=Waiting;
        if(!act(list,"ActiveConfirm")){run.clear();return -1;}
        return Waiting;
    }
    x[0]=activeIndex(v);x[1]=order;x[2]=current(v)!=nullptr;x[3]=0;
    x[4]=value<int>(v,"<DifficultyIndex>k__BackingField",-1);x[5]=pp(v);
    x[6]=1.f-unbox<float>(get(ref(ref(v,"Refs"),"SongListScroller"),"get_verticalNormalizedPosition"),1.f);
    return ok?Select:-1;
}
