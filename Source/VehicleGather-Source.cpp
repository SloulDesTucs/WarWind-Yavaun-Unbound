// Worker gathering with trucks and Cruisers, v1.13. Runs on the native simulation thread.
// Native resource objects, route ownership and courthouse crediting are retained.
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
extern "C" void* memset(void*target,int value,unsigned length){volatile unsigned char*p=(volatile unsigned char*)target;for(unsigned i=0;i<length;++i)p[i]=(unsigned char)value;return target;}
extern "C" void* memcpy(void*target,const void*source,unsigned length){volatile U8*d=(volatile U8*)target;const volatile U8*s=(const volatile U8*)source;for(unsigned i=0;i<length;++i)d[i]=s[i];return target;}
struct Point{short x,y;};
static U8* Thing(int id){return (U8*)(0x5044a0+id*124);}
static U16& Word(U8*p,int n){return *(U16*)(p+n);}
static U32& Flags(U8*p){return *(U32*)(p+16);}
static U8* Unit(int id){return (U8*)(0x4ea7a0+Word(Thing(id),2)*120);}
static U8* Truck(int id){return (U8*)(0x4e9800+Word(Thing(id),2)*40);}
static Point Pos(int id){return *(Point*)(Thing(id)+4);}
static int Abs(int x){return x<0?-x:x;}
static int Distance(Point a,Point b){int x=a.x-b.x,y=a.y-b.y;return x*x+y*y;}
static bool Near(Point a,Point b,int n){return Abs(a.x-b.x)<=n&&Abs(a.y-b.y)<=n;}
static bool Inside(Point p){return (unsigned)p.x<192&&(unsigned)p.y<192;}
static bool Worker(int id){if(id<=0||id>=2048)return false;U8*t=Thing(id);int v=t[0];return t[1]==2&&(v==13||v==14||v==23||v==24||v==33||v==34||v==43||v==44)&&Word(t,2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;}
static bool Resource(int id){return id>0&&id<2048&&Thing(id)[1]==6&&Thing(id)[0]<=2&&(Flags(Thing(id))&0x20);}
static bool Eligible(){return !*(U32*)0x4b66ec||(*(U32*)0x4b66ec==1&&*(U32*)0x612550==1);}
static int Native(U32 fn,int a=0,int d=0,int b=0,int c=0){int out;__asm{pushad
 mov eax,a
 mov edx,d
 mov ebx,b
 mov ecx,c
 call fn
 mov out,eax
 popad
 }return out;}
static int Native6(U32 fn,int a,int d,int b,int c,int s,int t){int out;__asm{pushad
 push t
 push s
 mov eax,a
 mov edx,d
 mov ebx,b
 mov ecx,c
 call fn
 mov out,eax
 popad
 }return out;}
#include "WallArtwork-Source.h"
#include "HallHeroArt-Source.h"
#include "BoncaTame-Source.h"
static bool InsightResearched(int);
#include "Forcefield-Source.h"
#include "Insight-Source.h"
#include "HealthRegeneration-Source.h"

#include "RacialResearch-Source.h"
#include "CompletionCarry-Source.h"
#include "ConstructionProgress-State.h"
#define BUILDING_CONSTRUCTION_PROGRESS
#include "BuildingSpeed-Source.h"
static void GroupNumberDraw(U8*t,int x,int y);
#include "UnitProgress-Source.h"
static bool internalOrder;
static bool AllyRequestedUnit(int id,U32 frame);static void AllyRequestsReset();
static int goalChoice;static bool GoalAllowed(int window);static void GoalConfigure(int window);static void GoalTick(U32 frame);static void GoalSave();static void GoalRestore();
static void LastStandConfigure(int window);static bool LastStandSelected(int window);static bool ConvoySelected(int window);static void LastStandTick(U32 frame);
#define AI_REPLAY_DIAGNOSTICS
static bool ReplayDiagnostic(U32,int,int,int,U32,U32,U32);
static U32 ReplayWorkerClass(int);
#include "CommunityMaps-Source.h"
#include "ScenarioTeams-Source.h"
#include "ControlGroupDisplay-Source.h"
static int TacticsInput(int,int);
static void WallPlansDraw();
#include "InnProgress-Source.h"
extern "C" void OriginalAction();
static int ReplayObserve(int context,int id,int action,int target,int tile);
static void Order(int id,int code,Point dest,int target=0){
 int tile=dest.y*192+dest.x;internalOrder=true;
 ReplayObserve(1,id,code,target,tile);
 __asm{pushad
 push tile
 mov eax,1
 mov edx,id
 mov ebx,code
 mov ecx,target
 call OriginalAction
 popad
 }
 internalOrder=false;
}
static void Stop(int id){Order(id,0x59,Pos(id));}
static bool WallReplayPlayback();
static void WallOrder(int id,int code,Point p);
#include "WallPlanning-Source.h"
static void AutocastSave();
static void InsightSave();
static void HeroRecruitSave();
static void TacticsSave();
#include "LastStand-Source.h"
#include "SkirmishGoals-Source.h"
#include "AllyRequests-Source.h"
static void BikerDeathBlast(int,U32);
static int GuruAlreadyActive(int player,int operation);
#include "ReplayLab-Source.h"
#include "BikerDeath-Source.h"
// Rover uses the same native movement class as Cruiser (land and water).
// Preserve the original Waterborn classification for Foul Fess.
extern "C" __declspec(naked) void RoverMovementClassEntry(){__asm{
 cmp byte ptr [edx+0x5044a0],15
 jne originalClass
 mov ebx,2
 push 0x425665
 ret
 originalClass:
 cmp byte ptr [edx+0x5044a0],4
 jne done
 mov ebx,1
 done:
 push 0x425665
 ret
}}
// Shama'Li Guru training is operation 17. The native availability routine is
// used by both player action lists and AI production, so this cap is shared.
static int GuruAlreadyActive(int player,int operation){
 if(operation!=17||player<1||player>8||*(U8*)(0x544122+(player-1)*257)!=3)return 0;
 for(int id=1;id<2048;++id){U8*t=Thing(id);int ext=Word(t,2);
  if(t[0]==51&&t[1]==2&&t[24]==player&&ext>0&&ext<255&&Word(Unit(id),0)==id&&
     Word(Unit(id),16)>0&&(Flags(t)&0x80)&&!(Flags(t)&0x200020))return 1;
 }
 return 0;
}
#include "MinimapExploration-Source.h"
// Native movement helper replacement: deepen the forest penalty while keeping
// Eaggra forest immunity; Grenadiers remain affected.
extern "C" __declspec(naked) int ForestSpeedEntry(){__asm{
 push ebx
 push edx
 xor ebx,ebx
 mov bx,ax
 mov eax,ebx
 shl eax,5
 sub eax,ebx
 shl eax,2
 mov bl,byte ptr [eax+0x5044a1]
 xor edx,edx
 cmp bl,2
 jb zeroSpeed
 jbe unitSpeed
 cmp bl,3
 je vehicleSpeed
zeroSpeed:
 xor eax,eax
 pop edx
 pop ebx
 ret
unitSpeed:
 mov cl,byte ptr [eax+0x5044a0]
 mov dl,cl
 shl edx,5
 mov dl,byte ptr [edx+0x4b3c3b]
 xor ebx,ebx
 mov bx,word ptr [eax+0x5044a2]
 mov eax,ebx
 shl eax,4
 sub eax,ebx
 mov bh,byte ptr [eax*8+0x4ea7b5]
 and edx,0xff
 cmp bh,1
 jne returnSpeed
 cmp cl,32
 jb slowForest
 cmp cl,41
 jbe returnSpeed
 cmp cl,55
 jb slowForest
 cmp cl,57
 jbe returnSpeed
slowForest:
 add edx,0xfe
returnSpeed:
 mov eax,edx
 pop edx
 pop ebx
 ret
vehicleSpeed:
 xor ebx,ebx
 mov bx,word ptr [eax+0x5044a2]
 lea eax,[ebx*4]
 add eax,ebx
 mov bl,byte ptr [eax*8+0x4e9814]
 mov edx,0xa
 cmp bl,1
 jne returnSpeed
 mov edx,0x109
 jmp returnSpeed
}}
// Safe fallback for native random-range calls whose endpoints are identical.
// The stock helper divides by (max-min) at 0x429A3A; for a fixed value, return
// the endpoint directly while retaining its normal stack/register contract.
extern "C" __declspec(naked) void RandomRangeEntry(){__asm{
 test esi,esi
 jz fixedValue
 idiv esi
 inc edx
 lea eax,[edx+ecx]
 add eax,ebx
 pop esi
 pop ecx
 ret
fixedValue:
 mov eax,ecx
 add eax,ebx
 pop esi
 pop ecx
 ret
}}
static bool WallReplayPlayback(){return ReplayControl.mode>=3&&ReplayControl.mode<=6;}
#include "PlayerColourSave-Source.h"
#include "Autocast-Source.h"
#include "InsightResearchSave-Source.h"
#include "HeroRecruitState-Source.h"
static void TacticsReplaceExisting(int);
#include "Tactics-Source.h"
#include "TacticsSave-Source.h"
enum Stage{Off,DriveResource,ExitResource,Gather,WalkStore,WalkBoard,DriveCourt,ExitCourt,DeliverOwn,WalkFetch,DeliverTruck,WalkReturn,Prepare};
#include "TruckCapacity-Source.h"
#include "TruckCapacity-Slots.h"
struct Job{int stage,vehicle,worker,ve,ue,owner,kind;Point resource,parking;int court,ticks,attempts;U16 cargo[4];};
static int GatherCargoLimit(const Job&j){return IsCruiser(j.vehicle)?0:4;}
static Job jobs[100];
static U32 previousFrame;
static void ResetUnitYield();
static void ResetWorkerRecovery();
static void WorkerRecoveryNewOrder(int id,int action,int tile);
static void ResetBuildingOverlays();
extern "C" {volatile U32 VehicleGatherStats[256];}
static void AiThaReset();
extern "C" void __cdecl ResetGatherJobs(){AiThaReset();for(int i=0;i<100;++i)jobs[i].stage=Off;ResetUnitYield();ResetWorkerRecovery();ResetConstructionProgress();ResetBuildingOverlays();WallPlansReset();AutocastReset();InsightReset();HeroRecruitReset();TacticsReset();previousFrame=0;++VehicleGatherStats[11];}
static int PassengerSlot(int vehicle,int passenger){for(int i=0;i<CargoCapacity(vehicle);++i)if(CargoSlot(vehicle,i)==passenger)return i;return -1;}
static bool UndrivenTruck(int id){
 if(id<=0||id>=2048||Thing(id)[1]!=3||(Thing(id)[0]!=0&&Thing(id)[0]!=2)||Word(Thing(id),2)>=100)return false;
 for(int i=0;i<CargoCapacity(id);++i){int passenger=CargoSlot(id,i);if(passenger>0&&passenger<2048&&Thing(passenger)[1]==2&&Word(Thing(passenger),2)<255&&Word(Unit(passenger),0)==passenger&&Word(Unit(passenger),16)>0)return false;}
 return true;
}
static bool Valid(Job&j){return j.vehicle>0&&j.vehicle<2048&&Thing(j.vehicle)[1]==3&&(Thing(j.vehicle)[0]==0||Thing(j.vehicle)[0]==2)&&Word(Thing(j.vehicle),2)==j.ve&&Word(Truck(j.vehicle),0)==j.vehicle&&Thing(j.vehicle)[24]==j.owner&&Worker(j.worker)&&Word(Thing(j.worker),2)==j.ue&&Thing(j.worker)[24]==j.owner;}
static int LoadCount(Job&j){return !!Word(Unit(j.worker),22)+!!Word(Unit(j.worker),24);}
static int TruckLoad(Job&j){int n=0;for(int i=0;i<CargoCapacity(j.vehicle);++i){int id=CargoSlot(j.vehicle,i);if(id&&id!=j.worker){if(!Resource(id))return -1;++n;}}return n;}
static void SetStage(Job&j,int stage){j.stage=stage;j.ticks=0;j.attempts=0;VehicleGatherStats[2]=stage;*(U8*)0x4b264c|=5;}
static void Cancel(Job&j,bool stop){if(stop&&Valid(j)){Stop(j.vehicle);if(PassengerSlot(j.vehicle,j.worker)<0)Stop(j.worker);}j.stage=Off;++VehicleGatherStats[4];*(U8*)0x4b264c|=5;}
static bool Tree(Point p,int kind){return Inside(p)&&Native(kind==1?0x424e4c:0x424f08,p.x,p.y)!=0;}
static bool Parking(Job&j,Point center,Point&out,int maxRadius){
 Point from=Pos(j.vehicle);int best=0x7fffffff;bool found=false;
 for(int y=center.y-maxRadius;y<=center.y+maxRadius;++y)for(int x=center.x-maxRadius;x<=center.x+maxRadius;++x){Point p={(short)x,(short)y};if(!Inside(p)||x>=191||y>=191)continue;
  int d=Distance(p,center)*16+Distance(p,from);if(d>=best)continue;
  bool building=false;for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx)if(Native(0x423e58,1,x+dx,y+dy))building=true;
  // Cruisers can travel over water, but the worker must disembark on land.
  bool landing=true;if(IsCruiser(j.vehicle))for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx){Point tile={(short)(x+dx),(short)(y+dy)};if(!Native(0x425568,-1,(int)&tile,1))landing=false;}
  if(!building&&landing&&Native(0x43cae4,j.vehicle,x,y,0)){best=d;out=p;found=true;}
 }return found;
}
static bool FindResource(Job&j){
 Point from=Pos(j.vehicle);int best=0x7fffffff;Point chosen={},park={};bool found=false;
 for(int y=0;y<192;++y)for(int x=0;x<192;++x){Point p={(short)x,(short)y};int d=Distance(from,p);if(d>=best||!Tree(p,j.kind))continue;
  if(!Native(0x48198c,from.x,from.y,x,y))continue;
  Point q;if(!Parking(j,p,q,5))continue;best=d;chosen=p;park=q;found=true;
 }
 if(found){j.resource=chosen;j.parking=park;}return found;
}
static bool Exit(Job&j){
 int slot=PassengerSlot(j.vehicle,j.worker);if(slot<0)return !(Flags(Thing(j.worker))&0x200020);
 if(Flags(Thing(j.vehicle))&2)return false;
 Point p=Pos(j.vehicle);
 if(!Native6(0x43ce4c,j.owner,j.vehicle,j.worker,p.x,p.y,1))return false;
 Flags(Thing(j.worker))&=~0x200020u;CargoSlot(j.vehicle,slot)=0;Native(0x43a678,j.worker);Word(Unit(j.worker),2)=0;
 return true;
}
static bool Board(Job&j){
 if(PassengerSlot(j.vehicle,j.worker)>=0)return true;
 if(!Near(Pos(j.worker),Pos(j.vehicle),3)||(Flags(Thing(j.vehicle))&2))return false;
 Point p=Pos(j.worker);if(!Native(0x43c008,j.vehicle,j.worker))return false;
 Native(0x41cb5c,j.worker);Native(0x4253ec,j.worker,p.x,p.y);
 Flags(Thing(j.worker))|=0x200020u;Word(Unit(j.worker),2)=(U16)j.vehicle;Native(0x43a678,j.worker);return true;
}
#include "AiThaRoon-Source.h"
static bool Store(Job&j){
 if(GatherCargoLimit(j)==0)return false;
 if(PassengerSlot(j.vehicle,j.worker)>=0)return false;
 U8*u=Unit(j.worker),*v=Truck(j.vehicle);U16 a=Word(u,22),b=Word(u,24);if(!a&&!b)return false;
 if((a&&!Resource(a))||(b&&!Resource(b))||a==b&&a)return false;
 int load=TruckLoad(j),count=!!a+!!b,empty=0,tracked=0;
 for(int i=0;i<CargoCapacity(j.vehicle);++i)empty+=!CargoSlot(j.vehicle,i);
 for(int i=0;i<4;++i)tracked+=!!j.cargo[i];
 if(load<0||load!=tracked||load+count>GatherCargoLimit(j)||empty<count+1)return false;
 if((a&&PassengerSlot(j.vehicle,a)>=0)||(b&&PassengerSlot(j.vehicle,b)>=0))return false;
 // Fully validate before moving any native ID; leave room for the worker.
 for(int k=0;k<2;++k){U16 id=Word(u,22+k*2);if(!id)continue;for(int i=0;i<CargoCapacity(j.vehicle);++i)if(!CargoSlot(j.vehicle,i)){CargoSlot(j.vehicle,i)=id;Word(u,22+k*2)=0;for(int t=0;t<4;++t)if(!j.cargo[t]){j.cargo[t]=id;break;}break;}}
 *(U8*)0x4b264c|=5;return true;
}
static bool Fetch(Job&j){
 if(GatherCargoLimit(j)==0)return false;
 U8*u=Unit(j.worker),*v=Truck(j.vehicle);if(LoadCount(j))return false;
 for(int k=0;k<4;++k)if(j.cargo[k]&&(!Resource(j.cargo[k])||PassengerSlot(j.vehicle,j.cargo[k])<0))return false;
 int taken=0;for(int k=0;k<4&&taken<2;++k)if(j.cargo[k]){int slot=PassengerSlot(j.vehicle,j.cargo[k]);Word(u,22+taken++*2)=j.cargo[k];CargoSlot(j.vehicle,slot)=0;j.cargo[k]=0;}
 *(U8*)0x4b264c|=5;return true;
}
static bool StartGather(Job&j){
 if(LoadCount(j))return false;
 if(!Tree(j.resource,j.kind))return false;
 for(int heading=0;heading<8;++heading){if(!Native6(0x426044,j.worker,heading,j.kind==1?7:8,j.kind,j.resource.x,j.resource.y))continue;
  U8*u=Unit(j.worker);int state=u[21];if(state==7||state==8||state==111||state==112){Word(u,12)=j.resource.x;Word(u,14)=j.resource.y;u[88]=(U8)heading;return true;}
 }return false;
}
static bool StartCourt(Job&j){
 Point p=Pos(j.vehicle);int id=Native(0x44b7a8,0,p.x,p.y,j.owner);if(id<=0||id>=2048||Thing(id)[1]!=1||Thing(id)[24]!=j.owner)return false;
 Point park;if(!Parking(j,Pos(id),park,8))return false;j.court=id;j.parking=park;Order(j.vehicle,1,park);SetStage(j,DriveCourt);return true;
}
static void Deliver(Job&j){
 if(j.court<=0||j.court>=2048||Thing(j.court)[1]!=1||Thing(j.court)[24]!=j.owner){Point p=Pos(j.worker);j.court=Native(0x44b7a8,0,p.x,p.y,j.owner);}
 if(j.court>0&&j.court<2048){Word(Unit(j.worker),12)=j.resource.x;Word(Unit(j.worker),14)=j.resource.y;Native(0x43afa0,j.worker,j.court);}
}
static void DriveOut(Job&j){
 if(!Tree(j.resource,j.kind)||!Parking(j,j.resource,j.parking,5)){if(!FindResource(j)){Cancel(j,true);return;}}
 Order(j.vehicle,1,j.parking);SetStage(j,DriveResource);
}
static bool GatherNearby(Job&j){if(StartGather(j))return true;return FindResource(j)&&Near(Pos(j.vehicle),j.resource,10)&&StartGather(j);}
extern "C" int __cdecl GatherOrder(int,int,int,int,int);
static bool WalkNear(Job&j,int next){
 if(Near(Pos(j.worker),Pos(j.vehicle),3)){Stop(j.worker);SetStage(j,next);return true;}
 if(j.ticks==1||j.ticks%90==0)Order(j.worker,1,Pos(j.vehicle));return false;
}
#include "UnitYield-Source.h"
#include "WorkerRecovery-Source.h"
#include "ReplayWorker-Source.h"
#include "CrystalYield-Source.h"
static void TacticsReplaceExisting(int id){WallNewOrder(id);AllyForgetOrder(id);UnitYieldNewOrder(id);WorkerRecoveryNewOrder(id,0x59,-1);for(int i=0;i<100;++i)if(jobs[i].stage&&(jobs[i].worker==id||jobs[i].vehicle==id))Cancel(jobs[i],true);}

// Tha'Roon begin with Cruiser, Mind Blast and Fear research. Ministers and
// Psychics also know Mind Blast and Fear without paying to learn them.
static void ThaRoonStartingAccessTick(){
 for(int player=1;player<=8;++player){U8*clan=(U8*)(0x5440f8+(player-1)*257);if(clan[42]==0)*(U32*)(clan+144)|=0x1a0;}
 for(int id=1;id<2048;++id){U8*t=Thing(id);if(t[1]!=2||(t[0]!=12&&t[0]!=20)||Word(t,2)>=255)continue;int player=t[24];if(player<1||player>8||*(U8*)(0x544122+(player-1)*257)!=0)continue;U8*u=Unit(id);if(Word(u,0)!=id||!Word(u,16))continue;u[39]|=0x06;}
}

extern "C" void __cdecl GatherTick(){
 ++VehicleGatherStats[0];ColourTick();if(!Eligible())return;
 U32 frame=*(U32*)0x542530;if(frame<previousFrame)ResetGatherJobs();previousFrame=frame;
 ThaRoonStartingAccessTick();HealthRegenerationTick(frame);InsightTick();TacticsTick(frame);AutocastTick(frame);WallArtworkTick();WallPlansTick(frame);UnitYieldTick(frame);WorkerRecoveryTick(frame);LastStandTick(frame);AllyRequestsTick(frame);GoalTick(frame);
#ifdef VEHICLE_GATHER_DEV
 int request=VehicleGatherStats[250];if(request){int tile=VehicleGatherStats[251];VehicleGatherStats[250]=0;
  Job* prior=request>0&&request<2048&&Thing(request)[1]==3&&Word(Thing(request),2)<100?&jobs[Word(Thing(request),2)]:0;
  if(prior&&prior->vehicle==request&&Valid(*prior)&&PassengerSlot(request,prior->worker)<0)SetStage(*prior,LoadCount(*prior)?DeliverTruck:WalkFetch);
  else GatherOrder(1,request,7,0,tile);
 }
#endif
 for(int i=0;i<100;++i){Job&j=jobs[i];if(!j.stage)continue;if(!Valid(j)){Cancel(j,false);continue;}if(TruckLoad(j)<0||TruckLoad(j)>GatherCargoLimit(j)){Cancel(j,true);continue;}
  ++j.ticks;VehicleGatherStats[1]=j.vehicle;VehicleGatherStats[2]=j.stage;VehicleGatherStats[3]=j.ticks;
  if(j.ticks>5400){Cancel(j,true);continue;}
  switch(j.stage){
  case Prepare:if(LoadCount(j)||TruckLoad(j)>0){if(!StartCourt(j))Cancel(j,true);}else DriveOut(j);break;
  case DriveResource:
   if(Near(Pos(j.vehicle),j.parking,1)){Stop(j.vehicle);SetStage(j,ExitResource);}
   else if(j.ticks%180==0)Order(j.vehicle,1,j.parking);
   break;
  case ExitResource:
   if(Exit(j)){if(GatherNearby(j))SetStage(j,Gather);else SetStage(j,WalkBoard);}
   break;
  case Gather:
   if(LoadCount(j)==2){Stop(j.worker);SetStage(j,TruckLoad(j)+2>GatherCargoLimit(j)?WalkBoard:WalkStore);}
   else if(!Tree(j.resource,j.kind)||Unit(j.worker)[21]==0){
    // Finish any partial load before moving the truck to another resource site.
    if(LoadCount(j)){Stop(j.worker);SetStage(j,WalkBoard);}
    else if(j.ticks%30==0){if(FindResource(j)&&Near(Pos(j.vehicle),j.resource,8)&&StartGather(j))j.ticks=0;else SetStage(j,WalkBoard);}
   }break;
  case WalkStore:
   if(Near(Pos(j.worker),Pos(j.vehicle),3)){Stop(j.worker);if(!Store(j)){Cancel(j,true);break;}if(GatherNearby(j))SetStage(j,Gather);else SetStage(j,WalkBoard);}
   else if(j.ticks==1||j.ticks%90==0)Order(j.worker,1,Pos(j.vehicle));break;
  case WalkBoard:
   if(Near(Pos(j.worker),Pos(j.vehicle),3)){Stop(j.worker);if(Board(j)){if(LoadCount(j)||TruckLoad(j)>0){if(!StartCourt(j))Cancel(j,true);}else DriveOut(j);}}
   else if(j.ticks==1||j.ticks%90==0)Order(j.worker,1,Pos(j.vehicle));break;
  case DriveCourt:
   if(Thing(j.court)[1]!=1||Thing(j.court)[24]!=j.owner){if(!StartCourt(j))Cancel(j,true);break;}
   if(Near(Pos(j.vehicle),j.parking,1)){Stop(j.vehicle);SetStage(j,ExitCourt);}
   else if(j.ticks%180==0)Order(j.vehicle,1,j.parking);break;
  case ExitCourt:
   if(Exit(j)){if(LoadCount(j)){Deliver(j);SetStage(j,DeliverOwn);}else SetStage(j,GatherCargoLimit(j)?WalkFetch:WalkReturn);}
   break;
  case DeliverOwn:case DeliverTruck:
   if(!LoadCount(j)){Stop(j.worker);SetStage(j,TruckLoad(j)>0?WalkFetch:WalkReturn);}
   else if(j.ticks%120==0)Deliver(j);break;
  case WalkFetch:
   if(Near(Pos(j.worker),Pos(j.vehicle),3)){Stop(j.worker);if(!Fetch(j)){Cancel(j,true);break;}if(LoadCount(j)){Deliver(j);SetStage(j,DeliverTruck);}else SetStage(j,WalkReturn);}
   else if(j.ticks==1||j.ticks%90==0)Order(j.worker,1,Pos(j.vehicle));break;
  case WalkReturn:
   if(Near(Pos(j.worker),Pos(j.vehicle),3)){Stop(j.worker);if(Board(j)){++VehicleGatherStats[5];DriveOut(j);}}
   else if(j.ticks==1||j.ticks%90==0)Order(j.worker,1,Pos(j.vehicle));break;
  }
 }
}
// Constrain autonomous work before the worker travels into allied territory.
// The replacement still passes the native construction/gathering checks.
static bool aiTerritoryRedirect;
static bool AiTerritoryOrder(int id,int action,int target,int tile){
 if(aiTerritoryRedirect||id<1||id>=2048||!WorkerRecoveryValid(id)||!AiPlayer(Thing(id)[24])||tile<0||tile>=192*192)return false;
 if(action!=7&&action!=8&&(action<11||action>16))return false;
 int owner=Thing(id)[24];Point destination={(short)(tile%192),(short)(tile/192)};
 WorkerResourceDistrict district=WorkerRecoveryDistrict(owner,Pos(id));
 bool gathering=action==7||action==8;
 bool claimed=gathering&&WorkerRecoveryNodeClaimed(owner,action==7?1:2,destination,Word(Thing(id),2),true);
 if(!claimed&&(!district.own||WorkerRecoveryOwnArea(district,destination)))return false;
 Point replacement={};bool found=false;
 if(action==7||action==8){WorkerRecoveryIntent&w=WorkerRecoveryWatch(id);w.kind=action==7?1:2;w.anchor=district.home;w.cancelled=0;found=WorkerRecoveryResource(id,w,replacement);}
 else{
  int race=*(U8*)(0x544122+(owner-1)*257),role=action-11;if(race>3)return false;
  U8*d=(U8*)(0x4b5e4c+(race*6+role)*24);int width=d[7],height=d[8];if(width<1||width>16||height<1||height>16)return false;
  int best=0x7fffffff;
  for(int dy=-18;dy<=18;dy+=2)for(int dx=-18;dx<=18;dx+=2){Point to={(short)(district.home.x+dx),(short)(district.home.y+dy)};
   if(!Inside(to)||!Inside(Point{(short)(to.x+width-1),(short)(to.y+height-1)})||!WorkerRecoveryOwnArea(district,to))continue;
   bool clear=true;for(int y=0;y<height&&clear;++y)for(int x=0;x<width;++x){Point q={(short)(to.x+x),(short)(to.y+y)};
    if(!WorkerResourceVisible(owner,q)||!WorkerRecoveryOwnArea(district,q)||Native(0x423e58,q.x,q.y)||!Native(0x425568,id,(int)&q,0)){clear=false;break;}}
   int score=Distance(district.home,to)+Distance(Pos(id),to);if(clear&&score<best&&Native(0x48198c,Pos(id).x,Pos(id).y,to.x,to.y)){best=score;replacement=to;found=true;}
  }
 }
 if(found){aiTerritoryRedirect=true;Order(id,action,replacement,target);aiTerritoryRedirect=false;}
 // No acceptable owned site: let the native planner retry instead of
 // accepting construction or harvesting in the ally's home district.
 return true;
}
extern "C" int __cdecl GatherOrder(int context,int id,int action,int target,int tile){
 if(Eligible()&&!ConstructionActorAllowed(id,action))return 1;
 if(!internalOrder&&WallNativeContinuation(id,action))return 1;
 if(Eligible()&&action==0x4c&&!ForcefieldCanBuild(id))return 1;
 if(Eligible()&&(action==0x4d||action==0x4e)&&!RoadOrderAllowed(id,action))return 1;
 if(ReplayObserve(context,id,action,target,tile))return 1;
 if(Eligible()&&AiTerritoryOrder(id,action,target,tile))return 1;
 // Track native AI gathering assignments too; they pass through this command
 // hook as internal orders and would otherwise bypass the user-order branch.
 if(internalOrder&&(action==7||action==8))WorkerRecoveryNewOrder(id,action,tile);
 if(Eligible()&&!AiInsightOrderAllowed(id,action,*(U32*)0x542530))return 1;
 int tactic=TacticsCommand(context,id,action,target,tile);if(tactic>=0)return tactic;
 if(!internalOrder){int r=16+6*(VehicleGatherStats[10]++%32);VehicleGatherStats[r]=context;VehicleGatherStats[r+1]=id;VehicleGatherStats[r+2]=action;VehicleGatherStats[r+3]=target;VehicleGatherStats[r+4]=tile;VehicleGatherStats[r+5]=VehicleGatherStats[0];}
 if(internalOrder||!context||!Eligible()||id<=0||id>=2048)return 0;
 VehicleGatherStats[6]=id;VehicleGatherStats[7]=action;VehicleGatherStats[8]=tile;
 // Selection, portrait refresh, acknowledgement and camera orders must not
 // cancel automation. Only commands that replace the unit's task do so.
 if(!(action<=0x55||action==0x59||action==0x6c||action==0x72))return 0;
 TacticsNewOrder(id);
 WallNewOrder(id,action,tile);
 AllyForgetOrder(id);
 UnitYieldNewOrder(id);
 WorkerRecoveryNewOrder(id,action,tile);
 // An empty transport cannot receive a new task. Keep its gathering job
 // intact when a movement/attack attempt is rejected; Stop still cancels it.
 if(UndrivenTruck(id)&&action!=0x59)return 1;
 for(int i=0;i<100;++i)if(jobs[i].stage&&(jobs[i].vehicle==id||jobs[i].worker==id))Cancel(jobs[i],true);
 // Only living passengers can pilot trucks or Cruisers. Consume
 // direct task commands as well as hiding them from both action bars.
 if(UndrivenTruck(id))return 1;
 U8*t=Thing(id);if((action!=0&&action!=1&&action!=7&&action!=8)||t[1]!=3||(t[0]!=0&&t[0]!=2)||Word(t,2)>=100||t[24]!=*(U8*)0x4b342c||!t[24])return 0;
 Point p={(short)(tile%192),(short)(tile/192)};int kind=Tree(p,1)?1:Tree(p,2)?2:0;if(!kind)return 0;
 int worker=0,count=0,resources=0;U16 held[4]={};U8*v=Truck(id);for(int i=0;i<CargoCapacity(id);++i){int candidate=CargoSlot(id,i);if(!candidate)continue;if(Worker(candidate)){++count;worker=candidate;}else if(Resource(candidate)&&resources<4)held[resources++]=(U16)candidate;else return 0;}
 if(count!=1||Thing(worker)[24]!=t[24]||(IsCruiser(id)&&resources))return 0;
 // A saved or interrupted truck load can be resumed without discarding cargo.
 for(int i=0;i<2;++i){int cargo=Word(Unit(worker),22+i*2);if(cargo&&!Resource(cargo))return 0;}
 Job&j=jobs[Word(t,2)];j=Job{};j.vehicle=id;j.worker=worker;j.owner=t[24];j.ve=Word(t,2);j.ue=Word(Thing(worker),2);j.kind=kind;j.resource=p;
 for(int k=0;k<4;++k)j.cargo[k]=held[k];
 SetStage(j,Prepare);++VehicleGatherStats[9];return 1;
}
// These are deferred commands from the player's wall line, not autonomous AI
// commands. Record them as local input so playback can inject the same sequence.
static void WallOrder(int id,int code,Point p){
 if(code==0x4c&&!ForcefieldCanBuild(id))return;
 if((code==0x4d||code==0x4e)&&!RoadOrderAllowed(id,code))return;
 int tile=p.y*192+p.x;bool previous=internalOrder;internalOrder=false;
 int blocked=code==0x59?GatherOrder(1,id,code,0,tile):ReplayObserve(1,id,code,0,tile);
 if(blocked){internalOrder=previous;return;}internalOrder=true;
 __asm{pushad
 push tile
 mov eax,1
 mov edx,id
 mov ebx,code
 xor ecx,ecx
 call OriginalAction
 popad
 }
 internalOrder=previous;
}
extern "C" __declspec(naked) void OriginalAction(){__asm{push esi
 push edi
 push ebp
 mov ebp,esp
 sub esp,0x68
 push 0x48a68c
 ret
}}
extern "C" __declspec(naked) void ActionEntry(){__asm{pushfd
 pushad
 mov ebp,esp
 mov eax,[ebp+36]
 mov dword ptr [wallOrderCaller],eax
 mov eax,[ebp+28]
 push dword ptr [ebp+40]
 push ecx
 push ebx
 push edx
 push eax
 call GatherOrder
 add esp,20
 test eax,eax
 jnz consumed
 popad
 popfd
 jmp OriginalAction
 consumed:
 popad
 popfd
 ret 4
}}
extern "C" __declspec(naked) void TickEntry(){__asm{pushfd
 pushad
 pushfd
 pushad
 call ReplayBeforeTick
 popad
 popfd
 mov eax,0x426f58
 call eax
 call GatherTick
 call ReplayAfterTick
 popad
 popfd
 ret
}}
extern "C" const char* __cdecl CargoName(int id){if(id>0&&id<2048&&Thing(id)[1]==6&&Thing(id)[0]<=2)return Thing(id)[0]==1?"Wood":Thing(id)[0]==2?"Crystal Shards":"Resources";return 0;}
extern "C" __declspec(naked) void CargoNameEntry(){__asm{pushfd
 pushad
 movzx eax,di
 push eax
 call CargoName
 add esp,4
 test eax,eax
 jz ordinaryPassenger
 mov [esp+4],eax
 popad
 popfd
 mov edi,esp
 push 0x417f94
 ret
 ordinaryPassenger:
 popad
 popfd
 mov edx,edi
 and edx,0xffff
 push 0x417f5c
 ret
}}
extern "C" __declspec(naked) void ResetEntry(){__asm{pushfd
 pushad
 call ResetGatherJobs
 popad
 popfd
 mov dword ptr [0x542530],ebx
 push 0x41f44e
 ret
}}
extern "C" void __cdecl GatherMask(U8* output,int id){
 if(!Eligible()||Word(output,0)!=0)return;
 if(TruckHasFifth(id)&&!(*(U32*)(output+2)&0x20)){*(U32*)(output+2)|=0x20;++Word(output,8);}
 if(UndrivenTruck(id)){*(U32*)(output+2)=0;Word(output,8)=0;return;}
 for(int i=0;i<100;++i)if(jobs[i].stage&&(jobs[i].vehicle==id||jobs[i].worker==id)&&Valid(jobs[i])){*(U32*)(output+2)|=4;return;}
}
extern "C" __declspec(naked) void OriginalMask(){__asm{push ebx
 push ecx
 push esi
 push edi
 push ebp
 sub esp,0x24
 push 0x44ce08
 ret
}}
extern "C" __declspec(naked) void MaskEntry(){__asm{push eax
 push edx
 pushfd
 pushad
 push edx
 call BoncaTameMenuGrant
 add esp,4
 popad
 popfd
 call OriginalMask
 pushfd
 pushad
 mov ebp,esp
 push dword ptr [ebp+36]
 push dword ptr [ebp+40]
 call GatherMask
 add esp,8
 popad
 popfd
 lea esp,[esp+8]
 ret
}}
extern "C" void Entry(){}

// Successful-load hook: run after native save restoration, before returning to play.
extern "C" void __cdecl ClearLoadedSelection(){
 // The first scenario tick normally gathers disc acknowledgements. A loaded
 // simulation resumes past that tick; a fresh process otherwise retains zero.
 // Offline provider 1 has exactly one local participant. Preserve LAN state.
 if(*(U32*)0x4b66ec==1&&*(U32*)0x612550==1&&*(U32*)0x4b66f0==0)*(U32*)0x4b66f0=1;
 WallPlansReset();AllyRequestsReset();LastStandRestore();GoalRestore();ColourRestore();WallPlansRestore();AutocastRestore();InsightRestore();HeroRecruitRestore();TacticsRestore();previousFrame=*(U32*)0x542530;if(!Eligible())return;
 // Scenario commands are queued, while campaigns execute them directly.
 // The native loader restores the mode but leaves a previous scenario's
 // dispatch flag at zero, so even movement and Escape would remain queued.
 if(*(U32*)0x4b66ec==0)*(U32*)0x4ba4b4=1;
 ResetUnitYield();ResetWorkerRecovery();ResetConstructionProgress();ResetBuildingOverlays();
 for(int remaining=2048;remaining>0;--remaining){int id=*(U16*)0x4b2640;if(id<=0||id>=2048)break;Native(0x41cb5c,id);if(*(U16*)0x4b2640==id)break;}
 *(U16*)0x4b2640=0;*(U16*)0x4b274c=0;*(U8*)0x4b2658=0;*(U8*)0x4b264c|=5;
 ReplayLoaded();
}
extern "C" __declspec(naked) void LoadSelectionEntry(){__asm{pushfd
 pushad
 call ClearLoadedSelection
 popad
 popfd
 mov eax,1
 push 0x448dea
 ret
}}

// The campaign chooser commits its highlighted race when its screen closes.
// A unified load can leave that highlight at -1. Keep the loaded race valid
// throughout the transition, and do not let the chooser alter saved clan data.
extern "C" __declspec(naked) void MainMenuLoadEntry(){__asm{
 push ecx
 push dword ptr [0x4b6e98]
 movzx ecx,byte ptr [0x544122]
 push ecx
 movzx ecx,byte ptr [0x4b342e]
 mov dword ptr [0x4b6e98],ecx
 mov ecx,0x46ec34
 call ecx
 pop ecx
 mov byte ptr [0x544122],cl
 pop ecx
 mov dword ptr [0x4b6e98],ecx
 pop ecx
 ret
}}

#include "MultiplayerHeroes-Source.h"

#include "PreciseStats-Source.h"
