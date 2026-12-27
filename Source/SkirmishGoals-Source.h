#include "SkirmishAi-Diagnostics.h"
// Shared offline community and original Scenario objectives (FFA or teams). Authored map data is never rewritten.
static void SkirmishAiReset();
static bool goalEnabled,goalDefeatSent,goalRestorePending;static int goalMode;static U32 goalPlayers,goalFrame;
// Deliberately does not require a generated/community map: original Scenario uses this path too.
static bool GoalAllowed(int window){return TeamsAvailable(window)&&!LastStandSelected(window);}
static bool GoalRunning(){return goalEnabled&&*(U32*)0x4b66ec==1&&*(U32*)0x612550==1;}
static bool GoalParticipant(int player){return player>=1&&player<=8&&(LastStandRunning()?player<=3:(goalPlayers&(1u<<(player-1)))!=0);}
static bool GoalAllied(int a,int b){if(a==b)return true;return a>=1&&a<=8&&b>=1&&b<=8&&(*(U8*)(0x544198+(a-1)*257)&(1u<<(b-1)))&&(*(U8*)(0x544198+(b-1)*257)&(1u<<(a-1)));}
static bool GoalUnit(int id){if(id<=0||id>=2048)return false;U8*t=Thing(id);if(!GoalParticipant(t[24]))return false;if(t[1]==2)return Word(t,2)>0&&Word(t,2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;if(t[1]==3)return Word(t,2)>0&&Word(t,2)<100&&Word(Truck(id),0)==id;return false;}
static bool GoalLeader(int id){return GoalUnit(id)&&Thing(id)[1]==2&&(Thing(id)[0]==12||Thing(id)[0]==22||Thing(id)[0]==32||Thing(id)[0]==42);}
static U32 GoalLivingMask(){U32 mask=0;for(int id=1;id<2048;++id)if((GoalRunning()&&goalMode)?GoalLeader(id):GoalUnit(id))mask|=1u<<(Thing(id)[24]-1);return mask;}
static void GoalConfigure(int window){goalRestorePending=false;SkirmishAiReset();AllyRequestsReset();goalEnabled=GoalAllowed(window);goalMode=goalChoice==1?1:0;goalPlayers=goalFrame=0;goalDefeatSent=false;if(goalEnabled)for(int i=0;i<8;++i)if(TeamSlotActive(i))goalPlayers|=1u<<i;}
static void GoalLocalDefeat(int player){if(goalDefeatSent||player!=*(U8*)0x4b342c)return;goalDefeatSent=true;__asm{pushad
 push 0
 mov ebx,0x7f
 mov eax,dword ptr [0x4ba4b4]
 mov edx,player
 xor ecx,ecx
 mov esi,0x48a684
 call esi
 popad
 }}
extern "C" int __cdecl GoalVictory(int player){
 if(!GoalRunning()||!GoalParticipant(player))return -1;U32 living=GoalLivingMask();bool friendly=false;for(int other=1;other<=8;++other)if(GoalParticipant(other)&&GoalAllied(player,other)&&(living&(1u<<(other-1))))friendly=true;if(!friendly){GoalLocalDefeat(player);return 0;}
 for(int other=1;other<=8;++other)if(GoalParticipant(other)&&!GoalAllied(player,other)&&(living&(1u<<(other-1))))return 0;return 1;
}
extern "C" __declspec(naked) void GoalVictoryEntry(){__asm{pushad
 push eax
 call GoalVictory
 add esp,4
 cmp eax,-1
 je native_goal
 mov [esp+28],eax
 popad
 ret
 native_goal:
 popad
 push ebx
 push ecx
 push edx
 push esi
 mov edx,eax
 push 0x459d4e
 ret
}}
// 0 accepts; 1 invalid/hidden identity; 2 unknown stealth level; 3 fog; 4 detection.
// Native ABI: EAX observer, EDX level, EBX half-tile x, ECX half-tile y.
static int GoalVisibilityReason(int player,int id){if(player<1||player>8||id<1||id>=2048)return 1;Point p=Pos(id);if(!Inside(p)||Flags(Thing(id))&0x200020)return 1;int level=Native(0x423830,(int)Thing(id),0);if(level<0||level>4)return 2;if(!Native(0x42aa9c,player-1,1,p.x/2,p.y/2))return 3;if(!Native(0x42aa9c,player-1,level,p.x/2,p.y/2))return 4;return 0;}
static bool GoalSpotted(int player,int id){return GoalVisibilityReason(player,id)==0;}
static bool GoalFighter(int id){if(!GoalUnit(id)||Thing(id)[1]!=2||Thing(id)[0]>70||!(Flags(Thing(id))&0x80)||Flags(Thing(id))&0x200024)return false;int role=*(U8*)(0x4b3c38+Thing(id)[0]*32);return role>=5&&role<=13;}
#include "SkirmishAi-Source.h"
static void GoalTick(U32 frame){
 if(goalRestorePending&&*(U32*)0x4b66ec==1&&*(U32*)0x612550==1){LastStandRestore();GoalRestore();}
 AiDiagnostics.frame=frame;AiDiagnostics.enabled=GoalRunning()||LastStandRunning();AiDiagnostics.mode=LastStandRunning()?(lastStandMode==1?3:2):goalMode;AiDiagnostics.participants=LastStandRunning()?GoalLivingMask():goalPlayers;
 if(!GoalRunning()&&!LastStandRunning()){AiDiagnostics.gate=1;return;}
 if(*(U16*)0x4b26ca||*(U8*)0x650000){AiDiagnostics.gate=2;return;}
 if(!AiIntervalDue(frame,goalFrame,64)){AiDiagnostics.gate=3;return;}
 AiDiagnostics.gate=0;goalFrame=frame;U32 living=GoalLivingMask();
 SkirmishAiTick(frame,living);
}

struct GoalSaveRecord{U32 magic,version,mode,players,check;};
static U32 GoalCheck(const GoalSaveRecord&r){return ((((2166136261u^r.magic)*16777619u^r.version)*16777619u^r.mode)*16777619u^r.players)*16777619u;}
static void GoalSave(){if(!GoalRunning())return;GoalSaveRecord r={0x474f5743,1,(U32)goalMode,goalPlayers,0};r.check=GoalCheck(r);typedef HANDLE(WINAPI*OpenFn)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);typedef BOOL(WINAPI*WriteFn)(HANDLE,LPCVOID,DWORD,LPDWORD,LPOVERLAPPED);typedef BOOL(WINAPI*CloseFn)(HANDLE);HANDLE h=SETUP_API(OpenFn,"KERNEL32.dll","CreateFileA")((char*)0x4b48e2,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;DWORD done=0;SETUP_API(WriteFn,"KERNEL32.dll","WriteFile")(h,&r,sizeof(r),&done,0);SETUP_API(CloseFn,"KERNEL32.dll","CloseHandle")(h);}
static void GoalRestore(){SkirmishAiReset();goalEnabled=false;goalPlayers=goalFrame=0;goalDefeatSent=false;goalRestorePending=false;AiDiagnostics.loadStatus=1;if(lastStandEnabled){AiDiagnostics.loadStatus=5;return;}if(*(U32*)0x4b66ec!=1||*(U32*)0x612550!=1){goalRestorePending=true;return;}typedef HANDLE(WINAPI*OpenFn)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE);typedef BOOL(WINAPI*ReadFn)(HANDLE,LPVOID,DWORD,LPDWORD,LPOVERLAPPED);typedef DWORD(WINAPI*SeekFn)(HANDLE,LONG,PLONG,DWORD);typedef BOOL(WINAPI*CloseFn)(HANDLE);HANDLE h=SETUP_API(OpenFn,"KERNEL32.dll","CreateFileA")((char*)0x4b49e6,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE){AiDiagnostics.loadStatus=2;return;}GoalSaveRecord r={};DWORD done=0;if(SETUP_API(SeekFn,"KERNEL32.dll","SetFilePointer")(h,-(LONG)sizeof(r),0,FILE_END)!=INVALID_SET_FILE_POINTER)SETUP_API(ReadFn,"KERNEL32.dll","ReadFile")(h,&r,sizeof(r),&done,0);SETUP_API(CloseFn,"KERNEL32.dll","CloseHandle")(h);if(done!=sizeof(r)||r.magic!=0x474f5743||r.version!=1||r.mode>1||!r.players||r.players>255||r.check!=GoalCheck(r)){AiDiagnostics.loadStatus=3;return;}AiDiagnostics.loadStatus=4;goalMode=r.mode;goalPlayers=r.players;goalEnabled=true;}

#include "SkirmishLeaderLoss-Source.h"
