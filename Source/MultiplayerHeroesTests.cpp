#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <initializer_list>
#include <string.h>
#include "VehicleGather-Source.cpp"
static int checks,spawned,spawnOwner;static unsigned randomSeed=1;
static void Check(bool v,const char*m){++checks;if(!v){printf("FAIL %s (%d)\n",m,checks);ExitProcess(1);}}
static void Jump(U32 site,U32 to){*(U8*)site=0xe9;*(U32*)(site+1)=to-site-5;}
static int RandomValue(){randomSeed=randomSeed*1664525u+1013904223u;return (randomSeed>>1)&0x7fffffff;}
__declspec(naked) static void RandomEntry(){__asm{pushad
 call RandomValue
 mov [esp+28],eax
 popad
 ret
}}
static void RecordSpawn(int inn,int hero,int owner){spawned=hero&65535;spawnOwner=owner&65535;}
__declspec(naked) static void SpawnEntry(){__asm{pushad
 push ebx
 push edx
 push eax
 call RecordSpawn
 add esp,12
 mov dword ptr [esp+28],1
 popad
 ret
}}
static void ExistingExcept(int hero){*(U16*)0x4b26d0=0;int previous=0;for(int type=52;type<=65;++type)if(type!=hero){int id=type;Thing(id)[0]=type;Thing(id)[1]=2;Word(Thing(id),77)=0;if(previous)Word(Thing(previous),77)=id;else *(U16*)0x4b26d0=id;previous=id;}}
static void World(int hero,int player=1){HeroRecruitReset();memset((void*)0x4ea7a0,0,255*120);memset((void*)0x5044a0,0,2048*124);memset((void*)0x5440f8,0,257*12);memset((void*)0x544194,0,257*8);*(U32*)0x4b66ec=1;*(U32*)0x612550=1;*(U8*)0x4b342e=0;*(U32*)0x4b66e8=0;spawned=spawnOwner=0;randomSeed=player;ExistingExcept(hero);U8*p=(U8*)(0x5440f8+(player-1)*257);*(U32*)(p+44)=10000;*(U32*)(p+48)=10000;Word(p,56)=100;Word(p,152)=5;Word(p,150)=100;*(U8*)(p+65)=1;*(U8*)(p+42)=(U8)HeroInnRace(hero);*(U8*)(0x544194+(player-1)*257)=4;*(U8*)0x4b342c=(U8)player;if(hero==55)Word(p,152)=30;if(hero==59){Thing(100)[0]=50;Thing(100)[1]=2;Thing(100)[24]=player;Word(Thing(100),2)=100;Word(Unit(100),0)=100;Word(Unit(100),16)=100;}}
static int Choose(int player,int race){return Native(0x4563b8,100,race,player-1);}
static void InvokeHelper(int player,int roll){int site=(int)Thing(3);__asm{pushad
 sub esp,0x18
 mov ecx,site
 mov esi,player
 mov edx,roll
 call HelperRecruitEntry
 add esp,0x18
 popad}}
static void InvokeReject(int id){__asm{pushad
 mov eax,id
 sub esp,16
 lea ebp,[esp+8]
 mov [ebp-8],ax
 call HeroRejectEntry
 add esp,16
 popad}}
int main(){SetErrorMode(0x8003);if(VirtualAlloc((void*)0x400000,0x270000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 1;fread((void*)0x400000,1,0x260000,f);fclose(f);*(void**)0x620564=(void*)GetModuleHandleA;*(void**)0x620568=(void*)GetProcAddress;Jump(0x4562e8,(U32)HeroInnAvailableEntry);Jump(0x45654b,(U32)HeroCampaignGateEntry);memset((void*)0x456681,0x90,10);Jump(0x456094,(U32)SpawnEntry);Jump(0x49a7cc,(U32)RandomEntry);
 int heroes[]={52,53,54,55,56,57,58,59,61,62,63};
 for(int player=1;player<=8;++player)for(int hero:heroes){World(hero,player);Check(HeroInnAvailable(hero,player-1)==1,"multiplayer ignores campaign mission permissions");Check(Choose(player,HeroInnRace(hero))==1&&spawned==hero&&spawnOwner==player,"native randomized selector offers eligible hero for every player slot");ExistingExcept(-1);Check(HeroInnAvailable(hero,player-1)==0,"existing hero cannot be duplicated");Check(Choose(player,HeroInnRace(hero))==0,"native selector rejects all existing heroes");}
 for(int player=1;player<=8;++player)for(int race=0;race<4;++race)for(int hero:heroes){World(hero,player);*(U8*)(0x544122+(player-1)*257)=(U8)race;Check((HeroInnAvailable(hero,player-1)!=0)==(HeroInnRace(hero)==race),"every clan rejects foreign-race Inn visitors");if(HeroInnRace(hero)!=race)Check(Choose(player,race)==0&&spawned==0,"native Inn selector cannot offer a foreign-race hero");}
 World(52);*(U32*)0x544124=999;Check(!Choose(1,0)&&!spawned,"resource threshold remains enforced");*(U32*)0x544124=1000;Check(Choose(1,0)&&spawned==52,"exact threshold permits native offer");
 World(53);*(U16*)0x544130=9;Check(!Choose(1,0),"kill threshold retained");*(U16*)0x544130=10;Check(Choose(1,0)&&spawned==53,"exact kill threshold works");
 World(55);*(U16*)0x544190=29;Check(!Choose(1,2),"clan size threshold retained");*(U16*)0x544190=30;Check(Choose(1,2),"clan size threshold passes at thirty");
 World(58);*(U8*)(0x544151+30)=3;Check(!Choose(1,3),"basic-scout limit retained");*(U8*)(0x544151+30)=2;Check(Choose(1,3),"basic-scout limit passes at two");
 World(62);*(U8*)0x544139=0;Check(!Choose(1,1),"Arcanery requirement retained");*(U8*)0x544139=1;*(U32*)0x544128=4999;Check(!Choose(1,1),"cumulative-resource requirement retained");*(U32*)0x544128=5000;Check(Choose(1,1),"cumulative-resource threshold passes");
 World(63);*(U16*)(0x54418e+257)=100;Check(!Choose(1,1),"Haggus clan comparison retained");*(U16*)(0x54418e+257)=0;Check(Choose(1,1)&&spawned==63,"Haggus multiplayer offer bypasses campaign race/mission only");

 World(52,1);*(U8*)(0x544194+257)=0;*(U8*)(0x544122+257)=0;*(U8*)(0x544194+2*257)=4;*(U8*)(0x544122+2*257)=0;Check(!HeroInnAvailable(52,1)&&HeroInnAvailable(52,2),"same-race human Inn gets first refusal over computer Inn");Thing(200)[0]=52;Thing(200)[1]=2;Thing(200)[24]=1;Word(Thing(200),2)=200;Word(Unit(200),0)=200;Word(Unit(200),16)=100;HeroRecordRejection(200);Thing(201)[0]=52;Thing(201)[1]=2;Thing(201)[24]=3;Word(Thing(201),2)=201;Word(Unit(201),0)=201;Word(Unit(201),16)=100;HeroRecordRejection(201);Check(HeroInnAvailable(52,1),"computer Inn may recruit after all same-race humans reject the hero");
 World(52,1);*(U8*)(0x544194+257)=4;*(U8*)(0x544122+257)=0;Check(HeroInnAvailable(52,0),"human Inns do not block other human Inns"); for(int special:{60,64,65,66}){World(special);Check(!HeroInnAvailable(special),"scenario-only units are not added to the normal pool");}
 for(int player=1;player<=8;++player){World(59,player);U8*p=(U8*)(0x5440f8+(player-1)*257);*(U32*)(p+44)=0;Word(p,152)=100;Check(Choose(player,3)&&spawned==59,"Helper ignores population and resource thresholds");for(int mode=0;mode<4;++mode){*(int*)(0x4b6564+(player-1)*4)=mode;*(int*)(0x4b6684+mode*8)=mode%2?100:90;Check(HelperRecruitCandidate(player,95)==(mode%2!=0),"Helper supplements hero-excluding preferences");Check(!HelperRecruitCandidate(player,20),"normal arrival chance remains random");}ExistingExcept(-1);Check(!HelperRecruitCandidate(player,95),"Helper retains uniqueness");}
 World(52);*(U32*)0x612550=0;Check(!HeroInnAvailable(52),"unsupported network mode retains native gate");
 World(52);*(U32*)0x4b66ec=0;*(U8*)0x4b659a=1;Check(!HeroInnAvailable(52),"campaign restrictions remain native");
 World(52);*(U32*)0x4b66ec=0;*(U8*)0x544122=0;*(U32*)0x4b66e8=0;*(U32*)0x4b2774=1;
 for(int n=0;n<14;++n){U8*entry=(U8*)(0x4b6594+n*10);if(Word(entry,0)==52){*(U32*)(entry+2)=1;entry[6]=entry[7]=0;}}
 Check(HeroInnAvailable(52)==1,"eligible original campaign hero still passes unchanged native helper");
 for(int player=1;player<=8;++player){World(59,player);Thing(100)[24]=player==8?1:player+1;Check(!HeroInnAvailable(59,player-1),"another clan Shaman cannot unlock Helper");Thing(100)[24]=player;Word(Unit(100),16)=0;Check(!HeroInnAvailable(59,player-1),"dead Shaman cannot unlock Helper");Word(Unit(100),16)=100;Thing(100)[0]=51;Check(!HeroInnAvailable(59,player-1),"Guru cannot substitute for Shaman");Thing(100)[0]=50;Check(HeroInnAvailable(59,player-1),"own living Shaman unlocks Helper");Thing(100)[1]=0;Check(!Choose(player,3)&&!spawned,"native hero selector refuses Helper without Shaman");for(int mode=0;mode<4;++mode){*(int*)(0x4b6564+(player-1)*4)=mode;*(int*)(0x4b6684+mode*8)=100;Check(!HelperRecruitCandidate(player,95),"all preference paths require Shaman");}}
 for(int player=1;player<=8;++player)for(int hero:heroes){World(hero,player);int id=200;Thing(id)[0]=hero;Thing(id)[1]=2;Thing(id)[24]=player;Word(Thing(id),77)=*(U16*)0x4b26d0;*(U16*)0x4b26d0=id;Check(!HeroInnAvailable(hero,player-1),"hero waiting in any Inn globally reserves identity");HeroRecordRejection(id);*(U16*)0x4b26d0=Word(Thing(id),77);Thing(id)[1]=0;Check(!HeroInnAvailable(hero,player-1),"rejected hero permanently excluded from rejecting clan");int other=player==8?1:player+1;memcpy((void*)(0x5440f8+(other-1)*257),(void*)(0x5440f8+(player-1)*257),257);if(hero==59){Thing(101)[0]=50;Thing(101)[1]=2;Thing(101)[24]=other;Word(Thing(101),2)=101;Word(Unit(101),0)=101;Word(Unit(101),16)=100;}Check(HeroInnAvailable(hero,other-1),"rejection releases unique hero to another eligible clan");}
 World(59);*(U8*)0x48c1c2=0xc3;Thing(200)[0]=59;Thing(200)[1]=2;Thing(200)[24]=1;InvokeReject(200);Check(HeroRejectedBy(59,0)&&!HeroRejectedBy(59,1),"native rejection hook records correct clan only");
 FILE*save=fopen("work/hero-rejections/save-fixture.NSV","wb");Check(save!=0,"create rejection save fixture");char sig[10]={};fwrite(sig,1,10,save);for(int i=0;i<25;++i){U32 h[2]={1,1};fwrite(h,1,8,save);fputc(0,save);}fclose(save);GetFullPathNameA("work/hero-rejections/save-fixture.NSV",260,(char*)0x4b48e2,0);strcpy((char*)0x4b49e6,(char*)0x4b48e2);HeroRecruitSave();HeroRecruitReset();HeroRecruitRestore();Check(HeroRejectedBy(59,0)&&!HeroRejectedBy(59,1),"save and reload retain clan rejection history");heroRecruitSave.check^=1;HeroRecruitReset();Check(!HeroRecruitRestoreRecord(heroRecruitSave)&&!HeroRejectedBy(59,0),"corrupt rejection record rejected");HeroRecordRejection(200);HeroRecruitReset();Check(!HeroRejectedBy(59,0),"new match clears rejection history");
 *(U8*)0x4568f9=0xc3;*(U8*)0x456840=0xc3;
 for(int player=1;player<=8;++player){World(59,player);Word(Thing(3),2)=100;*(int*)(0x4b6564+(player-1)*4)=1;*(int*)(0x4b6684+8)=100;InvokeHelper(player,95);Check(spawned==59&&spawnOwner==player,"live-hook ABI supplements worker/mercenary arrival for every slot");World(59,player);*(int*)(0x4b6564+(player-1)*4)=1;*(int*)(0x4b6684+8)=100;InvokeHelper(player,20);Check(!spawned,"live-hook ABI preserves ordinary low roll");}
 printf("PASS %d multiplayer hero availability, native selector, eight-player, prerequisites, uniqueness and campaign-isolation checks.\n",checks);return 0;}


