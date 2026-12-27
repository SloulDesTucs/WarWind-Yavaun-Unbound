#include "Autocast-Protocol.h"
extern "C" { AutocastState AutocastControl={0x41435757,0,{}}; }
static U32 autocastFrame;
static U16 autocastReserved[2048];
static U32 autocastReservedAt[2048];
static void AutocastReset(){memset(AutocastControl.units,0,sizeof(AutocastControl.units));memset(autocastReserved,0,sizeof(autocastReserved));memset(autocastReservedAt,0,sizeof(autocastReservedAt));autocastFrame=0;}
static bool AutocastAlive(int id,bool hired=true){if(id<1||id>=2048)return false;U8*t=Thing(id);int e=Word(t,2);return t[1]==2&&t[0]<=70&&e>0&&e<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0&&Unit(id)[21]!=2&&Unit(id)[21]!=3&&(!hired||(Flags(t)&0x80))&&!(Flags(t)&0x200020)&&Inside(Pos(id));}
static bool AutocastKnown(int id,int spell){
 if(!AutocastAlive(id))return false;int race=Native(0x42b3c0,id),first=AutocastFirst(race),bit=spell-first;
 return first>=0&&bit>=0&&bit<AutocastCount(race)&&(Unit(id)[39]&(1u<<bit));
}
static bool AutocastMilitary(int id){if(!AutocastAlive(id)||Worker(id))return false;int role=*(U8*)(0x4b3c38+Thing(id)[0]*32);return role==1||(role>=4&&role<=13);}
static bool AutocastInReach(int caster,int target,int spell){
 int vision=Unit(caster)[28],range=*(U8*)(0x4b63ef+spell*18);if(range==255)range=vision;if(range>vision)range=vision;
 if(!Near(Pos(caster),Pos(target),range))return false;
 // A caster always knows itself; allied stealth must not hide buff targets.
 if(caster==target||Thing(caster)[24]==Thing(target)[24])return true;
 int owner=Thing(caster)[24];Point p=Pos(target);
 if(GoalAllied(owner,Thing(target)[24]))return Native(0x42aa9c,owner-1,1,p.x/2,p.y/2)!=0;
 return GoalSpotted(owner,target);
}
#ifndef AUTOCAST_FIXTURE
struct AutocastSaveRecord{U32 size,count,magic,version,check;AutocastUnit units[255];};
static AutocastSaveRecord autocastSave;
static U32 AutocastCheck(const AutocastSaveRecord&r){U32 hash=2166136261u;const U8*p=(const U8*)r.units;for(unsigned i=0;i<sizeof(r.units);++i)hash=(hash^p[i])*16777619u;return hash^r.magic^r.version;}
static bool AutocastRestoreRecord(const AutocastSaveRecord&r){
 if(r.size!=1||r.count!=sizeof(r)-8||r.magic!=0x53414357||r.version!=1||r.check!=AutocastCheck(r))return false;
 for(int e=1;e<255;++e){const AutocastUnit&m=r.units[e];if(!m.actor)continue;
  if(!AutocastAlive(m.actor)||Word(Thing(m.actor),2)!=e||Thing(m.actor)[24]!=m.owner||Thing(m.actor)[0]!=m.type)return false;
  for(int spell=0;spell<20;++spell)if(spell!=10&&(m.modes[spell]&~AutocastModes(spell)))return false;
 }
 memcpy(AutocastControl.units,r.units,sizeof(r.units));for(int e=0;e<255;++e)AutocastControl.units[e].modes[10]=0;autocastFrame=*(U32*)0x542530;return true;
}
static void AutocastSave(){
 bool any=false;for(int e=1;e<255;++e)for(int s=0;s<20;++s)if(AutocastControl.units[e].modes[s])any=true;if(!any)return;
 autocastSave.size=1;autocastSave.count=sizeof(autocastSave)-8;autocastSave.magic=0x53414357;autocastSave.version=1;memcpy(autocastSave.units,AutocastControl.units,sizeof(autocastSave.units));autocastSave.check=AutocastCheck(autocastSave);
 HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b48e2,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;DWORD done=0;SETUP_API(BOOL(WINAPI*)(HANDLE,LPCVOID,DWORD,LPDWORD,LPOVERLAPPED),"KERNEL32.dll","WriteFile")(h,&autocastSave,sizeof(autocastSave),&done,0);SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);
}
static void AutocastRestore(){
 AutocastReset();HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b49e6,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;
 typedef BOOL(WINAPI*ReadFn)(HANDLE,LPVOID,DWORD,LPDWORD,LPOVERLAPPED);typedef DWORD(WINAPI*SeekFn)(HANDLE,LONG,PLONG,DWORD);ReadFn read=SETUP_API(ReadFn,"KERNEL32.dll","ReadFile");SeekFn seek=SETUP_API(SeekFn,"KERNEL32.dll","SetFilePointer");DWORD done=0;bool ok=seek(h,10,0,FILE_BEGIN)!=INVALID_SET_FILE_POINTER,found=false;
 for(int i=0;i<10000&&ok;++i){U32 header[2];ok=read(h,header,8,&done,0)&&done==8;if(!ok)break;
  if(i>=25&&header[0]==1&&header[1]==sizeof(autocastSave)-8){autocastSave.size=header[0];autocastSave.count=header[1];ok=read(h,&autocastSave.magic,header[1],&done,0)&&done==header[1];if(ok&&autocastSave.magic==0x53414357){found=true;break;}}
  else{ok=header[0]&&header[1]&&header[0]<1000000&&header[1]<1000000&&header[0]<=64000000/header[1];if(ok)ok=seek(h,header[0]*header[1],0,FILE_CURRENT)!=INVALID_SET_FILE_POINTER;}
 }
 SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);if(ok&&found)AutocastRestoreRecord(autocastSave);
}
#endif
static bool AutocastTarget(int caster,int target,int spell,unsigned modes){
 if(!AutocastAlive(target)||!AutocastInReach(caster,target,spell))return false;
 int owner=Thing(caster)[24];bool allied=GoalAllied(owner,Thing(target)[24]);
 if(spell==17)return target==caster&&(Unit(caster)[35]&31)!=31&&Unit(caster)[18]>=20;
 if(AutocastHostile(spell))return !allied&&AutocastMilitary(target)&&(spell!=2||Unit(target)[21]!=4)&&!autocastReserved[target];
 if(spell==16){
  if(!allied||autocastReserved[target])return false;
  int hp=Word(Unit(target),16),maximum=Word((U8*)(0x4b3c38+Thing(target)[0]*32),1);
  if(hp<=0||maximum<=0||maximum-hp<8)return false;
  if(target==caster)return (modes&1)!=0;
  return ((modes&4)&&Worker(target))||((modes&2)&&AutocastMilitary(target));
 }
 if(!allied||Thing(target)[27]||autocastReserved[target])return false;
 if(spell==7&&*(U8*)(0x4b3c38+Thing(target)[0]*32)==1)return false; // Blood Boil excludes leaders.
 if(target==caster)return (modes&1)!=0;
 return ((modes&4)&&Worker(target))||((modes&2)&&AutocastMilitary(target));
}
static bool AutocastFearSafe(int caster,int target){
 // Fear's native area includes allies and workers. Never automate a cast
 // that can hit either, or a military unit which already has another buff.
 for(int id=1;id<2048;++id)if(id!=caster&&AutocastAlive(id,false)&&Near(Pos(id),Pos(target),4))
  if(!(Flags(Thing(id))&0x80)||GoalAllied(Thing(caster)[24],Thing(id)[24])||!AutocastMilitary(id)||Thing(id)[27])return false;
 return true;
}
static void AutocastIssue(int id,int spell,int target){
 Point p=Pos(target);int code=50+spell,arg=0,tile=p.y*192+p.x;
 // Automatic casts are reproducible local inputs, not AI observations.
 ReplayObserve(1,id,code,arg,tile);internalOrder=true;
 __asm{pushad
 push tile
 mov eax,1
 mov edx,id
 mov ebx,code
 mov ecx,arg
 call OriginalAction
 popad}
 internalOrder=false;
}
static void AutocastTick(U32 frame){
 if(!AutocastControl.enabled||!Eligible()||*(U32*)0x65c000!=0x57494445||*(U8*)0x650000||WallReplayPlayback())return;
 if(frame>=autocastFrame&&frame-autocastFrame<8)return;autocastFrame=frame;
 for(int t=1;t<2048;++t)if(autocastReserved[t]&&(frame<autocastReservedAt[t]||frame-autocastReservedAt[t]>=64||!AutocastAlive(t)||Thing(t)[27]||Unit(t)[21]==4))autocastReserved[t]=0;
 for(int e=1;e<255;++e){AutocastUnit&m=AutocastControl.units[e];int id=m.actor;if(!id)continue;
  if(!AutocastAlive(id)||Word(Thing(id),2)!=e||Thing(id)[24]!=m.owner||Thing(id)[0]!=m.type||m.owner!=*(U8*)0x4b342c){m=AutocastUnit{};continue;}
  // Preserve training, manual spell orders, passenger states and other work.
  if(Unit(id)[21]>1||frame-m.lastCast<32)continue;
  for(int spell=0;spell<20;++spell){unsigned modes=m.modes[spell]&AutocastModes(spell);
   if(!modes||!AutocastKnown(id,spell)||Unit(id)[18]<*(U8*)(0x4b63ee+spell*18))continue;
   int target=0,best=0x7fffffff;
   if((modes&1)&&AutocastTarget(id,id,spell,modes))target=id;
   if(!target&&spell!=9)for(int t=1;t<2048;++t)if(AutocastTarget(id,t,spell,modes)&&(spell!=2||AutocastFearSafe(id,t))){int d=Distance(Pos(id),Pos(t));if(d<best){best=d;target=t;}}
   if(!target)continue;autocastReserved[target]=(U16)id;autocastReservedAt[target]=frame;m.lastCast=frame;AutocastIssue(id,spell,target);break;
  }
 }
}
