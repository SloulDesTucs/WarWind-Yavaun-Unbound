#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
struct Point{short x,y;};
static U8*Thing(int id){return(U8*)(0x5044a0+124*id);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32 Flags(U8*p){return*(U32*)(p+16);}static Point Pos(int id){return*(Point*)(Thing(id)+4);}
static int Abs(int x){return x<0?-x:x;}static bool Near(Point a,Point b,int n){return Abs(a.x-b.x)<=n&&Abs(a.y-b.y)<=n;}static bool Inside(Point p){return(unsigned)p.x<192&&(unsigned)p.y<192;}static int Distance(Point a,Point b){return(a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y);}
static bool Worker(int id){int t=Thing(id)[0];return t==13||t==14||t==23||t==24||t==33||t==34||t==43||t==44;}
static bool playback,eligible=true,internalOrder;static bool visible[2048];static bool insightResearchDone;static bool InsightResearched(int){return insightResearchDone;}
static bool Eligible(){return eligible;}static bool WallReplayPlayback(){return playback;}static bool GoalSpotted(int,int id){return visible[id];}static bool GoalAllied(int a,int b){return a==b||(a==1&&b==2)||(a==2&&b==1);}
static bool fogVisible=true;
static int Native(U32 fn,int id,int=0,int=0,int=0){if(fn==0x42aa9c)return fogVisible;return*(U8*)(0x544122+(Thing(id)[24]-1)*257);}
static int calls,observed,actor,action,arg,tile;static bool recordedLocal;
static int ReplayObserve(int context,int,int,int,int){++observed;recordedLocal=context==1&&!internalOrder;return 0;}
extern "C" __declspec(naked) void OriginalAction(){__asm{mov actor,edx
 mov action,ebx
 mov arg,ecx
 mov eax,[esp+4]
 mov tile,eax
 inc calls
 ret 4}}
#define AUTOCAST_FIXTURE
#include "Autocast-Source.h"
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static void UnitAt(int id,int type,int owner,int x,int y){U8*t=Thing(id);t[0]=type;t[1]=2;t[24]=owner;*(U32*)(t+16)=0x80;Word(t,2)=id;*(Point*)(t+4)={(short)x,(short)y};Word(Unit(id),0)=id;Word(Unit(id),16)=100;Unit(id)[18]=100;Unit(id)[28]=8;Unit(id)[39]=63;visible[id]=true;}
static void Reset(int spell=3,unsigned modes=1){memset((void*)0x4ea7a0,0,255*120);memset((void*)0x5044a0,0,2048*124);memset((void*)0x544100,0,8*257);memset(visible,0,sizeof(visible));memset(autocastReserved,0,sizeof(autocastReserved));AutocastReset();AutocastControl.enabled=1;*(U32*)0x65c000=0x57494445;*(U8*)0x650000=0;*(U8*)0x4b342c=1;playback=false;eligible=true;insightResearchDone=false;fogVisible=true;internalOrder=false;calls=observed=0;UnitAt(1,18,1,50,50);AutocastControl.units[1].actor=1;AutocastControl.units[1].owner=1;AutocastControl.units[1].type=18;AutocastControl.units[1].modes[spell]=modes;}
int main(){if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 for(int type=0;type<=70;++type)*(U8*)(0x4b3c38+type*32)=type==12?1:7;
 for(int s=0;s<20;++s){*(U8*)(0x4b63ee+s*18)=30;*(U8*)(0x4b63ef+s*18)=7;}*(U8*)(0x4b63ef+3*18)=4;*(U8*)(0x4b63ef+12*18)=1;*(U8*)(0x4b63ef+2*18)=3;*(U8*)(0x4b63ef+10*18)=255;
 Reset();AutocastTick(32);Check(calls==1&&actor==1&&action==53&&arg==0&&tile==50+50*192,"self buff dispatches native spell command at own tile");Check(observed==1&&recordedLocal&&!internalOrder,"automatic native cast records as local replay input");AutocastTick(32);AutocastTick(40);Check(calls==1,"repeat/frozen ticks and cooldown do not spam cast");
 Reset();Thing(1)[27]=5;AutocastTick(32);Check(!calls,"any existing buff prevents self overwrite");
 Reset(3,2);UnitAt(2,28,2,52,50);UnitAt(3,23,1,51,50);AutocastTick(32);Check(calls==1&&tile==52+50*192,"military mode targets mutual ally, excludes own workers and caster");
 Reset(3,4);UnitAt(2,24,2,52,50);AutocastTick(32);Check(calls==1&&tile==52+50*192,"worker mode includes allied specialists");
 Reset(18,4);*(U8*)0x544122=3;UnitAt(1,50,1,50,50);AutocastControl.units[1].type=50;UnitAt(2,43,1,52,50);fogVisible=false;visible[2]=false;AutocastTick(32);Check(calls==1&&action==68&&tile==52+50*192,"Personal Vision Quest reaches own worker without fog or detection lookup");
 Reset(18,4);*(U8*)0x544122=3;UnitAt(1,50,1,50,50);AutocastControl.units[1].type=50;UnitAt(2,44,1,52,50);Thing(2)[27]=6;fogVisible=false;AutocastTick(32);Check(!calls,"Personal Vision Quest preserves existing worker buff");
 Reset(3,4);UnitAt(2,23,3,51,50);AutocastTick(32);Check(!calls,"buff never targets enemy worker");
 Reset(3,2);UnitAt(2,28,1,55,50);AutocastTick(32);Check(!calls,"native cast range restricts vision-range target");
 Reset(3,2);UnitAt(2,28,2,52,50);visible[2]=false;fogVisible=false;AutocastTick(32);Check(!calls,"unseen allied targets are rejected");
 Reset();visible[1]=false;AutocastTick(32);Check(calls==1,"self buff does not require detecting own stealth");
 Reset(3,2);UnitAt(2,28,2,52,50);visible[2]=false;AutocastTick(32);Check(calls==1,"allied stealth does not prevent a visible buff target");
 Reset(2,2);UnitAt(2,28,3,53,50);visible[2]=false;AutocastTick(32);Check(!calls,"enemy stealth still prevents automatic debuffs");
 Reset(3,2);UnitAt(2,28,1,52,50);Unit(1)[28]=1;AutocastTick(32);Check(!calls,"caster own sight limits even team vision");
 Reset(3,2);UnitAt(2,28,1,52,50);Thing(2)[27]=2;AutocastTick(32);Check(!calls,"buff target with unrelated active buff is skipped");
 Reset();Unit(1)[18]=29;AutocastTick(32);Check(!calls,"mana cost is respected");
 Reset();Unit(1)[39]=0;AutocastTick(32);Check(!calls,"unlearned spell cannot auto cast");
 Reset();Unit(1)[21]=0x13;AutocastTick(32);Check(!calls,"training and work remain uninterrupted");
 Reset();playback=true;AutocastTick(32);Check(!calls,"playback relies on recorded casts without duplicate automation");
 Reset();*(U8*)0x650000=1;AutocastTick(32);Check(!calls,"no cast while tactical pause freezes simulation");
 Reset();*(U32*)0x65c000=0;AutocastTick(32);Check(!calls,"Enhanced UI is required");
 Reset();AutocastControl.enabled=0;AutocastTick(32);Check(!calls,"disabled UI protocol cannot automate");
 Reset();Thing(1)[24]=3;AutocastTick(32);Check(!calls&&!AutocastControl.units[1].actor,"ownership changes clear old preferences");
 Reset(3,2);UnitAt(2,28,1,52,50);UnitAt(3,20,1,51,50);AutocastControl.units[3]={3,1,20,{}};AutocastControl.units[3].modes[3]=2;Thing(3)[27]=Thing(1)[27]=6;AutocastTick(32);Check(calls==1,"two automated casters do not spend mana on the same pending target");AutocastTick(40);Check(calls==1,"pending target reservation survives later evaluation");
 Reset(9,7);*(U8*)0x544122=2;UnitAt(2,28,1,51,50);Thing(1)[27]=3;AutocastTick(32);Check(!calls,"self-only Land Vision cannot target other units");
 Reset(17,1);*(U8*)0x544122=3;insightResearchDone=true;UnitAt(1,50,1,50,50);AutocastControl.units[1].type=50;UnitAt(2,50,1,51,50);AutocastTick(32);Check(calls==1&&action==67&&tile==50+50*192,"self-only Insight auto-casts on the caster and ignores other Shama units");
 Reset(7,2);*(U8*)0x544122=1;UnitAt(2,12,1,51,50);AutocastTick(32);Check(!calls,"Blood Boil excludes leaders");
 Reset(2,2);UnitAt(2,28,3,53,50);AutocastTick(32);Check(calls==1&&action==52&&tile==53+50*192,"Fear targets visible enemy military");
 Reset(2,2);UnitAt(2,23,3,53,50);AutocastTick(32);Check(!calls,"debuff does not target workers");
 Reset(2,2);UnitAt(2,24,3,53,50);AutocastTick(32);Check(!calls,"debuff does not target specialists");
 Reset(2,2);UnitAt(2,28,2,53,50);AutocastTick(32);Check(!calls,"debuff does not target ally");
 Reset(2,2);UnitAt(2,28,3,53,50);UnitAt(3,28,2,55,50);AutocastTick(32);Check(!calls,"Fear avoids allied units in native area");
 Reset(2,2);UnitAt(2,28,3,53,50);UnitAt(3,23,3,55,50);AutocastTick(32);Check(!calls,"Fear avoids enemy workers in native area");
 Reset(2,2);UnitAt(2,28,3,53,50);Unit(2)[21]=4;AutocastTick(32);Check(!calls,"already frightened military is skipped");
 Reset(3,4);UnitAt(2,23,1,52,50);*(U32*)(Thing(2)+16)=4;AutocastTick(32);Check(!calls,"unhired own Inn worker is excluded");
 Reset(3,2);UnitAt(2,58,1,52,50);*(U32*)(Thing(2)+16)=4;AutocastTick(32);Check(!calls,"unhired Inn hero is excluded");
 Reset(3,4);UnitAt(2,23,2,52,50);*(U32*)(Thing(2)+16)=4;AutocastTick(32);Check(!calls,"unhired allied Inn worker is excluded");
 Reset(2,2);UnitAt(2,28,3,53,50);*(U32*)(Thing(2)+16)=4;AutocastTick(32);Check(!calls,"unhired enemy visitor is not automatically debuffed");
 Reset(3,4);UnitAt(2,23,1,52,50);*(U32*)(Thing(2)+16)=4;AutocastTick(32);*(U32*)(Thing(2)+16)=0x80;AutocastTick(40);Check(calls==1,"same worker becomes eligible immediately after hire");
 Reset();*(U32*)(Thing(1)+16)=4;AutocastTick(32);Check(!calls,"unhired spellcaster cannot automatically cast");
 Reset(2,2);UnitAt(2,28,3,53,50);UnitAt(3,28,3,55,50);*(U32*)(Thing(3)+16)=4;AutocastTick(32);Check(!calls,"Fear area avoids an unhired military visitor near its target");
 for(int race=0;race<4;++race)for(int s=0;s<20;++s){Reset();*(U8*)0x544122=race;int first=AutocastFirst(race);Check(AutocastKnown(1,s)==(s>=first&&s<first+AutocastCount(race)),"native learned bits map correctly for every faction and spell");}
 Reset(17,1);*(U8*)0x544122=3;insightResearchDone=false;UnitAt(1,51,1,50,50);AutocastControl.units[1].type=51;AutocastTick(32);Check(calls==1&&action==67,"Guru with learned Insight may self-autocast without research gate");
 Reset(17,1);*(U8*)0x544122=3;UnitAt(1,50,1,50,50);AutocastControl.units[1].type=50;Unit(1)[35]=31;AutocastTick(32);Check(!calls,"Insight autocast stops when all upgrades complete");
 puts("Native casts retain their original effects and costs; this fixture checks selection and dispatch, not a full match.");printf("PASS %d autocast policy/dispatch checks\n",checks);return 0;
}

