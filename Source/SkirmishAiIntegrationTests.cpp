#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "VehicleGather-Source.cpp"
static int checks,injections;
static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static void __cdecl Move(int){++injections;}
static LONG WINAPI Crash(EXCEPTION_POINTERS*p){printf("CRASH eip=%lx address=%lx checks=%d\n",p->ContextRecord->Eip,(unsigned long)p->ExceptionRecord->ExceptionInformation[1],checks);fflush(stdout);ExitProcess(1);return 0;}
static void Obj(int id,int owner,int type,int x,int y){U8*t=Thing(id);t[0]=type;t[1]=2;t[24]=owner;Word(t,2)=id;*(Point*)(t+4)={(short)x,(short)y};Word(Unit(id),0)=id;Word(Unit(id),16)=50;Flags(t)=0x80;}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(argc!=3){puts("Usage: ReplayLabTests.exe path-to-WW.EXE path-to-starting-save");return 2;}if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long size=ftell(f);rewind(f);U8*raw=(U8*)malloc(size);if(fread(raw,1,size,f)!=(unsigned)size)return 2;fclose(f);if(size<1024||*(U16*)raw!=0x5a4d)return 2;IMAGE_NT_HEADERS32*pe=(IMAGE_NT_HEADERS32*)(raw+*(U32*)(raw+60));if(pe->Signature!=0x4550||pe->OptionalHeader.ImageBase!=0x400000)return 2;memcpy((void*)0x400000,raw,pe->OptionalHeader.SizeOfHeaders);IMAGE_SECTION_HEADER*section=IMAGE_FIRST_SECTION(pe);for(int i=0;i<pe->FileHeader.NumberOfSections;i++)if(section[i].PointerToRawData&&section[i].SizeOfRawData&&section[i].PointerToRawData+section[i].SizeOfRawData<=(U32)size&&section[i].VirtualAddress+section[i].SizeOfRawData<=0x260000)memcpy((void*)(0x400000+section[i].VirtualAddress),raw+section[i].PointerToRawData,section[i].SizeOfRawData);free(raw);
 *(void**)0x620564=(void*)GetModuleHandleA;*(void**)0x620568=(void*)GetProcAddress;

 // Load the real saved player/thing/unit state; never edit the save file.
 FILE*sf=fopen(argv[2],"rb");Check(sf!=0,"starting save readable");fseek(sf,0,SEEK_END);int saveSize=ftell(sf);rewind(sf);U8*save=(U8*)malloc(saveSize);fread(save,1,saveSize,sf);fclose(sf);
 int offset=10;for(int block=0;block<=13;++block){U32 width=*(U32*)(save+offset),n=*(U32*)(save+offset+4),bytes=width*n;offset+=8;Check(offset+(int)bytes<=saveSize,"save block bounds");void*dest=block==4?(void*)0x5044a0:block==5?(void*)0x4ea7a0:block==13?(void*)0x5440f8:0;if(dest)memcpy(dest,save+offset,bytes);offset+=bytes;}
 strcpy((char*)0x4b49e6,argv[2]);*(U32*)0x4b66ec=0;*(U32*)0x612550=1;lastStandEnabled=false;
 GoalRestore();Check(!goalEnabled&&goalRestorePending,"early load defers objective restoration until session ready");
 *(U32*)0x4b66ec=1;*(U16*)0x4b26ca=0;*(U8*)0x650000=0;*(U8*)0x4b342c=1;
 GoalTick(8);Check(goalEnabled&&!goalRestorePending&&goalMode==0&&goalPlayers==255&&AiDiagnostics.loadStatus==4,"real s1 footer restores loaded Annihilation and participants");
 Check(*(U32*)0x4b7b28==0x10&&*(U32*)0x4b7b34==2,"original operation table maps worker recruitment to role 2 bit 0x10");
 Check(*(U32*)0x4b7bb8==0x100&&*(U32*)0x4b7bb4==7,"native 16-byte warrior operation maps to role 7 bit 0x100, not advanced scouts");
 Check(GoalAllied(1,4)&&!GoalAllied(4,5),"real saved alliances preserved");
 memset((void*)0x545610,0,8*0x1680);Check(GoalSpotted(4,17),"native visibility accepts an actually visible enemy");
 memset((void*)0x545610,255,8*0x1680);Check(!GoalSpotted(4,17),"native visibility rejects fog-covered enemy");
 // Ordinary vision clears only its own detection layer, not Seer's full reveal.
 memset((void*)0x545610,255,8*0x1680);Point normal=Pos(17);int nx=normal.x/2,ny=normal.y/2;
 U32*ordinary=(U32*)(0x545610+3*0x1680+(ny*3+nx/32)*4);*ordinary&=~(*(U32*)(0x4b3bac+(nx%32)*4));
 Check(Native(0x42aa9c,3,1,nx,ny)!=0&&Native(0x42aa9c,3,5,nx,ny)==0,"ordinary sight differs from Seer full reveal");
 Check(GoalVisibilityReason(4,17)==0,"ordinary sight accepts a visible enemy without Seer");
 U8 stealthBefore=Unit(17)[30];Unit(17)[30]=4;Check(GoalVisibilityReason(4,17)==4,"ordinary sight does not reveal stealth above its detection capability");Unit(17)[30]=stealthBefore;
 Check(*(U32*)0x4b7ad8==2&&*(U32*)0x4b7ae4==1&&*(U32*)0x4b7ae8==0x40000000u&&*(U32*)0x4b7af4==2&&*(U32*)0x4b7af8==1&&*(U32*)0x4b7b04==3,"native facility request bits map to Inn, Home and College");
 // Reveal exactly the half-tile containing enemy 17, for observer 4 only.
 memset((void*)0x545610,255,8*0x1680);Point enemy=Pos(17);int fx=enemy.x/2,fy=enemy.y/2;
 for(int layer=0;layer<5;++layer){U32*cell=(U32*)(0x545610+3*0x1680+layer*0x480+(fy*3+fx/32)*4);*cell&=~(*(U32*)(0x4b3bac+(fx%32)*4));}
 printf("visibility trace x=%d y=%d reason=%d level=%d fog=%d detection=%d flags=%x\n",enemy.x,enemy.y,GoalVisibilityReason(4,17),Native(0x423830,(int)Thing(17),0),Native(0x42aa9c,3,5,fx,fy),Native(0x42aa9c,3,Native(0x423830,(int)Thing(17),0),fx,fy),Flags(Thing(17)));
 Check(GoalVisibilityReason(4,17)==0,"native visibility accepts only revealed coordinate and observer");
 Check(GoalVisibilityReason(3,17)==3,"another clan does not inherit unrevealed enemy information");
 Thing(17)[18]|=0x20;Check(GoalVisibilityReason(4,17)==1,"inactive-hidden entity filter is separately diagnosed");Thing(17)[18]&=~0x20;
 memset((void*)0x545610,0,8*0x1680);
 memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);
 for(int p=1;p<=8;++p)*(U32*)(0x544124+(p-1)*257)=0;
 for(int p=1;p<=8;++p)Obj(200+p,p,32,14,14);Obj(1,4,38,176,148);Obj(2,4,38,177,148);Obj(3,5,23,178,148);
 U8 stub[]={0xff,0x75,0x10,0xb8,0,0,0,0,0xff,0xd0,0x83,0xc4,4,0x83,0xc4,0x68,0x5d,0x5f,0x5e,0xc2,4,0};*(U32*)(stub+4)=(U32)Move;memcpy((void*)0x48a68c,stub,sizeof(stub));
 ReplayControl.mode=2;ReplayControl.count=0;ReplayControl.localPlayer=1;*(U32*)0x542530=67;goalFrame=0;
 GoalTick(67);Check(injections==2&&AiDiagnostics.passes==1&&AiDiagnostics.orders==2,"irregular frame dispatches both roaming allied warriors through real Order wrapper");
 int internal=0;for(U32 i=0;i<ReplayControl.count;++i)if(ReplayControl.events[i].kind==2&&(ReplayControl.events[i].extra&1))++internal;
 Check(internal==2,"real recorder marks both AI helper orders for future analysis");
 *(U32*)0x542530=91;GoalTick(91);Check(AiDiagnostics.passes==1,"no duplicate helper pass before deadline");
 *(U8*)0x650000=1;GoalTick(133);Check(AiDiagnostics.passes==1&&AiDiagnostics.gate==2,"tactical pause blocks autonomous AI changes");
 *(U8*)0x650000=0;*(U32*)0x542530=133;GoalTick(133);Check(AiDiagnostics.passes==2,"resume and skipped frame interval still run helper");

 // Same native wrappers and visibility checks, now in the other objectives.
 goalMode=1;goalEnabled=true;lastStandEnabled=false;goalFrame=0;SkirmishAiReset();injections=0;
 Obj(4,5,22,188,148);Obj(5,4,32,14,14);Word(Unit(1),2)=Word(Unit(2),2)=0;Unit(1)[21]=Unit(2)[21]=0;*(U32*)0x542530=257;GoalTick(257);
 Check(AiDiagnostics.passes==1&&injections>=2,"Assassinate uses shared military engagement and diagnostics");
 for(int mode=1;mode<=2;++mode){
  lastStandEnabled=true;lastStandMode=mode;lastStandDuration=0;lastStandNext=999999;lastStandFrame=lastStandRetargetFrame=0;goalEnabled=false;goalFrame=0;SkirmishAiReset();injections=0;
  memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset(lastStandOwned,0,sizeof(lastStandOwned));memset(lastStandTarget,0,sizeof(lastStandTarget));
  for(int p=1;p<=8;++p)Obj(200+p,p,32,14,14);Obj(1,2,38,176,148);Obj(2,2,38,177,148);Obj(3,0,7,178,148);lastStandOwned[3]=1;
  *(U32*)0x542530=321;GoalTick(321);
  Check(AiDiagnostics.passes==1&&AiDiagnostics.orders==2,"wave-mode computer defenders engage owner-0 invaders via shared helper");
  Check(AiDiagnostics.mode==(mode==1?3u:2u),"diagnostics distinguish Convoy and Last Stand");
  lastStandTarget[3]=1;Word(Unit(3),2)=0;Unit(3)[21]=0;
  if(mode==1)convoyNext=999999;
  int beforeWave=injections;LastStandTick(323);Check(lastStandRetargetFrame==323&&injections==beforeWave+1,"wave retarget dispatch uses elapsed scheduling (native action body stubbed)");
  if(mode==1){
   Obj(4,4,33,90,90);convoyTracked[4]=4;Unit(4)[21]=1;convoyRetargetFrame=0;
   int beforeEscort=injections;ConvoyTick(389);Check(injections==beforeEscort+1&&Thing(4)[24]==4,"convoy workers retain route refresh on skipped frame without combat control");convoyTracked[4]=0;
  }
  U32 orders=ReplayControl.count;*(U8*)0x650000=1;LastStandTick(399);Check(lastStandRetargetFrame==323&&ReplayControl.count==orders,"tactical pause also protects wave and convoy updates");*(U8*)0x650000=0;
 }

 lastStandEnabled=false;goalEnabled=true;goalMode=0;ReplayControl.mode=0;
 memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);Obj(1,1,43,94,20);ResetWorkerRecovery();
 GatherOrder(1,1,7,0,95+20*192);Check(workerRecovery[1].kind==1&&workerRecovery[1].anchor.x==95,"real local gather command hook records worker recovery intent");
 GatherOrder(1,1,117,0,0);Check(workerRecovery[1].kind==1,"selection/portrait notifications do not cancel gathering intent");
 internalOrder=true;GatherOrder(1,1,1,0,0);internalOrder=false;Check(workerRecovery[1].kind==1,"internal traffic movement does not cancel gathering intent");
 GatherOrder(1,1,0x59,0,0);Check(workerRecovery[1].kind==0&&workerRecovery[1].cancelled,"real Stop hook clears worker recovery intent");
 GatherOrder(1,1,8,0,86+11*192);ResetGatherJobs();Check(workerRecovery[1].kind==0,"load/reset clears stale recovery intent");
 lastStandEnabled=false;goalEnabled=true;
 // Original Scenario (former FFA / Us vs. Them) uses the same offline provider
 // and objective session; it must not need a generated/community-map marker.
 for(int teams=0;teams<2;++teams){
  memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x545610,0,8*0x1680);
  for(int p=1;p<=8;++p){*(U32*)(0x544124+(p-1)*257)=0;*(U8*)(0x544198+(p-1)*257)=0;}
  if(teams){*(U8*)(0x544198+3*257)=1;*(U8*)0x544198=8;}
  *(U8*)0x612afc=1;*(U32*)0x4b66ec=1;*(U32*)0x612550=1;goalEnabled=true;goalMode=0;goalPlayers=255;goalFrame=0;SkirmishAiReset();injections=0;
  for(int p=1;p<=8;++p)Obj(200+p,p,32,14,14);Obj(1,4,38,176,148);Obj(2,4,38,177,148);Obj(3,5,23,178,148);*(U32*)0x542530=577;GoalTick(577);
  Check(AiDiagnostics.passes==1&&AiDiagnostics.orders==2,"original Scenario FFA and teams share combat improvements without community-map gating");
 }
 U32 beforeCampaign=AiDiagnostics.passes;*(U32*)0x4b66ec=0;GoalTick(250);Check(AiDiagnostics.passes==beforeCampaign&&AiDiagnostics.gate==1,"campaign is excluded");
 printf("PASS %d save/visibility/dispatch integration checks. Native action body is a fixture; not a live match.\n",checks);return 0;
}

