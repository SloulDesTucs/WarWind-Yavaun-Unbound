#include "LastStandProgression-Source.h"
#include "LastStandCreatureMix-Source.h"
// Last Stand waves: native owner-0 creatures, no hostile player slot.
static int lastStandDuration=0,lastStandProgressive=1;
static bool lastStandEnabled;static int lastStandInterval=120,lastStandGroups=2,lastStandUnits=4,lastStandSize=192;
static U32 lastStandNext,lastStandFrame,lastStandRetargetFrame;static int lastStandWave;static U8 lastStandOwned[2048];static U16 lastStandTarget[2048];
static int LastStandProfile(const char*path,const char*key,int fallback){typedef unsigned(__stdcall *ProfileFn)(const char*,const char*,int,const char*);return (*(ProfileFn*)0x620298)("General",key,fallback,path);}
static void LastStandReadMix(const char*path){
 int fallback=LastStandProfile(path,"WaveCreature",7);if(fallback<0||fallback>=12)fallback=7;
 typedef unsigned(__stdcall *ProfileFn)(const char*,const char*,int,const char*);
 for(int i=0;i<12;++i){char key[8]={'T','y','p','e',0,0,0,0};if(i<10)key[4]=(char)('0'+i);else{key[4]='1';key[5]=(char)('0'+i-10);}int n=(*(ProfileFn*)0x620298)("WaveCreatures",key,i==fallback?100:0,path);lastStandMix[i]=n<0?0:n>100?100:n;}
 if(!LastStandMixTotal()){for(int i=0;i<12;++i)lastStandMix[i]=i==fallback?100:0;}
 lastStandSerial=0;
}
static int LastStandClamp(int n,int lo,int hi);
static bool LastStandGround(Point p);
#include "Convoy-Source.h"
static bool LastStandPath(int window,char*path){
 if(*(U32*)0x612550!=1)return false;int combo=TeamItem()(window,300),row=TeamSend()(combo,0x147,0,0);if(row<0)return false;
 int index=TeamSend()(combo,0x150,row,0);if(index<0||index>=*(int*)0x612af8)return false;char*record=(char*)(*(U32*)0x612760+index*294);CommunityEntry*external=CommunityRecord(record);
 if(external)CommunityCopy(path,external->scenario,1024);else{path[0]=0;Native(0x486b34,(int)path);int n=0;while(n<700&&path[n])++n;CommunityCopy(path+n,"network\\",1024-n);n+=8;CommunityCopy(path+n,record,1024-n);}
 int type=LastStandProfile(path,"CommunityType",0);return LastStandProfile(path,"CommunityMap",0)==1&&(type==1||type==2);
}
static bool LastStandSelected(int window){char path[1024];return LastStandPath(window,path);}
static bool ConvoySelected(int window){char path[1024];return LastStandPath(window,path)&&LastStandProfile(path,"CommunityType",0)==1;}
static int LastStandClamp(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
static void LastStandConfigure(int window){
 char path[1024];lastStandEnabled=LastStandPath(window,path);lastStandFrame=lastStandRetargetFrame=0;lastStandWave=0;for(int i=0;i<2048;++i){lastStandOwned[i]=0;lastStandTarget[i]=0;}if(!lastStandEnabled)return;
 lastStandMode=LastStandProfile(path,"CommunityType",2);ConvoyConfigure(path);
 LastStandReadMix(path);
 lastStandInterval=LastStandClamp(LastStandProfile(path,"WaveSeconds",120),15,600);lastStandGroups=LastStandClamp(LastStandProfile(path,"WaveGroups",2),1,8);lastStandUnits=LastStandClamp(LastStandProfile(path,"WaveUnits",4),1,64);lastStandSize=LastStandProfile(path,"PlayableSize",192);if(lastStandSize!=96&&lastStandSize!=144&&lastStandSize!=192)lastStandSize=192;
 lastStandDuration=LastStandProfile(path,"SurvivalSeconds",0);if(lastStandDuration!=0)lastStandDuration=LastStandClamp(lastStandDuration,60,10800);
 if(SetupActive(window)){int duration=SetupDurationSeconds(window);lastStandDuration=duration>=0?duration:0;}
 if(lastStandMode==1&&lastStandDuration==0&&!SetupActive(window))lastStandDuration=2100;
 lastStandProgressive=LastStandProfile(path,"WaveProgression",1)?1:0;
 if(lastStandProgressive&&lastStandInterval<60)lastStandInterval=60;
 lastStandNext=(U32)LastStandClamp(LastStandProfile(path,"FirstWaveSeconds",480),0,1800)*16;
}
static bool LastStandRunning(){return lastStandEnabled&&*(U32*)0x4b66ec==1&&*(U32*)0x612550==1;}
static bool LastStandDefender(int id){if(id<=0||id>=2048)return false;U8*t=Thing(id);int owner=t[24];if(lastStandMode==1&&ConvoyAlive(id,Word(t,2)))return !(Flags(t)&0x200020);if(owner<1||owner>3)return false;if(t[1]==2)return Word(t,2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&!(Flags(t)&0x200020);if(t[1]==1)return Word(t,2)<50&&*(U16*)(0x503f2a+Word(t,2)*7)>0;return false;}
static int LastStandFind(Point p){int found=0,best=999999;for(int id=1;id<2048;++id)if(LastStandDefender(id)){int d=Distance(p,Pos(id));if(d<best){best=d;found=id;}}return found;}
static bool LastStandGround(Point p){if(!Inside(p))return false;int cell=p.y*192+p.x;U16 w=*(U16*)(0x4f1f28+cell*2);return !(w&2047)&&(w>>11==31||w>>11==29)&&Native(0x425568,-1,(int)&p,1);}
static int LastStandSpawn(Point p,int creature){int id;int x=p.x,y=p.y;__asm{pushad
 push 0
 push 0
 push y
 mov eax,creature
 mov edx,2
 xor ebx,ebx
 mov ecx,x
 mov esi,0x42c75c
 call esi
 mov id,eax
 popad
 }return id&65535;}
static void LastStandTick(U32 frame){
 if(!LastStandRunning()||*(U16*)0x4b26ca||*(U8*)0x650000||frame==lastStandFrame)return;if(frame<lastStandFrame){lastStandNext=(frame/(lastStandInterval*16)+1)*lastStandInterval*16;}lastStandFrame=frame;
 ConvoyTick(frame);if(lastStandMode==1&&convoyLost>=convoyLimit)return;
 // Use simulation time (16 ticks/second), so pause and save/load do not advance the clock.
 if(lastStandDuration&&frame>=(U32)lastStandDuration*16)return;
 if(frame<lastStandRetargetFrame||frame-lastStandRetargetFrame>=64){lastStandRetargetFrame=frame;for(int id=1;id<2048;++id)if(lastStandOwned[id]){U8*t=Thing(id);if(t[1]!=2||t[0]>=12||t[24]||Word(t,2)>=255||!Word(Unit(id),16)){lastStandOwned[id]=0;continue;}int target=lastStandTarget[id];int nearby=LastStandFind(Pos(id));if(!LastStandDefender(target)||(nearby&&Distance(Pos(id),Pos(nearby))<=100&&Distance(Pos(id),Pos(nearby))<Distance(Pos(id),Pos(target))))target=nearby;if(target){lastStandTarget[id]=(U16)target;if(Word(Unit(id),2)!=target||!Unit(id)[21])Order(id,1,Pos(target),target);}}}
 if(frame<lastStandNext)return;
 ++lastStandWave;LastStandWavePlan plan=LastStandPlan(lastStandWave,lastStandGroups,lastStandUnits,lastStandInterval,lastStandProgressive!=0);
 lastStandNext=frame+plan.interval*16;
 int lo=(192-lastStandSize)/2+8,hi=191-lo;Point origins[8]={{96,(short)lo},{96,(short)hi},{(short)hi,96},{(short)lo,96},{(short)lo,(short)lo},{(short)hi,(short)hi},{(short)hi,(short)lo},{(short)lo,(short)hi}};
 int alive=0;for(int id=1;id<2048;++id)if(Thing(id)[1]==2&&Word(Thing(id),2)<255&&Word(Unit(id),16)>0)++alive;
 int freeUnits=0,freeObjects=0;for(int ext=1;ext<255;++ext)if(!*(U16*)(0x4ea7a0+ext*120))++freeUnits;for(int id=1;id<2048;++id)if(!Thing(id)[1])++freeObjects;int available=(lastStandMode==1?237:245)-alive;if(available>freeUnits-4)available=freeUnits-4;if(available>freeObjects-16)available=freeObjects-16;if(available<plan.groups)return;int per=plan.units;if(per>available/plan.groups)per=available/plan.groups;
 for(int group=0;group<plan.groups;++group){Point origin=origins[group];int target=LastStandFind(origin);if(!target)break;int placed=0;for(int radius=0;radius<=7&&placed<per;++radius)for(int dy=-radius;dy<=radius&&placed<per;++dy)for(int dx=-radius;dx<=radius&&placed<per;++dx){if(Abs(dx)!=radius&&Abs(dy)!=radius)continue;Point p={(short)(origin.x+dx),(short)(origin.y+dy)};if(!LastStandGround(p))continue;int id=LastStandSpawn(p,LastStandCreature());if(id<=0||id>=2048)continue;++lastStandSerial;lastStandOwned[id]=1;lastStandTarget[id]=(U16)target;++placed;Order(id,1,Pos(target),target);}}
}
extern "C" int __cdecl LastStandVictory(){if(!LastStandRunning())return -1;if(lastStandMode==1){ConvoyLossScan();if(convoyLost>=convoyLimit)return 0;}return lastStandDuration&&*(U32*)0x542530>=(U32)lastStandDuration*16?1:0;}
extern "C" __declspec(naked) void LastStandVictoryEntry(){__asm{
 pushad
 call LastStandVictory
 cmp eax,-1
 je native_victory
 mov [esp+28],eax
 popad
 ret
 native_victory:
 popad
 push ebx
 push ecx
 push edx
 push esi
 push edi
 push ebp
 push 0x459952
 ret
}}
// Append a versioned record after native save data. Native readers consume their
// own blocks; ordinary maps have no record and never enable this mode on load.
struct LastStandSaveRecord {U32 magic,version,interval,groups,units,size,next,wave,frame,duration,progressive,mix[12],serial;ConvoySaveState convoy;U32 ferry[9];U32 check;};
static U32 LastStandCheck(const LastStandSaveRecord&r){const U32*p=(const U32*)&r;U32 h=2166136261u;for(int i=0;i<(int)sizeof(r)/4-1;++i)h=(h^p[i])*16777619u;return h;}
static void LastStandSave(){
 if(!LastStandRunning())return;LastStandSaveRecord r={0x534c5743,6,(U32)lastStandInterval,(U32)lastStandGroups,(U32)lastStandUnits,(U32)lastStandSize,lastStandNext,(U32)lastStandWave,*(U32*)0x542530,(U32)lastStandDuration,(U32)lastStandProgressive,{0},lastStandSerial,{},{},0};ConvoyPack(r.convoy);U32 ferry[9]={(U32)convoyFerryEnabled,(U32)convoyFerryId,(U32)convoyFerryExt,(U32)convoyFerryLeaving,(U32)convoyDirection,convoyBoardedAt,convoyFerryMove,(U32)convoyDock.x,(U32)convoyDock.y};for(int i=0;i<9;++i)r.ferry[i]=ferry[i];for(int i=0;i<12;++i)r.mix[i]=(U32)lastStandMix[i];r.check=LastStandCheck(r);
 typedef HANDLE(WINAPI*OpenFn)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);typedef BOOL(WINAPI*WriteFn)(HANDLE,LPCVOID,DWORD,LPDWORD,LPOVERLAPPED);typedef BOOL(WINAPI*CloseFn)(HANDLE);
 HANDLE h=SETUP_API(OpenFn,"KERNEL32.dll","CreateFileA")((char*)0x4b48e2,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;DWORD done=0;SETUP_API(WriteFn,"KERNEL32.dll","WriteFile")(h,&r,sizeof(r),&done,0);SETUP_API(CloseFn,"KERNEL32.dll","CloseHandle")(h);
}
static void LastStandRestore(){
 lastStandRetargetFrame=convoyRetargetFrame=0;lastStandEnabled=false;for(int i=0;i<2048;++i){lastStandOwned[i]=0;lastStandTarget[i]=0;}if(*(U32*)0x4b66ec!=1||*(U32*)0x612550!=1)return;
 typedef HANDLE(WINAPI*OpenFn)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);typedef BOOL(WINAPI*ReadFn)(HANDLE,LPVOID,DWORD,LPDWORD,LPOVERLAPPED);typedef DWORD(WINAPI*SeekFn)(HANDLE,LONG,PLONG,DWORD);typedef BOOL(WINAPI*CloseFn)(HANDLE);
 HANDLE h=SETUP_API(OpenFn,"KERNEL32.dll","CreateFileA")((char*)0x4b49e6,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;LastStandSaveRecord r={};DWORD done=0;
 if(SETUP_API(SeekFn,"KERNEL32.dll","SetFilePointer")(h,-(LONG)sizeof(r),0,FILE_END)!=INVALID_SET_FILE_POINTER)SETUP_API(ReadFn,"KERNEL32.dll","ReadFile")(h,&r,sizeof(r),&done,0);// Read older timed/static saves without changing their rules.
 if(done!=sizeof(r)||r.magic!=0x534c5743||r.version!=6){
  bool restored=false;
  int sizes[5]={291,25,12,11,10};for(int candidate=0;candidate<5&&!restored;++candidate){
   int words=sizes[candidate];U32 old[291]={};done=0;
   if(SETUP_API(SeekFn,"KERNEL32.dll","SetFilePointer")(h,-words*4,0,FILE_END)!=INVALID_SET_FILE_POINTER)SETUP_API(ReadFn,"KERNEL32.dll","ReadFile")(h,old,words*4,&done,0);
   U32 check=2166136261u;for(int i=0;i<words-1;++i)check=(check^old[i])*16777619u;
   if(done==(U32)words*4&&old[0]==0x534c5743&&old[1]==(U32)(words==291?5:words==25?4:words-9)&&old[words-1]==check){
    U32*dst=(U32*)&r;for(int i=0;i<9;++i)dst[i]=old[i];r.version=6;if(words==291){for(int i=9;i<290;++i)dst[i]=old[i];r.check=LastStandCheck(r);restored=true;continue;}r.duration=words>=11?old[9]:2100;r.progressive=words>=12?old[10]:0;for(int i=0;i<12;++i)r.mix[i]=words==25?old[11+i]:i==7?100:0;r.serial=words==25?old[23]:0;r.convoy.mode=2;r.check=LastStandCheck(r);restored=true;
   }
  }
  done=restored?sizeof(r):0;
 }
 SETUP_API(CloseFn,"KERNEL32.dll","CloseHandle")(h);
 if(done!=sizeof(r)||r.magic!=0x534c5743||r.version!=6||(r.duration!=0&&r.duration<60)||r.duration>10800||r.progressive>1||r.check!=LastStandCheck(r)||r.interval<15||r.interval>600||r.groups<1||r.groups>8||r.units<1||r.units>64||(r.size!=96&&r.size!=144&&r.size!=192)||(r.duration&&(r.frame>r.duration*16||r.next>r.duration*16+1800*16))||r.wave>r.frame/(15*16)+1||(r.next>r.frame&&r.next-r.frame>1800*16))return;
 if(!ConvoyValid(r.convoy)||r.convoy.mode==1&&r.duration==0)return;
 if(r.ferry[0]>1||r.ferry[1]>=2048||r.ferry[2]>=100||r.ferry[3]>1||r.ferry[4]>3||r.ferry[7]>190||r.ferry[8]>190)return;
 ConvoyUnpack(r.convoy);convoyFerryEnabled=r.ferry[0];convoyFerryId=r.ferry[1];convoyFerryExt=r.ferry[2];convoyFerryLeaving=r.ferry[3];convoyDirection=r.ferry[4];convoyBoardedAt=r.ferry[5];convoyFerryMove=r.ferry[6];convoyDock={(short)r.ferry[7],(short)r.ferry[8]};
 int mixTotal=0;for(int i=0;i<12;++i){if(r.mix[i]>100)return;mixTotal+=r.mix[i];}if(!mixTotal)return;
 for(int i=0;i<12;++i)lastStandMix[i]=(int)r.mix[i];lastStandSerial=r.serial;
 lastStandEnabled=true;lastStandProgressive=r.progressive;lastStandDuration=r.duration;lastStandInterval=r.interval;lastStandGroups=r.groups;lastStandUnits=r.units;lastStandSize=r.size;lastStandNext=r.next;lastStandWave=r.wave;lastStandFrame=r.frame;*(U32*)0x542530=r.frame;*(U32*)0x61a1ec=r.frame;
 for(int id=1;id<2048;++id)if(Thing(id)[1]==2&&Thing(id)[0]<12&&lastStandMix[Thing(id)[0]]>0&&!Thing(id)[24]&&Word(Thing(id),2)<255&&Word(Unit(id),16)>0){lastStandOwned[id]=1;lastStandTarget[id]=(U16)LastStandFind(Pos(id));}
}
extern "C" __declspec(naked) void LastStandSaveEntry(){__asm{
 pushfd
 pushad
 call TacticsSave
 call HeroRecruitSave
 call InsightSave
 call AutocastSave
 call WallPlansSave
 call ColourSave
 call LastStandSave
 call GoalSave
 popad
 popfd
 mov eax,1
 push 0x448acb
 ret
}}
extern "C" __declspec(naked) void LastStandAutoSaveEntry(){__asm{
 pushfd
 pushad
 call TacticsSave
 call HeroRecruitSave
 call InsightSave
 call AutocastSave
 call WallPlansSave
 call ColourSave
 call LastStandSave
 call GoalSave
 popad
 popfd
 mov eax,1
 push 0x448c29
 ret
}}
