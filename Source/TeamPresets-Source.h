// Consecutive player ranks, with extra players assigned to the earlier teams.
static int TeamPresetForRank(int rank,int count,int teams){
 if(rank<0||rank>=count||teams<2||teams>4||teams>count)return 0;
 int base=count/teams,extra=count%teams;
 for(int team=0;team<teams;++team){int size=base+(team<extra?1:0);if(rank<size)return team+1;rank-=size;}return 0;
}
