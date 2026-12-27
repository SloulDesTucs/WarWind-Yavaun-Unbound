// Races: Tha'Roon=0, Obblinox=1, Eaggra=2, Shama'Li=3, Random=4.
struct RacePresetSpec { int kind; int races[6]; const char* name; };
static const RacePresetSpec racePresets[]={
 {0,{4,4,4,4,4,4},"None"},
 {1,{2,3,1,0},"Eaggra & Shama'Li vs. Obblinox & Tha'Roon"},
 {1,{3,2,0,1},"Shama'Li & Eaggra vs. Tha'Roon & Obblinox"},
 {1,{1,0,2,3},"Obblinox & Tha'Roon vs. Eaggra & Shama'Li"},
 {1,{0,1,3,2},"Tha'Roon & Obblinox vs. Shama'Li & Eaggra"},
 {2,{2,1},"Eaggra vs. Obblinox"},
 {2,{1,2},"Obblinox vs. Eaggra"},
 {2,{3,0},"Shama'Li vs. Tha'Roon"},
 {2,{0,3},"Tha'Roon vs. Shama'Li"},
 {3,{2,3,1,1,0,0},"Eaggra & Shama'Li vs. Obblinox vs. Tha'Roon (2v2v2)"},
 {3,{3,2,0,0,1,1},"Shama'Li & Eaggra vs. Tha'Roon vs. Obblinox (2v2v2)"},
 {3,{1,1,0,0,2,3},"Obblinox vs. Tha'Roon vs. Eaggra & Shama'Li (2v2v2)"},
 {3,{0,0,1,1,3,2},"Tha'Roon vs. Obblinox vs. Shama'Li & Eaggra (2v2v2)"},
 {4,{2,3,1,0},"Eaggra / Shama'Li / Obblinox / Tha'Roon (2v2v2v2)"},
 {4,{3,2,0,1},"Shama'Li / Eaggra / Tha'Roon / Obblinox (2v2v2v2)"},
 {4,{1,0,2,3},"Obblinox / Tha'Roon / Eaggra / Shama'Li (2v2v2v2)"},
 {4,{0,1,3,2},"Tha'Roon / Obblinox / Shama'Li / Eaggra (2v2v2v2)"},
};
static const int RacePresetCount=sizeof(racePresets)/sizeof(racePresets[0]);
static bool RacePresetAllowed(int choice,int count){
 if(count<4||count>8||choice<0||choice>=RacePresetCount)return false;
 int kind=racePresets[choice].kind;return (kind!=3||count==6)&&(kind!=4||count==8);
}
static int RacePresetTeamCount(int choice){return choice<=0||choice>=RacePresetCount?0:racePresets[choice].kind==3?3:racePresets[choice].kind==4?4:2;}
static int RacePresetTeam(int choice,int rank,int count){
 if(!RacePresetAllowed(choice,count)||rank<0||rank>=count||choice==0)return 0;
 return racePresets[choice].kind>=3?rank/2+1:rank<(count+1)/2?1:2;
}
static int RacePresetRace(int choice,int rank,int count){
 if(!RacePresetAllowed(choice,count)||rank<0||rank>=count||choice==0)return 4;
 const RacePresetSpec& spec=racePresets[choice];
 int half=(count+1)/2,team=RacePresetTeam(choice,rank,count),local=team==1?rank:rank-half;
 if(spec.kind==1){
  // Keep the existing six-player composition: Eaggra and Obblinox are repeated.
  int first=spec.races[team==1?0:2],second=spec.races[team==1?1:3];
  int size=team==1?half:count-half;
  int firstCount=size==3?((first==2||first==1)?2:1):(size+1)/2;
  return local<firstCount?first:second;
 }
 if(spec.kind==2)return spec.races[team-1];
 if(spec.kind==3)return spec.races[rank];
 return spec.races[rank/2];
}

// Colour indices: Red=0, Purple=1, Blue=2, Green=3, Yellow=4,
// Cyan=5, Magenta=6, Teal=7. Reserve every race's preferred pair before
// assigning spare colours to its third/fourth players in single-race teams.
static bool RacePresetColours(int choice,int count,int* colours){
 if(choice==0||!RacePresetAllowed(choice,count))return false;
 const int preferred[4][2]={{1,6},{0,4},{3,7},{2,5}};
 const int fallback[8]={2,5,3,7,4,0,1,6};
 int seen[4]={};bool used[8]={};
 for(int i=0;i<8;++i)colours[i]=-1;
 for(int i=0;i<count;++i){int race=RacePresetRace(choice,i,count),occurrence=seen[race]++;if(occurrence<2){int colour=preferred[race][occurrence];colours[i]=colour;used[colour]=true;}}
 for(int i=0;i<8;++i)if(colours[i]<0)for(int j=0;j<8;++j)if(!used[fallback[j]]){colours[i]=fallback[j];used[fallback[j]]=true;break;}
 return true;
}
