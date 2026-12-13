#include <assert.h>
#include <string.h>
#include "launch.h"

int main(void){
 assert(practiceOnReturn(1,1,0)&&!practiceOnReturn(1,0,1));
 assert(!practiceOnReturn(0,1,0)&&practiceOnReturn(0,0,1));
 assert(chartLevel("0")==0&&chartLevel("15+")==15&&chartLevel(" 17\r")==17);
 assert(chartLevel("?")==-1&&chartLevel("")==-1&&chartLevel("-1")==-1);
 assert(chartLevel(0)==-1&&chartLevel("2?")==-1&&chartLevel("999999999999")==-1);
 // A fresh Single Play launch, then a deliberately slow game load.
 assert(decideLaunch(1,0,0,0,0,0,0,0,1)==WaitForScene);
 assert(decideLaunch(1,0,0,0,0,1,1,0,2)==AttachToPlay);
 assert(decideLaunch(1,0,0,0,1,0,0,0,50)==WaitForScene);
 assert(decideLaunch(1,0,0,0,0,1,0,0,50)==WaitForScene);
 assert(decideLaunch(1,0,0,0,0,1,1,0,51)==AttachToPlay);
 // No scene, result, or load after the grace period.
 assert(decideLaunch(1,0,0,0,0,0,0,0,34.99)==WaitForScene);
 assert(decideLaunch(1,0,0,0,0,0,0,0,35)==ReleaseAttempt);
 assert(decideLaunch(1,0,0,0,0,0,1,0,35)==ReleaseAttempt);
 // Custom keeps protection on results and can attach on native Retry.
 assert(decideLaunch(0,1,0,1,0,1,1,0,180)==WaitForScene);
 assert(decideLaunch(0,1,0,0,0,0,0,0,180)==WaitForScene);
 assert(decideLaunch(0,1,0,0,0,1,1,0,182)==AttachToPlay);
 assert(decideLaunch(0,1,0,0,0,1,1,2,182)==RejectStake);
 // Exhaustively vary origin, mode, results, load and playback signals.
 for(unsigned i=0;i<512;i++){
  int departed=i&1,loaded=i&2,away=i&4,result=i&8,loading=i&16;
  int clock=i&32,playing=i&64,cost=i&128;
  double age=i&256?300:2;
  LaunchDecision a=decideLaunch(departed,loaded,away,result,loading,clock,playing,cost,age);
  if(away)assert(a==ReleaseAttempt);
  if(!away&&result)assert(a==WaitForScene);
  if(!away&&!loaded&&!departed)assert(a==WaitForScene);
  if(a==AttachToPlay)assert((loaded||departed)&&!away&&!result&&playing&&clock&&!cost);
  if((loaded||departed)&&!away&&!result&&playing&&clock)
   assert(a==(cost?RejectStake:AttachToPlay));
 }
 char name[]=".export-12345678-1234-5678-9ABC-0123456789Ab";
 assert(stagingName(name));
 assert(stagingName(".import-ABC12345-2222-33a3-4B44-555555555555"));
 assert(!stagingName(0)&&!stagingName(".export-"));
 assert(!stagingName(".import-ABC12345-2222-33a3-4B44-555555555555/extra"));
 assert(!stagingName(".export-ABC12345-2222-33a3-4B44-555555555555.zip"));
 for(unsigned i=0;i<strlen(name);i++){
  char c=name[i];
  name[i]='!'; assert(!stagingName(name));
  name[i]=0; assert(!stagingName(name));
  name[i]=c;
 }
 return 0;
}
