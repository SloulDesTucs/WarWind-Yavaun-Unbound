#include <windows.h>
#include <stdio.h>
#include "RacePresets-Logic.h"
static int checks;static void Check(bool ok,const char*m){++checks;if(!ok){printf("FAIL %s\n",m);ExitProcess(1);}}
int main(){
 for(int n=0;n<=9;++n)for(int c=-1;c<=RacePresetCount;++c){
  bool allowed=RacePresetAllowed(c,n);
  if(n<4||n>8||c<0||c>=RacePresetCount){Check(!allowed,"invalid input rejected");continue;}
  int kind=racePresets[c].kind;Check(allowed==((kind!=3||n==6)&&(kind!=4||n==8)),"map-size restrictions");
  if(!allowed)continue;int sizes[5]={},races[5]={};
  for(int p=0;p<n;++p){int r=RacePresetRace(c,p,n),t=RacePresetTeam(c,p,n);Check(r>=0&&r<=4&&t>=0&&t<=4,"valid assignment");++sizes[t];++races[r];if(c==0)Check(r==4&&t==0,"None resets");}
  if(c){Check(RacePresetRace(c,0,n)==racePresets[c].races[0],"first named race assigned to Player 1");if(kind<=2)Check(sizes[1]==(n+1)/2&&sizes[2]==n/2,"balanced two teams");else for(int t=1;t<=RacePresetTeamCount(c);++t)Check(sizes[t]==2,"two players per faction team");}
  if(c){
   // Once a race block ends, it must not reappear later in the preset.
   bool seen[5]={};int previous=-1;
   for(int p=0;p<n;++p){int race=RacePresetRace(c,p,n);if(race!=previous){Check(!seen[race],"each race forms one consecutive block");seen[race]=true;previous=race;}}
  }
  if(kind==1&&n==6)Check(races[2]==2&&races[1]==2&&races[3]==1&&races[0]==1,"six-player faction composition retained");
 }
 const int eight[8]={2,2,3,3,1,1,0,0};
 for(int p=0;p<8;++p)Check(RacePresetRace(1,p,8)==eight[p],"requested eight-player race blocks");
 const int six[6]={2,2,3,1,1,0};
 for(int p=0;p<6;++p)Check(RacePresetRace(1,p,6)==six[p],"six-player race blocks");
 const int expected[4]={2,3,1,0};for(int c=1;c<=4;++c)for(int n=4;n<=8;n+=2)Check(RacePresetRace(c,0,n)==expected[c-1],"all four mixed player viewpoints");
 Check(RacePresetRace(5,0,4)==2&&RacePresetRace(6,0,4)==1&&RacePresetRace(7,0,4)==3&&RacePresetRace(8,0,4)==0,"reversed duels");
 const int preference[4][2]={{1,6},{0,4},{3,7},{2,5}};
 for(int n=4;n<=8;++n)for(int c=1;c<RacePresetCount;++c){
  if(!RacePresetAllowed(c,n))continue;int colours[8],seen[4]={};bool used[8]={};
  Check(RacePresetColours(c,n,colours),"preset colours assigned");
  for(int p=0;p<8;++p){Check(colours[p]>=0&&colours[p]<8&&!used[colours[p]],"all slot colours unique");used[colours[p]]=true;
   if(p<n){int race=RacePresetRace(c,p,n),occurrence=seen[race]++;if(occurrence<2)Check(colours[p]==preference[race][occurrence],"race preferred colours reserved before fallback");}
  }
 }
 int unchanged[8]={9,9,9,9,9,9,9,9};Check(!RacePresetColours(0,8,unchanged)&&unchanged[0]==9,"None preserves existing colours");
 const int expectedColours[8]={3,7,2,5,0,4,1,6};int assigned[8];RacePresetColours(1,8,assigned);for(int i=0;i<8;++i)Check(assigned[i]==expectedColours[i],"requested mixed-alliance colours");
 printf("PASS %d preset checks\n",checks);
}
