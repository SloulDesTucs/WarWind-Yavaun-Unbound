#include <windows.h>
#include <cstdio>
#include <cstring>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
struct Point{short x,y;};
static U8*Thing(int id){return(U8*)(0x5044a0+124*id);}static U16&Word(U8*p,int n){return*(U16*)(p+n);}static U8*Unit(int id){return(U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32 Flags(U8*p){return*(U32*)(p+16);}static Point Pos(int id){return*(Point*)(Thing(id)+4);}
static int Abs(int x){return x<0?-x:x;}static bool Near(Point a,Point b,int n){return Abs(a.x-b.x)<=n&&Abs(a.y-b.y)<=n;}static bool Inside(Point p){return(unsigned)p.x<192&&(unsigned)p.y<192;}static int Distance(Point a,Point b){return(a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y);}
static bool Worker(int id){int t=Thing(id)[0];return t==13||t==14||t==23||t==24||t==33||t==34||t==43||t==44;}
static bool playback,eligible=true,internalOrder;static bool visible[2048];
static bool Eligible(){return eligible;}static bool WallReplayPlayback(){return playback;}static bool GoalSpotted(int,int id){return visible[id];}static bool GoalAllied(int a,int b){return a==b||(a==1&&b==2)||(a==2&&b==1);}
static bool fogVisible=true;static int hoverResult;
static int Native(U32 fn,int id,int=0,int=0,int=0){if(fn==0x422598)return hoverResult;if(fn==0x42aa9c)return fogVisible;return*(U8*)(0x544122+(Thing(id)[24]-1)*257);}
static int calls,observed,actor,action,arg,tile;static bool recordedLocal;
static int ReplayObserve(int context,int,int,int,int){++observed;recordedLocal=context==1&&!internalOrder;return 0;}
extern "C" __declspec(naked) void OriginalAction(){__asm{mov actor,edx
 mov action,ebx
 mov arg,ecx
 mov eax,[esp+4]
 mov tile,eax
 inc calls
 ret 4}}
static bool WallMission(){return eligible;}
static Point clickPoint={20,20};static int hover;
static bool WallMouse(Point*p){*p=clickPoint;return true;}
static void WallLeavePlacement(){}
static void TacticsReplaceExisting(int){}
#include "Tactics-Source.h"
static int checks;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static void UnitAt(int id,int owner,int x,int y,int type=18){U8*t=Thing(id);t[0]=type;t[1]=2;t[24]=owner;Word(t,2)=id;*(Point*)(t+4)={(short)x,(short)y};Word(Unit(id),0)=id;Word(Unit(id),16)=100;Unit(id)[28]=8;visible[id]=true;}
static void Reset(){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);*(U8*)0x4b342c=1;*(U8*)0x650000=0;*(U8*)0x5440da=0;*(U8*)0x4b276c=*(U8*)0x4b276d=0;*(U16*)0x4b2640=1;for(int k=0;k<256;++k)((U8*)0x650200)[k]=k;UnitAt(1,1,20,20);UnitAt(2,2,25,20);UnitAt(3,3,22,20);eligible=true;playback=false;internalOrder=false;calls=observed=0;hoverResult=0;TacticsReset();}
int main(){if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 Reset();Check(TacticsAssign(1,2,0,{40,20}),"assign patrol");TacticsTick(16);Check(calls==1&&action==1&&arg==3,"patrol attacks hostile in sight");Thing(3)[1]=0;Unit(1)[21]=0;TacticsTick(32);Check(arg==0&&tile==40+20*192,"patrol resumes outward leg after combat");*(Point*)(Thing(1)+4)={40,20};Unit(1)[21]=0;TacticsTick(48);Check(tacticPlans[1].leg==1&&tile==20+20*192,"patrol returns to original position");*(Point*)(Thing(1)+4)={20,20};Unit(1)[21]=0;TacticsTick(64);Check(!tacticPlans[1].leg&&tile==40+20*192,"patrol loops indefinitely");
 Reset();Check(!TacticsAssign(1,1,3,{22,20}),"enemy guard target rejected");Check(TacticsAssign(1,1,2,{25,20}),"allied unit guard accepted");*(Point*)(Thing(2)+4)={30,20};Unit(2)[21]=1;TacticsTick(16);Check(arg==0&&tile==30+20*192,"moving guard target overrides nearby enemy");Unit(2)[21]=0;TacticsTick(40);Check(arg==3,"stationary guard engages nearby hostile");Thing(3)[1]=0;Unit(1)[21]=0;TacticsTick(56);Check(arg==0&&tile==30+20*192,"guard returns to target after combat");Thing(2)[24]=3;TacticsTick(72);Check(!tacticPlans[1].actor,"guard cancels on hostile ownership change");
 Reset();Thing(2)[1]=1;Check(TacticsAssign(1,1,2,{25,20}),"building guard accepted");Thing(2)[1]=3;Check(TacticsAssign(1,1,2,{25,20}),"vehicle guard accepted");Check(TacticsAssign(1,1,0,{25,20}),"ground guard accepted");TacticsNewOrder(1);Check(!tacticPlans[1].actor,"manual replacement cancels route");
 Reset();TacticsAssign(1,2,0,{40,20});*(U8*)0x650000=1;TacticsTick(16);Check(!calls,"tactical pause freezes policy");*(U8*)0x650000=0;playback=true;TacticsTick(32);Check(!calls,"playback does not duplicate recorded orders");playback=false;Word(Unit(1),16)=0;TacticsTick(48);Check(!tacticPlans[1].actor,"dead unit clears plan");
 Reset();Check(TacticsInput(0x100,113)&&tacticMode==1,"F2 starts Guard targeting");Check(TacticsInput(0x100,113)&&tacticMode==1,"key repeat does not toggle targeting");TacticsInput(0x101,113);Check(TacticsInput(0x100,27)&&!tacticMode,"Escape cancels targeting");TacticsInput(0x100,114);Check(tacticMode==2,"F3 starts Patrol targeting");TacticsInput(0x101,114);Check(TacticsInput(0x204,0)&&!tacticMode&&TacticsInput(0x205,0),"right cancel consumes matching release");
 Reset();((U8*)0x650200)[113]=71;Check(TacticsInput(0x100,113)&&tacticMode==1,"already translated rebound key is not mapped a second time");
 Reset();*(U8*)0x5440da=1;Check(!TacticsInput(0x100,113)&&!tacticMode,"typing cannot start Guard");
 Reset();UnitAt(4,1,21,20);Word(Thing(1),69)=4;TacticsInput(0x100,114);Check(TacticsInput(0x201,0)&&tacticPlans[1].mode==2&&tacticPlans[4].mode==2,"click assigns entire selected group");Check(TacticsInput(0x202,0),"assignment release does not deselect");
 Reset();hoverResult=0x12340002;TacticsMode(1);TacticsInput(0x201,0);Check(tacticPlans[1].target==2,"Guard decodes 16-bit native target despite dirty upper register");
 Reset();hoverResult=0x12340800;TacticsMode(1);TacticsInput(0x201,0);Check(!tacticPlans[1].actor,"Guard rejects out-of-range native target before dereference");
 Reset();hoverResult=0x12340000;TacticsMode(1);TacticsInput(0x201,0);Check(tacticPlans[1].actor==1&&!tacticPlans[1].target,"Guard accepts ground with dirty upper register");
 printf("PASS %d Guard/Patrol policy and input checks\n",checks);return 0;}
