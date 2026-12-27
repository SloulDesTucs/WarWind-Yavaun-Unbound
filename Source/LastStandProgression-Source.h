// Deterministic integer progression. Reconstructed from completed wave count on load.
struct LastStandWavePlan {int groups,units,interval;};
static LastStandWavePlan LastStandPlan(int wave,int baseGroups,int baseUnits,int baseInterval,bool progressive){
 int scale=10000,interval=baseInterval;
 if(progressive)for(int step=0;step<wave-1;++step){
  int factor=step<14?130+step*5:200;
  scale=scale*factor/100;if(scale>640000)scale=640000;
  interval=interval*90/100;if(interval<60)interval=60;
  if(scale==640000&&interval==60)break;
 }
 int groups=baseGroups*scale/10000,units=baseUnits*scale/10000;
 if(groups>8)groups=8;if(units>64)units=64;
 LastStandWavePlan plan={groups,units,interval};return plan;
}
