// Friendly escorts use closed owner 4, allied to the 1-3 playable defenders.
static int lastStandMode=2,convoyInterval=120,convoyUnits=4,convoyLimit=21,convoyLost,convoyArrived;
#include "ConvoyHud-Protocol.h"
extern "C" {ConvoyHudState ConvoyHud={0x48435657,1,&lastStandEnabled,&lastStandMode,&convoyLost};}
static bool convoyFailSent;
static int convoyFerryEnabled,convoyFerryId,convoyFerryExt,convoyFerryLeaving,convoyDirection;static U32 convoyBoardedAt,convoyFerryMove;
static Point convoyDock={94,10};
static bool ConvoyFerryValid(){return convoyFerryId>0&&convoyFerryId<2048&&Thing(convoyFerryId)[1]==3&&Thing(convoyFerryId)[0]==3&&Word(Thing(convoyFerryId),2)==convoyFerryExt&&convoyFerryExt>0&&convoyFerryExt<100&&Word(Truck(convoyFerryId),0)==convoyFerryId;}
static U32 convoyNext,convoyRetargetFrame;static Point convoyA={96,183},convoyB={96,8};static U16 convoyTracked[255];
static bool ConvoyAlive(int id,int ext){return id>0&&id<2048&&ext>0&&ext<255&&Thing(id)[1]==2&&(Thing(id)[0]==33||Thing(id)[0]==34)&&Thing(id)[24]==4&&Word(Thing(id),2)==ext&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;}
static void ConvoyFail(){if(convoyFailSent)return;convoyFailSent=true;__asm{pushad
 push 0
 mov ebx,0x7f
 mov eax,dword ptr [0x4ba4b4]
 movzx edx,byte ptr [0x4b342c]
 xor ecx,ecx
 mov esi,0x48a684
 call esi
 popad
 }}
static void ConvoyLossScan(){if(lastStandMode!=1)return;for(int ext=1;ext<255;++ext)if(convoyTracked[ext]&&!ConvoyAlive(convoyTracked[ext],ext)){convoyTracked[ext]=0;if(convoyLost<convoyLimit)++convoyLost;}if(convoyLost>=convoyLimit)ConvoyFail();}
static void ConvoyConfigure(const char*path){
 convoyRetargetFrame=0;
 for(int i=0;i<255;++i)convoyTracked[i]=0;convoyLost=convoyArrived=0;convoyFailSent=false;
 convoyInterval=LastStandClamp(LastStandProfile(path,"ConvoyInterval",120),15,600);convoyUnits=LastStandClamp(LastStandProfile(path,"ConvoyUnits",4),1,64);convoyLimit=LastStandClamp(LastStandProfile(path,"ConvoyLossLimit",21),1,500);convoyNext=(U32)LastStandClamp(LastStandProfile(path,"ConvoyFirstSeconds",60),0,1800)*16;
 convoyFerryEnabled=LastStandProfile(path,"ConvoyFerry",0)==1;convoyFerryId=convoyFerryExt=convoyFerryLeaving=0;convoyBoardedAt=convoyFerryMove=0;
 int direction=LastStandClamp(LastStandProfile(path,"ConvoyDirection",0),0,3);Point from[4]={{96,183},{96,8},{183,96},{8,96}},to[4]={{96,8},{96,183},{8,96},{183,96}};convoyDirection=direction;convoyA=from[direction];convoyB=to[direction];Point docks[4]={{94,10},{94,180},{10,94},{180,94}};convoyDock=docks[direction];
 convoyA.x=(short)LastStandClamp(LastStandProfile(path,"ConvoyAX",convoyA.x),1,190);convoyA.y=(short)LastStandClamp(LastStandProfile(path,"ConvoyAY",convoyA.y),1,190);convoyB.x=(short)LastStandClamp(LastStandProfile(path,"ConvoyBX",convoyB.x),1,190);convoyB.y=(short)LastStandClamp(LastStandProfile(path,"ConvoyBY",convoyB.y),1,190);
}
static int ConvoySpawn(Point p){int id,x=p.x,y=p.y;__asm{pushad
 push 0
 push 0
 push y
 mov eax,33
 mov edx,2
 xor ebx,ebx
 mov ecx,x
 mov esi,0x42c75c
 // Owner is the first stack argument consumed by the native unit factory.
 mov dword ptr [esp+8],4
 call esi
 mov id,eax
 popad
 }return id&65535;}
// Ferries remain neutral. Only tracked escorts may board this evacuation service.
static int ConvoyFerrySpawn(){
 bool object=false,vehicle=false;for(int id=1;id<2048;++id)if(!Thing(id)[1]){object=true;break;}for(int e=1;e<100;++e)if(!*(U16*)(0x4e9800+e*40)){vehicle=true;break;}if(!object||!vehicle)return 0;
 int id=0,x=convoyDock.x,y=convoyDock.y;__asm{pushad
 push 0
 mov eax,3
 mov edx,x
 mov ebx,y
 xor ecx,ecx
 mov esi,0x43c0ac
 call esi
 mov id,eax
 popad
 }id&=65535;if(!id||id>=2048)return 0;
 *(U32*)(Thing(id)+10)=*(U32*)(0x4b4808+3*28);Flags(Thing(id))|=4;Thing(id)[8]=0;Truck(id)[21]=0;Truck(id)[23]=(U8)(convoyDirection==0?0:convoyDirection==1?4:convoyDirection==2?6:2);return id;
}
static bool ConvoyOnFerry(int id){if(!ConvoyFerryValid())return false;for(int i=0;i<4;++i)if(Word(Truck(convoyFerryId),12+i*2)==id)return true;return false;}
static void ConvoyFerryTick(U32 frame){
 if(!convoyFerryEnabled)return;
 if(!ConvoyFerryValid()){convoyFerryId=ConvoyFerrySpawn();if(!convoyFerryId)return;convoyFerryExt=Word(Thing(convoyFerryId),2);convoyFerryLeaving=0;convoyBoardedAt=0;}
 int count=0;for(int i=0;i<4;++i)if(Word(Truck(convoyFerryId),12+i*2))++count;
 if(!convoyFerryLeaving){
  for(int ext=1;ext<255&&count<4;++ext){int id=convoyTracked[ext];if(!id||ConvoyOnFerry(id)||!Near(Pos(id),convoyB,2)||!Near(Pos(id),convoyDock,4))continue;
   Point p=Pos(id);if(!Native(0x43c008,convoyFerryId,id))continue;
   Native(0x41cb5c,id);Native(0x4253ec,id,p.x,p.y);Flags(Thing(id))|=0x200020u;Word(Unit(id),2)=(U16)convoyFerryId;Native(0x43a678,id);if(!count)convoyBoardedAt=frame;++count;
  }
  if(count&&(count==4||frame-convoyBoardedAt>=20*16)){convoyFerryLeaving=1;convoyFerryMove=frame+8;}
  return;
 }
 if(frame<convoyFerryMove)return;convoyFerryMove=frame+8;Point p=Pos(convoyFerryId);
 if(p.x<=0||p.x>=190||p.y<=0||p.y>=190){
  // Detach first, then use native cleanup. Evacuation never enters the loss counter.
  for(int i=0;i<4;++i){int id=Word(Truck(convoyFerryId),12+i*2);Word(Truck(convoyFerryId),12+i*2)=0;if(id>0&&id<2048&&ConvoyAlive(id,Word(Thing(id),2))){int ext=Word(Thing(id),2);if(convoyTracked[ext]==id){convoyTracked[ext]=0;++convoyArrived;}Word(Unit(id),2)=0;Native(0x45a1f4,id,0);Native(0x42bfb4,id);}}
  Native(0x43bbe4,convoyFerryId);convoyFerryId=convoyFerryExt=convoyFerryLeaving=0;convoyBoardedAt=0;return;
 }
 Point next=p;if(convoyDirection==0)--next.y;else if(convoyDirection==1)++next.y;else if(convoyDirection==2)--next.x;else ++next.x;
 // Keep the native 2x2 collision lists in sync with the visible Ferry.
 if(!Native(0x43cae4,convoyFerryId,next.x,next.y,0))return;
 Native(0x43b7e0,convoyFerryId,p.x,p.y);Native(0x43c97c,convoyFerryId,(int)&next);Native(0x43b77c,convoyFerryId,next.x,next.y);Thing(convoyFerryId)[8]^=1;*(U8*)0x4b264c|=5;
}
static void ConvoyTick(U32 frame){
 bool refresh=frame<convoyRetargetFrame||frame-convoyRetargetFrame>=64;if(refresh)convoyRetargetFrame=frame;
 if(lastStandMode!=1)return;ConvoyLossScan();if(convoyLost>=convoyLimit)return;
 ConvoyFerryTick(frame);
 // Native owner/alliance records are initialized after the map setup closes.
 for(int player=1;player<=3;++player){*(U32*)(0x544198+(player-1)*257)|=8;*(U32*)(0x544198+3*257)|=1u<<(player-1);}
 for(int ext=1;ext<255;++ext){int id=convoyTracked[ext];if(!id)continue;
  if(convoyFerryEnabled&&ConvoyOnFerry(id))continue;
  if(!convoyFerryEnabled&&Near(Pos(id),convoyB,3)){convoyTracked[ext]=0;++convoyArrived;Native(0x45a1f4,id,0);Native(0x42bfb4,id);}
  else if(refresh||!Unit(id)[21])Order(id,1,convoyB);
 }
 if(lastStandDuration&&frame>=(U32)lastStandDuration*16)return;
 if(frame<convoyNext)return;convoyNext=frame+convoyInterval*16;
 int available=0,alive=0,objects=0;for(int id=1;id<2048;++id)if(!Thing(id)[1])++objects;for(int ext=1;ext<255;++ext)if(!*(U16*)(0x4ea7a0+ext*120))++available;for(int id=1;id<2048;++id)if(Thing(id)[1]==2&&Word(Thing(id),2)<255&&Word(Unit(id),16)>0)++alive;
 available-=2;if(available>objects-16)available=objects-16;
 if(available>245-alive)available=245-alive;if(available>convoyUnits)available=convoyUnits;if(available<=0)return;
 int placed=0;for(int radius=0;radius<=7&&placed<available;++radius)for(int dy=-radius;dy<=radius&&placed<available;++dy)for(int dx=-radius;dx<=radius&&placed<available;++dx){if(Abs(dx)!=radius&&Abs(dy)!=radius)continue;Point p={(short)(convoyA.x+dx),(short)(convoyA.y+dy)};if(!LastStandGround(p))continue;int id=ConvoySpawn(p);if(id<=0||id>=2048)continue;int ext=Word(Thing(id),2);if(ext<=0||ext>=255)continue;convoyTracked[ext]=(U16)id;++placed;Order(id,1,convoyB);}
}
struct ConvoySaveState {U32 mode,interval,units,limit,next,lost,arrived,ax,ay,bx,by,tracked[255];};
static void ConvoyPack(ConvoySaveState&r){r.mode=lastStandMode;r.interval=convoyInterval;r.units=convoyUnits;r.limit=convoyLimit;r.next=convoyNext;r.lost=convoyLost;r.arrived=convoyArrived;r.ax=convoyA.x;r.ay=convoyA.y;r.bx=convoyB.x;r.by=convoyB.y;for(int i=0;i<255;++i)r.tracked[i]=convoyTracked[i];}
static bool ConvoyValid(const ConvoySaveState&r){if(r.mode==2)return true;if(r.mode!=1||r.interval<15||r.interval>600||r.units<1||r.units>64||r.limit<1||r.limit>500||r.lost>r.limit||r.arrived>1000000||r.ax<1||r.ax>190||r.ay<1||r.ay>190||r.bx<1||r.bx>190||r.by<1||r.by>190||r.ax==r.bx&&r.ay==r.by)return false;for(int i=0;i<255;++i)if(r.tracked[i]>=2048)return false;return true;}
static void ConvoyUnpack(const ConvoySaveState&r){convoyFailSent=false;lastStandMode=r.mode;convoyInterval=r.interval;convoyUnits=r.units;convoyLimit=r.limit;convoyNext=r.next;convoyLost=r.lost;convoyArrived=r.arrived;convoyA={(short)r.ax,(short)r.ay};convoyB={(short)r.bx,(short)r.by};for(int i=0;i<255;++i)convoyTracked[i]=(U16)r.tracked[i];}
