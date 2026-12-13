#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <assert.h>
#include "mapcheck.h"
static int test(double tempo,double t,double offset,double *seconds){
 DTNote n={.lane=1,.id=1,.time=t,.kind=1};
 DTMap map={.notes=&n,.count=1,.capacity=1,.bar=1,.tempo=tempo,.shift=offset,.last=t>0?t:0};
 return mapComplete(&map,seconds);
}
int main(void){
 double seconds=0;
 assert(test(60,90,-1,&seconds)&&seconds==96);
 assert(test(37.5,-.125,.1,NULL));
 assert(!test(.001,40,0,NULL));
 assert(!test(.001,40,0,&seconds));
 assert(!test(.001,-40,0,NULL));
 assert(!test(.001,0,-40,NULL));
 assert(!test(.001,3,3,NULL));
 assert(!test(0,1,0,NULL));
 assert(!test(60,NAN,0,NULL));
 assert(!test(60,0,INFINITY,NULL));
 DTNote notes[]={{.lane=1,.id=4,.time=1,.kind=3,.sub=10},{.lane=1,.id=10,.time=4,.kind=4}};
 DTMap map={.notes=notes,.count=2,.capacity=2,.bar=1,.tempo=45,.last=4};
 assert(mapComplete(&map,NULL));
 notes[1].used=0; notes[1].time=0;
 assert(!mapComplete(&map,NULL));
 return 0;
}
