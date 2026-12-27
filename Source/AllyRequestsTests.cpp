#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
struct Point{short x,y;};
static U8*Thing(int id){return (U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return *(U16*)(p+n);}static U8*Unit(int id){return (U8*)(0x4ea7a0+Word(Thing(id),2)*120);}static U32 Flags(U8*p){return *(U32*)(p+16);}static Point Pos(int id){return *(Point*)(Thing(id)+4);}static int Distance(Point a,Point b){return (a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y);}
static bool Worker(int id){return Thing(id)[0]==13;}static bool active=true,lastStandEnabled=false,spotted=false;static int calls,lastAction,lastTarget;static bool GoalRunning(){return active;}static bool GoalAllied(int a,int b){return a==b||(a==1&&b==2)||(a==2&&b==1);}static bool GoalSpotted(int,int){return spotted;}static void Order(int id,int action,Point,int target=0){++calls;lastAction=action;lastTarget=target;Unit(id)[21]=7;}
static void Stop(int id){Order(id,0x59,Pos(id));}
#include "AllyRequests-Source.h"
static int checks;static void Check(bool value,const char*what){++checks;if(!value){printf("FAIL %s\n",what);ExitProcess(1);}}
static void World(int fighters=6){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x544100,0,257*8);AllyRequestsReset();calls=0;active=true;spotted=false;lastStandEnabled=false;*(U32*)0x4b66ec=1;*(U32*)0x612550=1;*(U8*)0x4b342c=1;*(U8*)(0x544194+257)=8;for(int id=1;id<=fighters+2;++id){U8*t=Thing(id);t[0]=id==fighters+1?13:id==fighters+2?22:15;t[1]=2;t[24]=2;Word(t,2)=id;Word(Unit(id),0)=id;Word(Unit(id),16)=100;*(U8*)(0x4b3c38+t[0]*32)=5;*(Point*)(t+4)={(short)id,20};}AllyRequestsTick(100);}
static void Request(int kind,int ally=2,unsigned x=40,unsigned y=40){AllyRequests.ally=ally;AllyRequests.kind=kind;AllyRequests.x=x;AllyRequests.y=y;++AllyRequests.serial;AllyRequestsTick(101);}
int main(){if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 World();Check(AllyRequests.enabled&&AllyRequests.allies==2,"mutual ally listed");Request(0);Check(calls==1&&AllyRequests.status==2,"explore uses one idle fighter");Check(Unit(7)[21]==0&&Unit(8)[21]==0,"workers and leaders untouched");AllyRequestsTick(102);Check(calls==1,"serial consumed once");Check(AllyRequestedUnit(6,102)&&!AllyRequestedUnit(6,1000),"temporary reservation expires");
 World();Request(1);Check(!calls&&AllyRequests.status==6,"removed defend request rejected");World();Request(2);Check(calls==3,"attack requires group");
 World(2);Request(2);Check(!calls&&AllyRequests.status==5,"weak ally declines attack");World(0);Request(0);Check(!calls&&AllyRequests.status==5,"worker-only ally declines");
 World();Unit(1)[21]=1;Request(0);Check(Unit(1)[21]==1,"engaged fighter untouched");
 World();Request(0,3);Check(!calls&&AllyRequests.status==3,"enemy rejected");World();*(U8*)(0x544194+257)=0;Request(0);Check(!calls&&AllyRequests.status==4,"human ally not forced");
 World();Request(0,2,192);Check(!calls&&AllyRequests.status==6,"outside map rejected");World();Request(3);Check(!calls&&AllyRequests.status==6,"unknown request rejected");
 World();active=false;Request(0);Check(!calls&&!AllyRequests.enabled&&AllyRequests.status==7,"campaign mode disabled");World();*(U32*)0x612550=2;Request(0);Check(!calls&&!AllyRequests.enabled,"network mode disabled");
 World();AllyRequestsReset();Check(!AllyRequests.serial&&!AllyRequests.enabled&&!AllyRequestedUnit(1,102),"load reset clears pending requests");
 World();U8*t=Thing(20);t[0]=15;t[1]=2;t[24]=3;Word(t,2)=20;Word(Unit(20),0)=20;Word(Unit(20),16)=100;*(Point*)(t+4)={40,40};spotted=true;Request(2);Check(lastAction==1&&lastTarget==20,"attack chooses spotted target");
 World(30);Request(2);Check(calls==6&&AllyRequests.assigned==6,"military request capped at six");World(3);Request(2);Check(!calls&&AllyRequests.status==5,"military request never takes all available fighters");
 World();Request(0);int sent=6;unsigned accepted=AllyRequests.serial;Request(4,2,accepted);Check(calls==2&&lastAction==0x59&&AllyRequests.status==8&&!AllyRequestedUnit(sent,102),"cancel latest accepted request stops and releases its scout");Request(4,2,accepted);Check(calls==2,"repeat cancellation does not stop twice");
 World();Request(0);accepted=AllyRequests.serial;Request(4,2,accepted+10);Check(calls==1&&AllyRequestedUnit(6,102),"stale cancellation does not affect current squad");
 World();Request(0);accepted=AllyRequests.serial;AllyForgetOrder(6);Request(4,2,accepted);Check(calls==1,"new explicit order protects troop from cancellation");
 World();Request(0);accepted=AllyRequests.serial;Unit(6)[21]=3;Request(4,2,accepted);Check(calls==1&&!AllyRequestedUnit(6,102),"retasked scout is released without stopping its new task");
 World();Request(0);accepted=AllyRequests.serial;Thing(6)[24]=3;Request(4,2,accepted);Check(calls==1,"changed ownership is protected");
 World();Request(0);accepted=AllyRequests.serial;Request(0);Check(calls==2,"second exploration request accepted");unsigned newest=AllyRequests.serial;Request(4,2,newest);Check(calls==3&&AllyRequestedUnit(6,102),"cancel only stops newest request and preserves older squad");
 World();AllyRequests.kind=0;AllyRequests.ally=2;AllyRequests.x=40;AllyRequests.y=40;++AllyRequests.serial;AllyRequests.consumed=AllyRequests.serial;AllyRequests.status=8;AllyRequestsTick(102);Check(calls==0,"cancelled pending request never dispatches units");
 printf("PASS %d allied-request policy checks. Native movement itself is stubbed in this fixture.\n",checks);
}
