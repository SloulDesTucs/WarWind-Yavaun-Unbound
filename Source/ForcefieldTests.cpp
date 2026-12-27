#include <windows.h>
#include <cstdio>
#include <cstring>
#define ROUTE_TEST
#include "LandRoutes-Source.cpp"
static U8*Thing(int id){return (U8*)(0x5044a0+id*124);}static U16&Word(U8*p,int n){return *(U16*)(p+n);}static U8*Unit(int id){return (U8*)(0x4ea7a0+Word(Thing(id),2)*120);}
static bool Eligible(){return true;}
static int Native(U32,int,int,int=0,int=0);
static const char* WallArtworkResource(U32){return 0;}
static const char* HallHeroResource(U32){return 0;}
#include "Forcefield-Source.h"
static int checks;
static void Check(bool v,const char*n){++checks;if(!v){printf("FAIL %s\n",n);ExitProcess(1);}}
static U8* Obj(int id){return (U8*)(0x5044a0+124*id);}
static void Actor(int owner){Obj(1)[0]=13;Obj(1)[1]=2;Obj(1)[24]=owner;}
static void Field(int id,int owner,int x,int y){U8*t=Obj(id);t[0]=2;t[1]=5;t[24]=owner;*(short*)(t+4)=x;*(short*)(t+6)=y;*(U16*)(0x4f1f28+2*(y*192+x))=id;}
static void Reset(){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4f1f28,0,192*192*2);memset((void*)0x544198,0,8*257);}
static void Hook(U32 a,void(*fn)()){*(U8*)a=0xe9;*(U32*)(a+1)=(U32)fn-a-5;}
static int Native(U32 fn,int a,int d,int b,int c){int out;__asm{pushad
 mov eax,a
 mov edx,d
 mov ebx,b
 mov ecx,c
 call fn
 mov out,eax
 popad
 }return out;}
int main(int argc,char**argv){
 if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 if(argc!=2)return 2;FILE*f=fopen(argv[1],"rb");if(!f)return 2;fread((void*)0x400000,1,0x260000,f);fclose(f);
 Hook(0x41094c,ForcefieldTextEntry);
 Check(!strcmp((const char*)Native(0x41094c,0x80000023,0),"F<o>rcefield  70R"),"native tooltip name and price");
 const U32 textIds[]={0x8000006e,0x800000b9,0x80000104,0x80000549,0x80000627,0x80000628,0x80000629,0x8000062a};
 for(U32 key:textIds){const char*value=(const char*)Native(0x41094c,key,0);Check(value&&(strstr(value,"Forcefield")||strstr(value,"F<o>rcefield"))&&!strstr(value,"Offensive"),"all related text resources renamed");}
 static char original[]="unchanged native text";static U32 offsets[32]={};*(U32*)0x4c2a00=(U32)original;*(U32*)0x4c2a04=(U32)offsets;
 Check(!strcmp((const char*)Native(0x41094c,0x80000011,0),original),"unrelated resource native fallback ABI");
 const U16 costs[]={70,60,45,60};for(int race=0;race<4;++race){*(U16*)(0x4b62ba+race*2)=costs[race];Check(*(U16*)(0x4b62ba+race*2)==*(U16*)(0x4b62b0+race*2)+10,"actual racial cost table is solid plus ten");}
 Hook(0x425568,ForcefieldStepEntry);Hook(0x43cae4,ForcefieldVehicleEntry);
 for(int a=1;a<=8;++a)for(int b=1;b<=8;++b){Reset();Actor(a);Field(2,b,30,30);Point p={30,30};Check(ForcefieldStep(1,&p)==(a!=b),"ownership");Check(Native(0x425568,1,(int)&p)==(a==b),"native ground ABI and ownership");
  if(a!=b){*(U8*)(0x544198+(a-1)*257)|=1u<<(b-1);Check(ForcefieldStep(1,&p),"one-way alliance blocked");*(U8*)(0x544198+(b-1)*257)|=1u<<(a-1);Check(!ForcefieldStep(1,&p),"mutual ally passes");Check(Native(0x425568,1,(int)&p)==1,"native allied pass");}
 }
 Reset();Actor(1);Field(2,2,31,31);Check(ForcefieldVehicleStep(1,30,30),"vehicle corner");Check(Native(0x43cae4,1,30,30,1)==0,"native vehicle ABI");Check(!ForcefieldActorBlocked(-1,31,31,1),"anonymous terrain unchanged");Check(!ForcefieldActorBlocked(2048,31,31,1),"invalid actor");Check(!ForcefieldTileBlocked(1,-1,0),"outside tile");
 Reset();Actor(1);Field(2,0,30,30);Check(ForcefieldActorBlocked(1,30,30,1),"neutral blocks player");Obj(2)[0]=1;Check(!ForcefieldActorBlocked(1,30,30,1),"solid wall unchanged");
 Reset();U8 bits[4608];memset(bits,255,sizeof(bits));for(int y=0;y<191;++y)Field(y+1,2,20,y);Check(ForcefieldRouteOverlay(bits,1,false),"enemy overlay");Check(!Pass(bits,20,10)&&Pass(bits,20,191),"barrier opening");Check(Route(bits,10,10,30,10,parents,frontier)==10*192+30+1,"detour through opening");
 memset(bits,255,sizeof(bits));Check(!ForcefieldRouteOverlay(bits,2,false)&&Pass(bits,20,10),"owner route");memset(bits,255,sizeof(bits));ForcefieldRouteOverlay(bits,1,true);Check(!Pass(bits,19,10)&&!Pass(bits,20,10)&&Pass(bits,18,10),"vehicle anchors");
 Reset();Actor(1);Field(2,1,30,30);*(U16*)(Obj(2)+14)=2;Check(!ForcefieldTileBlocked(1,30,30),"cycle bounded");
 Reset();memset((void*)0x4ea7a0,0,255*120);Obj(1)[0]=14;Obj(1)[1]=2;Obj(1)[24]=1;*(U16*)(Obj(1)+2)=1;*(U16*)(0x4ea7a0+120)=1;*(U16*)(0x4ea7a0+120+16)=45;*(U8*)0x544122=0;*(U32*)0x544124=70;
 Hook(0x4508dc,ForcefieldAvailabilityEntry);Hook(0x436acc,ForcefieldConstructionEntry);
 Check(ForcefieldCanBuild(1),"living Tha Architect eligible");Check(Native(0x4508dc,1,8,14)==0,"Architect menu has no extra prerequisites");*(U32*)0x544124=69;Check(Native(0x4508dc,1,8,14)==1,"Architect requires actual price");*(U32*)0x544124=70;
 for(int race=0;race<4;++race){*(U8*)0x544122=race;for(int type=12;type<52;++type){Obj(1)[0]=type;Check((Native(0x4508dc,1,8,type)&0x10000)==((race==0&&type==14)?0:0x10000),"all clan/type menu restrictions");Check(ForcefieldCanBuild(1)==(race==0&&type==14),"all clan/type order restrictions");}}
 Obj(1)[0]=43;*(U8*)0x544122=3;*(int*)0x4b3ae4=0;*(U32*)0x544124=1000;Native(0x436acc,1,5,2,0x4b62ba);Check(*(U32*)0x544124==1000&&*(int*)0x4b3ae4==0,"forbidden native construction cannot charge or start timer");

 for(int owner=1;owner<=8;++owner)for(int race=0;race<4;++race){Reset();*(U8*)(0x544122+(owner-1)*257)=race;Check(RoadOwnerAllowed(owner)==(race==1||race==2),"road access follows player clan, all slots");
  for(int menu=9;menu<=10;++menu){int type=race==0?14:race==1?24:race==2?34:44;*(U32*)(0x544124+(owner-1)*257)=9999;int value=Native(0x4508dc,owner,menu,type);if(race==0||race==3)Check(value==0x10000,"forbidden clans hide both road menu entries");else Check(RestrictedBuildAvailability(owner,menu,type)==-1,"allowed clans retain native road eligibility checks");}
  if(race==0||race==3)for(int type=3;type<=4;++type){Obj(1)[1]=2;Obj(1)[0]=race==0?14:44;Obj(1)[24]=owner;Word(Obj(1),2)=1;Word(Unit(1),0)=1;Word(Unit(1),16)=45;*(int*)0x4b3ae4=0;*(U32*)(0x544124+(owner-1)*257)=9999;Native(0x436acc,1,5,type,type==3?0x4b62ce:0x4b62c4);Check(*(U32*)(0x544124+(owner-1)*257)==9999&&*(int*)0x4b3ae4==0,"forbidden native road start never charges or creates timer");}
 }
 Check(!RoadOwnerAllowed(0)&&!RoadOwnerAllowed(9),"invalid road owner rejected");
 printf("Forcefield tests: %d passed\n",checks);return 0;
}


