// Evaluate only outside the selection view and outside active gameplay.
// A Custom result can stay open indefinitely. Retry still owns that attempt.
typedef enum { WaitForScene, AttachToPlay, ReleaseAttempt, RejectStake } LaunchDecision;
// Restore a pending Practice request only on the Single Play list. Returning
// through another mode must never carry a previous selection into that mode.
static inline int practiceOnReturn(int custom,int before,int current){
 return custom?before:current;
}
// A '?' or an empty level is unknown. Keep 0 valid, allow the conventional
// '15+' notation and reject overflow before converting text from a chart.
static inline int chartLevel(const char *s){
 if(!s)return -1;
 while(*s==' '||*s=='\t')s++;
 if(*s<'0'||*s>'9')return -1;
 int n=0;
 do{
  n=n*10+(*s++-'0');
  if(n>=100000)return -1;
 }while(*s>='0'&&*s<='9');
 if(*s=='+')s++;
 while(*s==' '||*s=='\t'||*s=='\r')s++;
 return *s?-1:n;
}
static inline LaunchDecision decideLaunch(int departed,int loaded,int external,
        int result,int loading,int clock,int playing,int pp,double age){
 if(external)return ReleaseAttempt;
 if(result)return WaitForScene;
 if(!departed&&!loaded)return WaitForScene;
 // mIsPlaying can remain true after the native play scene has gone away.
 if(!loaded&&age>=35&&!clock&&!loading)return ReleaseAttempt;
 if(!clock||!playing)return WaitForScene;
 if(pp>0)return RejectStake;
 return AttachToPlay;
}

// Only Lab's UUID staging folders are eligible for cleanup on a later boot.
static inline int stagingName(const char *s){
 if(!s)return 0;
 const char *a=".import-",*b=".export-";
 int import=1,exporting=1;
 for(int i=0;i<8;i++){
  if(!s[i])return 0;
  if(s[i]!=a[i])import=0;
  if(s[i]!=b[i])exporting=0;
 }
 if(!import&&!exporting)return 0;
 for(int i=0;i<36;i++){
  char c=s[i+8];
  if(i==8||i==13||i==18||i==23){if(c!='-')return 0;}
  else if(!(c>='0'&&c<='9')&&!(c>='A'&&c<='F')&&!(c>='a'&&c<='f'))return 0;
 }
 return !s[44];
}
