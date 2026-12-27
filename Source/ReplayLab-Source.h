// Opt-in experiment. Idle mode observes and changes nothing.
struct ReplayEvent { U32 kind,frame,actor,action,target,tile,context,extra; };
struct ReplayState {
 U32 magic,version;volatile U32 mode,count;U32 capacity,cursor,sampleCursor;
 U32 initialFrame,initialHash,failureFrame,expectedHash,actualHash,localPlayer,lastFrame,samples,stopFrame;
 ReplayEvent events[1048576];char checkpoint[1024];U32 loadFields[16+2047*10];
};
extern "C" {ReplayState ReplayControl={0x4c525757,10,0,0,1048576};}
static bool replayInjecting;
static U32 replayPauseState,replayWallStart,replayPausedSample;
static U32 replayStatsFrame,replayEntitiesFrame,replayFullFrame;
// Schedule from elapsed observed frames, never an exact frame-number remainder.
static bool ReplayDue(U32 frame,U32& previous,U32 interval){if(frame-previous<interval)return false;previous=frame;return true;}
static U32 ReplayWallTime(){
#ifdef REPLAY_TEST_CLOCK
 return GetTickCount();
#else
 typedef DWORD(WINAPI*ClockFn)();static ClockFn clock;if(!clock)clock=SETUP_API(ClockFn,"KERNEL32.dll","GetTickCount");return clock();
#endif
}
static U32 replayEntitySignature[2048],replayEntityGeneration[2048],replayEntityExt[2048];
static U32 replayEntityPosition[2048],replayEntityWork[2048],replayEntityTarget[2048];
static void ReplayEntity(int id,U32 frame,bool force=false);
static void ReplayEntities(U32 frame);
static void ReplayHeartbeat();
static bool ReplayOffline(){return *(U32*)0x4b66ec==1&&*(U32*)0x612550==1;}
static U32 ReplayMix(U32 h,U32 v){return (h^v)*16777619u;}
// Read-only semantic fields: no pointers, camera, selection or rendering data.
static U32 ReplayHp(int id){
 if(id<1||id>=2048)return 0;U8*t=Thing(id);int ext=Word(t,2);
 if(t[1]==2&&ext>0&&ext<255&&Word(Unit(id),0)==id)return Word(Unit(id),16);
 if(t[1]==1&&ext>0&&ext<200){U8*b=(U8*)(0x503f28+ext*7);if(Word(b,0)==id)return Word(b,2);}
 if(t[1]==3&&ext>0&&ext<100&&Word(Truck(id),0)==id)return Truck(id)[21];
 return 0;
}
static U32 ReplayIdentity(int id){if(id<1||id>=2048)return 0;U8*t=Thing(id);return t[0]|((U32)t[1]<<8)|((U32)t[24]<<16);}
static U32 ReplayPartition(int owner,int category){
 U32 h=2166136261u;for(int id=1;id<2048;++id){U8*t=Thing(id);if(t[24]!=owner||t[1]!=category)continue;
  h=ReplayMix(h,id);h=ReplayMix(h,ReplayIdentity(id));h=ReplayMix(h,*(U32*)(t+4));h=ReplayMix(h,ReplayHp(id));
  if(category==2&&Word(t,2)>0&&Word(t,2)<255&&Word(Unit(id),0)==id){h=ReplayMix(h,Word(Unit(id),2));h=ReplayMix(h,Unit(id)[21]);}
 }return h;
}
static U32 ReplayEconomyHash(int p){if(!p)return 2166136261u;int a=(p-1)*257;U32 h=ReplayMix(2166136261u,*(U32*)(0x544124+a));h=ReplayMix(h,*(U8*)(0x544122+a));h=ReplayMix(h,*(U8*)(0x544198+a));return ReplayMix(h,*(U8*)(0x544194+a));}
static U32 ReplayOtherHash(int p){U32 h=2166136261u;for(int k=4;k<=6;++k)h=ReplayMix(h,ReplayPartition(p,k));return h;}
static U32 ReplayHash(){U32 h=2166136261u;for(int p=0;p<=8;++p){h=ReplayMix(h,ReplayEconomyHash(p));for(int k=1;k<=3;++k)h=ReplayMix(h,ReplayPartition(p,k));h=ReplayMix(h,ReplayOtherHash(p));}return h;}
static void ReplaySnapshot(U32 frame,bool full,bool workDue=false);
// Capture exactly the compared components at the load boundary, before ticks.
static void ReplayLoadFields(){
 U32*d=ReplayControl.loadFields;
 for(int p=0;p<8;++p){*d++=*(U32*)(0x544124+p*257);*d++=*(U8*)(0x544122+p*257);}
 for(int id=1;id<2048;++id){U8*t=Thing(id);int k=t[1];bool active=k>=1&&k<=6;
  *d++=active?1:0;*d++=active?(t[0]|(k<<8)|(t[24]<<16)):0;*d++=active?*(U32*)(t+4):0;
  bool unit=active&&k==2&&Word(t,2)>0&&Word(t,2)<255&&Word(Unit(id),0)==id;
  *d++=unit?1:0;U8*u=unit?Unit(id):t;
  *d++=unit?Word(u,16):0;*d++=unit?Word(u,2):0;*d++=unit?u[21]:0;
  *d++=unit?*(U32*)(u+4):0;*d++=unit?*(U32*)(u+8):0;*d++=0;
 }
}
static void ReplayFail(U32 mode,U32 frame,U32 expected=0,U32 actual=0){if(mode==6&&(ReplayControl.mode==3||ReplayControl.mode==4)&&ReplayOffline())*(U8*)0x650000=1;ReplayControl.failureFrame=frame;ReplayControl.expectedHash=expected;ReplayControl.actualHash=actual;ReplayControl.mode=mode;}
static void ReplayAppend(ReplayEvent e){U32 n=ReplayControl.count;if(n>=1048576){ReplayFail(7,e.frame);return;}ReplayControl.events[n]=e;ReplayControl.count=n+1;}
static bool ReplayDiagnostic(U32 kind,int actor,int action,int target,U32 tile,U32 context,U32 extra){
 if(ReplayControl.mode!=2&&ReplayControl.mode!=9)return false;
 if(kind==32&&actor==0)return true;
 U32 frame=*(U32*)0x542530;if(actor>0&&actor<2048&&(kind==13||kind==15||kind==16||kind==32||kind==33))ReplayEntity(actor,frame);
 ReplayEvent e={kind,frame,(U32)actor,(U32)action,(U32)target,tile,context,extra};ReplayAppend(e);return true;
}
#include "ReplayTelemetry-Source.h"
static U32 replayWorkerClass[2048];
static void ReplayWorkers(U32 frame){for(int id=1;id<2048&&(ReplayControl.mode==2||ReplayControl.mode==9);++id){U32 cls=Worker(id)?ReplayWorkerClass(id):0;if(cls!=replayWorkerClass[id]&&(cls||replayWorkerClass[id]))ReplayDiagnostic(16,id,cls,cls?Word(Unit(id),2):0,*(U32*)(Thing(id)+4),Thing(id)[24],0);replayWorkerClass[id]=cls;}}
static void ReplayAlliance(int p,U32 frame){if(p<1||p>8||(ReplayControl.mode!=2&&ReplayControl.mode!=9))return;int a=(p-1)*257;ReplayEvent e={10,frame,(U32)p,*(U8*)(0x544198+a),*(U8*)(0x544194+a),*(U8*)(0x544122+a),*(U32*)(0x544124+a),0};ReplayAppend(e);}
static bool ReplayTask(int a){return a>=0&&(a<=0x55||a==0x59||a==0x6c||a==0x72||a==0xb0||a==0xb1);}
static int ReplayObserve(int context,int id,int action,int target,int tile){
 U32 mode=ReplayControl.mode;if(mode!=2&&mode!=4)return 0;
 if(id<=0||id>=2048)return 0; // Menu/load notifications also pass through this boundary.
 if(!ReplayOffline()){ReplayFail(8,*(U32*)0x542530);return 0;}
 bool local=id>0&&id<2048&&Thing(id)[24]==ReplayControl.localPlayer&&context==1&&!internalOrder&&ReplayTask(action);
 if(mode==4)return local&&!replayInjecting?1:0;
 if(!replayInjecting){ReplayHeartbeat();if(ReplayControl.mode!=2)return 0;U32 frame=*(U32*)0x542530;ReplayEntity(id,frame);if(target>0&&target<2048)ReplayEntity(target,frame);ReplayAlliance(Thing(id)[24],frame);if(target>0&&target<2048&&Thing(target)[24]!=Thing(id)[24])ReplayAlliance(Thing(target)[24],frame);if(context==1)ReplayCausalBegin(5,id,action);ReplayEvent e={local?1u:2u,*(U32*)0x542530,(U32)id,(U32)action,(U32)target,(U32)tile,(U32)context,(internalOrder?1u:0u)|(*(U8*)0x650000?2u:0u)};ReplayAppend(e);if(context==1)ReplayAiWorkOrder(id,action,tile);int owner=Thing(id)[24];if(internalOrder&&owner>=1&&owner<=8&&aiOrphan[owner].phase){ReplayEvent follow={24,frame,(U32)id,(U32)action,(U32)target,(U32)tile,(U32)owner,(U32)aiOrphan[owner].phase};ReplayAppend(follow);}}return 0;
}
static void ReplayLoaded(){
 U32 mode=ReplayControl.mode;if(mode==0)return;U32 frame=*(U32*)0x542530;
 if(mode!=1&&mode!=3){ReplayFail(10,frame);return;}
 if(!ReplayOffline()){ReplayFail(8,frame);return;}
 ReplayLoadFields();U32 hash=ReplayHash(),player=*(U8*)0x4b342c;
 if(mode==3&&(frame!=ReplayControl.initialFrame||hash!=ReplayControl.initialHash||player!=ReplayControl.localPlayer)){ReplayFail(6,frame,ReplayControl.initialHash,hash);return;}
 ReplayControl.cursor=ReplayControl.sampleCursor=ReplayControl.samples=0;ReplayControl.lastFrame=frame;ReplayControl.failureFrame=ReplayControl.expectedHash=ReplayControl.actualHash=0;
 if(mode==1){ReplayControl.count=0;ReplayControl.initialFrame=frame;ReplayControl.initialHash=hash;ReplayControl.localPlayer=player;ReplayEvent e={5,frame,hash,player,1,0,LastStandRunning()?(lastStandMode==1?3u:2u):(GoalRunning()?(U32)goalMode:4u),0};ReplayAppend(e);ReplayControl.mode=2;replayPauseState=2;replayWallStart=ReplayWallTime();replayStatsFrame=replayEntitiesFrame=replayFullFrame=frame;memset(replayEntitySignature,0,sizeof(replayEntitySignature));memset(replayEntityGeneration,0,sizeof(replayEntityGeneration));memset(replayEntityExt,0,sizeof(replayEntityExt));memset(replayEntityPosition,0,sizeof(replayEntityPosition));memset(replayEntityWork,0,sizeof(replayEntityWork));memset(replayEntityTarget,0,sizeof(replayEntityTarget));replayPausedSample=ReplayWallTime();ReplayTelemetryReset();ReplayHeartbeat();memset(replayWorkerClass,0,sizeof(replayWorkerClass));ReplaySnapshot(frame,true);}else ReplayControl.mode=4;
}
extern "C" void ActionEntry();
static void ReplayInject(const ReplayEvent&e){
 int context=e.context,id=e.actor,action=e.action,target=e.target,tile=e.tile;replayInjecting=true;
 U8 pause=*(U8*)0x650000;*(U8*)0x650000=(e.extra&2)?1:0;
 __asm{pushad
 push tile
 mov eax,context
 mov edx,id
 mov ebx,action
 mov ecx,target
 call ActionEntry
 popad}
 *(U8*)0x650000=pause;replayInjecting=false;
}
static void ReplayBeforeTick(){
 if(ReplayControl.mode==2&&!*(U8*)0x650000)++replayCallbacks;
 U32 mode=ReplayControl.mode,frame=*(U32*)0x542530;
 if(mode==9){ReplayHeartbeat();return;}
 if(mode!=4)return;
 if(!ReplayOffline()||ReplayControl.count>1048576){ReplayFail(8,frame);return;}
 while(ReplayControl.cursor<ReplayControl.count){const ReplayEvent&e=ReplayControl.events[ReplayControl.cursor];if(e.frame>=frame)break;++ReplayControl.cursor;if(e.kind!=1)continue;
  if(e.actor<1||e.actor>=2048||e.context!=1||e.target>=2048||e.tile>=36864||!ReplayTask(e.action)||Thing(e.actor)[24]!=ReplayControl.localPlayer){ReplayFail(11,frame);return;}ReplayInject(e);
 }
}
static void ReplayEntity(int id,U32 frame,bool force){
 if(id<=0||id>=2048||(ReplayControl.mode!=2&&ReplayControl.mode!=9))return;U8*t=Thing(id);int k=t[1];
 bool active=(k>=1&&k<=3)&&t[24]<=8;
 bool unit=active&&k==2&&Word(t,2)>0&&Word(t,2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;
 if(k==2&&!unit)active=false;
 U32 signature=active?(1u|((U32)t[0]<<8)|((U32)k<<16)|((U32)t[24]<<24)):0,ext=active?Word(t,2):0;
 U32 pos=active?*(U32*)(t+4):0,work=active?(ReplayHp(id)|(unit?((U32)Unit(id)[21]<<16):0)):0,target=unit?(U32)Word(Unit(id),2):0;
 bool identity=signature!=replayEntitySignature[id]||ext!=replayEntityExt[id];
 ReplayHire(id,frame,active,replayEntityGeneration[id]+(identity&&signature?1u:0u));
 if(!force&&!identity&&pos==replayEntityPosition[id]&&work==replayEntityWork[id]&&target==replayEntityTarget[id])return;
 if(identity&&signature)++replayEntityGeneration[id];
 replayEntitySignature[id]=signature;replayEntityExt[id]=ext;replayEntityPosition[id]=pos;replayEntityWork[id]=work;replayEntityTarget[id]=target;
 ReplayEvent e={7,frame,(U32)id,signature,target,pos,work,replayEntityGeneration[id]};ReplayAppend(e);
}
static void ReplayEntities(U32 frame){for(int id=1;id<2048&&(ReplayControl.mode==2||ReplayControl.mode==9);++id)ReplayEntity(id,frame);}
static void ReplaySnapshot(U32 frame,bool full,bool workDue){
 if(ReplayControl.mode!=2&&ReplayControl.mode!=9)return;
 for(int p=0;p<=8&&(ReplayControl.mode==2||ReplayControl.mode==9);++p){ReplayEvent e={9,frame,(U32)p,ReplayPartition(p,2),ReplayPartition(p,1),ReplayPartition(p,3),ReplayEconomyHash(p),ReplayOtherHash(p)};ReplayAppend(e);
  if(p){int a=(p-1)*257;ReplayEvent alliance={10,frame,(U32)p,*(U8*)(0x544198+a),*(U8*)(0x544194+a),*(U8*)(0x544122+a),*(U32*)(0x544124+a),0};ReplayAppend(alliance);}
 }
 if(full&&(ReplayControl.mode==2||ReplayControl.mode==9)){ReplayEvent start={12,frame,1,ReplayHash(),0,0,0,0};ReplayAppend(start);U32 n=0;
  for(int id=1;id<2048&&(ReplayControl.mode==2||ReplayControl.mode==9);++id){U8*t=Thing(id);if((t[1]>=1&&t[1]<=3&&t[24]<=8)||replayEntitySignature[id]){ReplayEntity(id,frame,true);++n;}}
  ReplayEvent end={12,frame,2,n,0,0,0,ReplayWallTime()-replayWallStart};ReplayAppend(end);
 }
 if(full)ReplayAiWorkSnapshot(frame,true);
 if(full||workDue){ReplayWorkers(frame);ReplayLeaderStates(frame);ReplayTimerEnds(frame);}
 int count=*(int*)0x4b3ae4;if(count<0||count>750)return;
 if(full||workDue)for(int i=1;i<=count&&(ReplayControl.mode==2||ReplayControl.mode==9);++i){U8*q=(U8*)(0x5425b8+i*9);int id=Word(q,0)&0x7ff,kind=q[7];if(id<1||id>=2048||kind<5||kind>15||!Word(q,5)||Word(q,3)>Word(q,5))continue;
  U8*t=Thing(id);if(t[1]!=2||Word(t,2)<1||Word(t,2)>=255||Word(Unit(id),0)!=id)continue;ReplayEntity(id,frame);
  ReplayEvent task={11,frame,(U32)id,Unit(id)[21],Word(Unit(id),2),*(U32*)(t+4),(U32)Word(q,3)|((U32)Word(q,5)<<16),(U32)kind};ReplayAppend(task);
 }
}
struct ReplayCombatContext{U32 actor,victim,raw,armor,before,actorIdentity,victimIdentity,tile,caller;};
static void ReplayCombatBefore(ReplayCombatContext*c,int actor,int victim,int raw,int armor,int caller=0){
 *c=ReplayCombatContext{};actor=(U16)actor;victim=(U16)victim;if(victim<1||victim>=2048)return;
 c->actor=(unsigned)actor<2048?actor:0;c->victim=victim;c->raw=raw;c->armor=armor;c->caller=caller;c->before=ReplayHp(victim);c->actorIdentity=ReplayIdentity(c->actor);c->victimIdentity=ReplayIdentity(victim);c->tile=*(U32*)(Thing(victim)+4);
 if(ReplayControl.mode!=2||!ReplayOffline())return;
 ReplayAlliance(Thing(victim)[24],*(U32*)0x542530);if(c->actor&&Thing(c->actor)[24]!=Thing(victim)[24])ReplayAlliance(Thing(c->actor)[24],*(U32*)0x542530);
 ReplayEntity(victim,*(U32*)0x542530);if(c->actor)ReplayEntity(c->actor,*(U32*)0x542530);
}
static void ReplayCombatAfter(ReplayCombatContext*c){
 if(!c->victim)return;U32 after=ReplayHp(c->victim);if(c->before&&after==0&&((c->victimIdentity>>8)&0xff)==2&&((c->victimIdentity&0xff)==25||(c->victimIdentity&0xff)==15))BikerDeathBlast(c->victim,c->tile);if(ReplayControl.mode!=2)return;bool changed=ReplayIdentity(c->victim)!=c->victimIdentity;
 ReplayEvent e={8,*(U32*)0x542530,c->actor,c->victim,c->before|(after<<16),c->tile,c->actorIdentity,c->victimIdentity|(changed?0x80000000u:0u)};ReplayAppend(e);ReplayEvent detail={19,e.frame,c->actor,c->victim,c->caller,c->raw,c->armor,c->actor&&Thing(c->actor)[1]==2&&Word(Thing(c->actor),2)>0&&Word(Thing(c->actor),2)<255&&Word(Unit(c->actor),0)==c->actor?Unit(c->actor)[21]:0};ReplayAppend(detail);ReplayEntity(c->victim,e.frame);
}
// Original prologue; the native function retains its return value and register effects.
extern "C" __declspec(naked) void ReplayDamageNative(){__asm{push esi
 push edi
 push ebp
 sub esp,0x1c
 push 0x45aa52
 ret
}}
extern "C" __declspec(naked) void ReplayDamageEntry(){__asm{
 push ebp
 mov ebp,esp
 sub esp,36
 pushfd
 pushad
 push dword ptr [ebp+4]
 push ecx
 push ebx
 push edx
 push eax
 lea eax,[ebp-36]
 push eax
 call ReplayCombatBefore
 add esp,24
 popad
 popfd
 call ReplayDamageNative
 pushfd
 pushad
 lea eax,[ebp-36]
 push eax
 call ReplayCombatAfter
 add esp,4
 popad
 popfd
 mov esp,ebp
 pop ebp
 ret
}}
static void ReplayAfterTick(){
 U32 mode=ReplayControl.mode;if(mode!=2&&mode!=4)return;U32 frame=*(U32*)0x542530;
 if(!ReplayOffline()||frame<ReplayControl.lastFrame){ReplayFail(8,frame);return;}if(mode==2)ReplayAiWorkSnapshot(frame,false);if(frame==ReplayControl.lastFrame)return;ReplayControl.lastFrame=frame;
 if(mode==2){bool statsDue=ReplayDue(frame,replayStatsFrame,16),entitiesDue=ReplayDue(frame,replayEntitiesFrame,64),fullDue=ReplayDue(frame,replayFullFrame,480);if(statsDue){ReplayEvent e={3,frame,ReplayHash(),0,0,0,0,0};ReplayAppend(e);++ReplayControl.samples;
  for(int p=1;p<=8&&ReplayControl.mode==2;++p){U32 workers=0,others=0,buildings=0,idle=0;
   for(int id=1;id<2048;++id){U8*t=Thing(id);if(t[24]!=p)continue;if(t[1]==1)++buildings;
    if(t[1]==2&&Word(t,2)>0&&Word(t,2)<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0){if(Worker(id)){++workers;if(!Unit(id)[21])++idle;}else ++others;}}
   ReplayEvent stats={4,frame,(U32)p,*(U32*)(0x544124+(p-1)*257),workers,others,buildings,idle};ReplayAppend(stats);
  } }if(statsDue||entitiesDue||fullDue)ReplaySnapshot(frame,fullDue,entitiesDue);if(entitiesDue&&!fullDue)ReplayEntities(frame);return;
 }
 while(ReplayControl.sampleCursor<ReplayControl.count){const ReplayEvent&e=ReplayControl.events[ReplayControl.sampleCursor];if(e.frame>frame)break;++ReplayControl.sampleCursor;if(e.kind!=3)continue;U32 actual=ReplayHash();
  if(e.frame!=frame||actual!=e.actor){ReplayFail(6,frame,e.actor,actual);return;}++ReplayControl.samples;
 }if(frame>=ReplayControl.stopFrame){if(!ReplayControl.samples){ReplayFail(11,frame);return;}ReplayControl.mode=5;}
}

static void ReplayHeartbeat(){
 U32 mode=ReplayControl.mode;if(mode!=2&&mode!=9)return;
 U32 frame=*(U32*)0x542530;if(!ReplayOffline()||frame<ReplayControl.lastFrame){ReplayFail(8,frame);return;}
 U32 pause=*(U8*)0x650000?1:0;
 ReplayClockProbe();
 if(pause!=replayPauseState){U32 wasPaused=replayPauseState;ReplayEvent e={6,frame,pause,ReplayWallTime()-replayWallStart,0,0,0,0};ReplayAppend(e);replayPauseState=pause;ReplayClockProbe(true);if(wasPaused==1&&!pause)ReplaySnapshot(frame,true);}
 if((pause&&ReplayWallTime()-replayPausedSample>=1000)||mode==9){ReplayEntities(frame);replayPausedSample=ReplayWallTime();}
 if(mode==9&&ReplayControl.mode==9)ReplaySnapshot(frame,true);
 if(mode==9&&ReplayControl.mode==9){ReplayControl.stopFrame=frame;ReplayControl.lastFrame=frame;ReplayControl.mode=5;}
}
extern "C" __declspec(naked) void ReplayFrameEntry(){__asm{
 pushfd
 pushad
 call ReplayHeartbeat
 popad
 popfd
 cmp byte ptr [0x650000],0
 je replay_frame_run
 // Match the original offline/campaign pause eligibility guard.
 push eax
 mov eax,dword ptr [0x4b66ec]
 test eax,eax
 je replay_frame_paused
 cmp eax,1
 jne replay_frame_ineligible
 cmp dword ptr [0x612550],1
 jne replay_frame_ineligible
 replay_frame_paused:
 pop eax
 push 0x41a8a8
 ret
 replay_frame_ineligible:
 pop eax
 replay_frame_run:
 push 0x650075
 ret
}}

extern "C" __declspec(naked) void ReplayPauseToggleEntry(){__asm{
 xor byte ptr [0x650000],1
 pushfd
 pushad
 call ReplayHeartbeat
 popad
 popfd
 mov eax,1
 ret
}}

#include "ChatHistory-Source.h"

// Windows continues dispatching messages when the simulation is paused or unfocused.
// Finalize only on that game thread; never create a remote simulation thread.
extern "C" LRESULT WINAPI ReplayWindowEntry(HWND window,UINT message,WPARAM w,LPARAM l){
 if(message==0x8358&&w==0x4c525757u){ReplayHeartbeat();return 0;}
 if(ChatHistoryInput(message,(unsigned)w,(unsigned)l))return 0;
 if(message==0x8357&&w==0x4c525757u){if(ReplayControl.mode==9)ReplayHeartbeat();return ReplayControl.mode==5?0x4c525757:0;}
 return ((WNDPROC)0x656000)(window,message,w,l);
}
