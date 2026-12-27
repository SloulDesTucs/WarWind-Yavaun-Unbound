#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "VehicleGather-Source.cpp"
static int checks,injections,lastInjectedPause;static void Check(bool ok,const char*n){++checks;if(!ok){printf("FAIL %s\n",n);ExitProcess(1);}}
static void __cdecl Move(int tile){++injections;lastInjectedPause=*(U8*)0x650000;*(Point*)(Thing(1)+4)={(short)(tile%192),(short)(tile/192)};}
static void World(){memset((void*)0x5044a0,0,2048*124);memset((void*)0x4ea7a0,0,255*120);memset((void*)0x544100,0,8*257);*(U32*)0x4b66ec=1;*(U32*)0x612550=1;*(U8*)0x4b342c=1;*(U32*)0x542530=0;*(U8*)0x650000=0;*(U32*)0x544124=5000;*(U32*)(0x544124+257)=5000;
 for(int id=1;id<=2;id++){U8*t=Thing(id);t[0]=id==1?13:23;t[1]=2;t[24]=id;Flags(t)=0x80;Word(t,2)=id;*(Point*)(t+4)={(short)(id*20),20};Word(Unit(id),0)=id;Word(Unit(id),16)=100;}injections=0;internalOrder=false;*(int*)0x4b3ae4=0;ResetGatherJobs();}
static void Sim(int frame){*(U32*)0x542530=frame;if(frame%4==0)++((Point*)(Thing(2)+4))->x;}
static LONG WINAPI Crash(EXCEPTION_POINTERS*p){printf("CRASH eip=%lx address=%lx checks=%d\n",p->ContextRecord->Eip,(unsigned long)p->ExceptionRecord->ExceptionInformation[1],checks);fflush(stdout);ExitProcess(1);return 0;}
static U32 NativeWorldHash(){U32 h=2166136261u;for(U32 n=0;n<0x260000;++n)h=ReplayMix(h,*((U8*)0x400000+n));return h;}
__declspec(naked) static void QueueTailFixture(){__asm{pop ebp
 pop edi
 pop esi
 pop ecx
 pop ebx
 mov eax,0x2468
 ret}}
int main(int argc,char**argv){AddVectoredExceptionHandler(1,Crash);if(argc<2||argc>3){puts("Usage: ReplayLabTests.exe path-to-WW.EXE [raw-events-output]");return 2;}if(VirtualAlloc((void*)0x400000,0x260000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long size=ftell(f);rewind(f);U8*raw=(U8*)malloc(size);if(fread(raw,1,size,f)!=(unsigned)size)return 2;fclose(f);if(size<1024||*(U16*)raw!=0x5a4d)return 2;IMAGE_NT_HEADERS32*pe=(IMAGE_NT_HEADERS32*)(raw+*(U32*)(raw+60));if(pe->Signature!=0x4550||pe->OptionalHeader.ImageBase!=0x400000)return 2;memcpy((void*)0x400000,raw,pe->OptionalHeader.SizeOfHeaders);IMAGE_SECTION_HEADER*section=IMAGE_FIRST_SECTION(pe);for(int i=0;i<pe->FileHeader.NumberOfSections;i++)if(section[i].PointerToRawData&&section[i].SizeOfRawData&&section[i].PointerToRawData+section[i].SizeOfRawData<=(U32)size&&section[i].VirtualAddress+section[i].SizeOfRawData<=0x260000)memcpy((void*)(0x400000+section[i].VirtualAddress),raw+section[i].PointerToRawData,section[i].SizeOfRawData);free(raw);
 *(void**)0x620564=(void*)GetModuleHandleA;*(void**)0x620568=(void*)GetProcAddress;
 // A deterministic fixture replaces the native movement body, but uses the real
 // recorder, injection assembly, GatherOrder hook and observer implementation.
 U8 stub[]={0xff,0x75,0x10,0xb8,0,0,0,0,0xff,0xd0,0x83,0xc4,4,0x83,0xc4,0x68,0x5d,0x5f,0x5e,0xc2,4,0};*(U32*)(stub+4)=(U32)Move;memcpy((void*)0x48a68c,stub,sizeof(stub));
 World();ReplayControl.mode=0;U32 before=ReplayHash();ReplayObserve(1,1,1,0,21+20*192);Check(ReplayControl.count==0&&before==ReplayHash(),"idle recorder has no side effects");
 U32 semanticHash=ReplayHash();*(U32*)(Unit(1)+4)=0x12340000;*(U32*)(Unit(1)+8)=0x56780000;Check(ReplayHash()==semanticHash,"relocated unit list addresses do not change semantic hash");ReplayControl.mode=1;ReplayLoaded();Check(ReplayControl.mode==2&&ReplayControl.count>2,"record starts only on loaded offline checkpoint");ReplayObserve(1,1,1,0,21+20*192);ReplayEvent command=ReplayControl.events[ReplayControl.count-1];U32 notificationCount=ReplayControl.count;*(U32*)0x542530=0;ReplayObserve(0,0,157,2,0);Check(ReplayControl.count==notificationCount,"menu/load notifications are not unit events");ReplayInject(command);Check(injections==1&&Pos(1).x==21,"real injection hook dispatches fixture command");
 ReplayObserve(0,2,1,1,20+20*192);Check(ReplayControl.events[ReplayControl.count-1].kind==2,"AI/nonlocal observations are not playback inputs");
 for(int frame=1;frame<=32;frame++){Sim(frame);ReplayBeforeTick();ReplayAfterTick();if(frame==17){ReplayObserve(1,1,1,0,22+20*192);ReplayInject(ReplayControl.events[ReplayControl.count-1]);}}
 Check(ReplayControl.samples==2,"one observation per simulated second");U32 count=ReplayControl.count;ReplayAfterTick();Check(ReplayControl.count==count,"paused/repeated ticks do not duplicate observations");ReplayControl.mode=9;ReplayBeforeTick();Check(ReplayControl.mode==5&&ReplayControl.stopFrame==32,"stop acknowledged at tick boundary");
 ReplayEvent*events=(ReplayEvent*)malloc(count*sizeof(ReplayEvent));memcpy(events,ReplayControl.events,count*sizeof(ReplayEvent));U32 initial=ReplayControl.initialHash,finish=ReplayHash();
 World();memcpy(ReplayControl.events,events,count*sizeof(ReplayEvent));ReplayControl.count=count;ReplayControl.initialHash=initial;ReplayControl.initialFrame=0;ReplayControl.localPlayer=1;ReplayControl.stopFrame=32;ReplayControl.mode=3;ReplayLoaded();Check(ReplayControl.mode==4,"matching checkpoint starts playback");Check(ReplayObserve(1,1,1,0,300)==1,"live unit orders suppressed during playback");Check(ReplayObserve(0,2,1,0,300)==0,"AI remains free to rerun");
 for(int frame=1;frame<=32;frame++){*(U32*)0x542530=frame;ReplayBeforeTick();Sim(frame);ReplayAfterTick();}Check(ReplayControl.mode==5&&ReplayControl.samples==2&&ReplayHash()==finish&&injections==2,"recorded unit commands reproduce matching observed states");
 World();ReplayControl.mode=3;ReplayLoaded();for(int frame=1;frame<=16;frame++){*(U32*)0x542530=frame;ReplayBeforeTick();Sim(frame);if(frame==16)++*(U32*)0x544124;ReplayAfterTick();}Check(ReplayControl.mode==6&&ReplayControl.failureFrame==16&&ReplayControl.expectedHash!=ReplayControl.actualHash,"first credit mismatch is reported, not silently accepted");
 World();++*(U32*)0x544124;ReplayControl.mode=3;ReplayLoaded();Check(ReplayControl.mode==6,"wrong starting world rejected");World();*(U32*)0x612550=2;ReplayControl.mode=1;ReplayLoaded();Check(ReplayControl.mode==8,"network session rejected");World();ReplayControl.count=1048576;ReplayControl.mode=2;ReplayEvent e={1};ReplayAppend(e);Check(ReplayControl.mode==7&&ReplayControl.count==1048576,"buffer limit fails without overwriting");World();ReplayControl.mode=1;ReplayLoaded();U32 startCount=ReplayControl.count;ReplayPauseToggleEntry();U32 pausedCount=ReplayControl.count;ReplayHeartbeat();Check(ReplayControl.count==pausedCount&&pausedCount>=startCount+2,"pause transition logged once without simulation advance");
 ReplayObserve(1,1,1,0,25+20*192);ReplayEvent pausedOrder=ReplayControl.events[ReplayControl.count-1];Check(pausedOrder.kind==1&&(pausedOrder.extra&2)&&pausedOrder.frame==0,"orders issued during tactical pause are recorded at the frozen frame");
 Order(2,1,Point{30,20});ReplayEvent automated=ReplayControl.events[ReplayControl.count-1];Check(automated.kind==2&&(automated.extra&3)==3,"Yavaun Unbound automation is recorded with source and paused state");
 U32 frozen=ReplayHash();ReplayControl.mode=9;ReplayHeartbeat();Check(ReplayControl.mode==5&&ReplayControl.stopFrame==0&&*(U8*)0x650000==1&&ReplayHash()==frozen,"Stop completes while paused without resuming or changing world state");
 ReplayControl.mode=4;*(U8*)0x650000=0;ReplayInject(pausedOrder);Check(*(U8*)0x650000==0&&lastInjectedPause==1,"injected paused order uses recorded pause semantics and restores playback state");
 ReplayControl.mode=2;ReplayEntities(0);Check(ReplayControl.events[ReplayControl.count-1].kind==7,"entity ownership positions and targets captured");ReplayControl.mode=0;
 U8 runStub[]={0xc7,5,0,0xff,0x65,0,1,0,0,0,0xc3};U8 pauseStub[]={0xc7,5,0,0xff,0x65,0,2,0,0,0,0xc3};memcpy((void*)0x650075,runStub,sizeof(runStub));memcpy((void*)0x41a8a8,pauseStub,sizeof(pauseStub));
 *(U8*)0x650000=1;ReplayFrameEntry();Check(*(U32*)0x65ff00==2,"frame hook preserves paused offline branch");*(U8*)0x650000=0;ReplayFrameEntry();Check(*(U32*)0x65ff00==1,"frame hook preserves unpaused branch");*(U8*)0x650000=1;*(U32*)0x612550=2;ReplayFrameEntry();Check(*(U32*)0x65ff00==1,"frame hook never pauses network game");World();ReplayControl.mode=1;ReplayLoaded();*(U8*)0x650000=1;ReplayControl.mode=9;ReplayFrameEntry();Check(ReplayControl.mode==5&&*(U32*)0x65ff00==2,"real frame entry acknowledges Stop while preserving tactical pause");
 World();ReplayControl.mode=1;ReplayLoaded();Check(ReplayControl.version==9&&ReplayControl.capacity==1048576,"ABI 9 advertises causal diagnostics and background-stop support");
 bool full=false,diplomacy=false,components=false;for(U32 n=0;n<ReplayControl.count;n++){full|=ReplayControl.events[n].kind==12;diplomacy|=ReplayControl.events[n].kind==10;components|=ReplayControl.events[n].kind==9;}Check(full&&diplomacy&&components,"starting full snapshot includes diplomacy and semantic components");
 U32 originalHash=ReplayHash();*(U8*)0x544198=2;Check(ReplayHash()!=originalHash,"diplomacy is part of replay validation");*(U8*)0x544198=0;
 U8*building=Thing(20);building[0]=0;building[1]=1;building[24]=2;Word(building,2)=1;Word((U8*)0x503f2f,0)=20;Word((U8*)0x503f2f,2)=400;
 U32 buildingHash=ReplayHash();Word((U8*)0x503f2f,2)=399;Check(ReplayHash()!=buildingHash&&ReplayHp(20)==399,"building HP is validated");
 U8*vehicle=Thing(21);vehicle[0]=0;vehicle[1]=3;vehicle[24]=2;Word(vehicle,2)=1;Word(Truck(21),0)=21;Truck(21)[21]=150;Check(ReplayHp(21)==150,"vehicle HP uses verified byte 21, not a list pointer");
 U8*neutral=Thing(22);neutral[0]=7;neutral[1]=2;neutral[24]=0;Word(neutral,2)=3;Word(Unit(22),0)=22;Word(Unit(22),16)=100;ReplayEntity(22,0);Check(ReplayControl.events[ReplayControl.count-1].kind==7&&ReplayControl.events[ReplayControl.count-1].actor==22,"owner-zero wave creatures are observed");
 *(int*)0x4b3ae4=1;U8*q=(U8*)(0x5425b8+9);Word(q,0)=1;Word(q,3)=8;Word(q,5)=16;q[7]=12;Unit(1)[21]=0x19;ReplaySnapshot(0,true);bool work=false;for(U32 n=0;n<ReplayControl.count;n++)if(ReplayControl.events[n].kind==11&&ReplayControl.events[n].actor==1)work=true;Check(work,"native training timers are logged without advancing them");
 ReplayCombatContext context;ReplayCombatBefore(&context,1,2,-10,1);Word(Unit(2),16)=90;U32 combatAt=ReplayControl.count;ReplayCombatAfter(&context);ReplayEvent hit=ReplayControl.events[combatAt];Check(hit.kind==8&&hit.actor==1&&hit.action==2&&(hit.target&65535)==100&&(hit.target>>16)==90,"combat logs exact before/after HP and actor/victim");
 ReplayCombatBefore(&context,1,2,-100,1);Word(Unit(2),16)=0;combatAt=ReplayControl.count;ReplayCombatAfter(&context);Check(ReplayControl.events[combatAt].target==90,"lethal HP result captured before disappeared observations");
 Word(Unit(2),16)=100;ReplayCombatBefore(&context,1,2,-10,1);Thing(2)[0]++;combatAt=ReplayControl.count;ReplayCombatAfter(&context);Check((ReplayControl.events[combatAt].extra&0x80000000u)!=0,"transformation/slot identity change is flagged, not silently attributed as a kill");
 ReplayControl.mode=0;ReplayCombatBefore(&context,1,2,-10,1);combatAt=ReplayControl.count;ReplayCombatAfter(&context);Check(ReplayControl.count==combatAt,"idle diagnostics do not append combat events");
 // Exercise the actual naked wrapper against a native-ABI fixture body.
 U8 damageStub[]={0x66,0x01,0x1d,0xa0,0xa8,0x4e,0x00,0xb8,7,0,0,0,0xba,0x42,0x42,0,0,0xb9,0x43,0x43,0,0,0xbb,0x44,0x44,0,0,0x83,0xc4,0x1c,0x5d,0x5f,0x5e,0x83,0xf8,7,0xc3};memcpy((void*)0x45aa52,damageStub,sizeof(damageStub));
 World();ReplayControl.mode=1;ReplayLoaded();combatAt=ReplayControl.count;int answer=Native((U32)ReplayDamageEntry,1,2,-10,1);Check(answer==7&&Word(Unit(2),16)==90,"combat wrapper calls original ABI and preserves return result");while(combatAt<ReplayControl.count&&ReplayControl.events[combatAt].kind!=8)++combatAt;Check(combatAt<ReplayControl.count&&ReplayControl.events[combatAt].target==(100u|(90u<<16)),"naked damage wrapper logs resolved result");
 ReplayControl.mode=0;combatAt=ReplayControl.count;answer=Native((U32)ReplayDamageEntry,1,2,-10,1);Check(answer==7&&Word(Unit(2),16)==80&&ReplayControl.count==combatAt,"idle combat wrapper retains native operation without events");
 int outputB,outputC,outputD;ReplayControl.mode=0;
 __asm{pushad
 mov eax,1
 mov edx,2
 mov ebx,-10
 mov ecx,1
 call ReplayDamageEntry
 mov outputB,ebx
 mov outputC,ecx
 mov outputD,edx
 popad
 }
 Check(outputB==0x4444&&outputC==0x4343&&outputD==0x4242,"combat wrapper retains original native caller-clobbered register outputs");
 ReplayControl.mode=4;ReplayFail(6,16,1,2);Check(*(U8*)0x650000==1,"mismatched playback pauses for stable diagnostics");

 // Callback frames may skip every exact modulo boundary at different game speeds.
 World();*(U32*)0x542530=8;ReplayControl.mode=1;ReplayLoaded();
 U32 initialEvents=ReplayControl.count;
 for(U32 f=15;f<=1100;f+=7){*(U32*)0x542530=f;ReplayAfterTick();}
 U32 hashCount=0,fullCount=0,lastHash=8,lastFull=8;bool timelyHashes=true,timelyFull=true;
 for(U32 n=initialEvents;n<ReplayControl.count;++n){const ReplayEvent&e=ReplayControl.events[n];if(e.kind==3){++hashCount;if(e.frame-lastHash>22)timelyHashes=false;lastHash=e.frame;}if(e.kind==12&&e.actor==1){++fullCount;if(e.frame-lastFull>486)timelyFull=false;lastFull=e.frame;}}
 Check(hashCount>=50&&timelyHashes,"skipped frame boundaries still sample hashes within one callback of deadline");
 Check(fullCount==2&&timelyFull,"full snapshots recur after 480 elapsed frames with nonzero start");
 bool sampledWork=false;*(int*)0x4b3ae4=1;q=(U8*)(0x5425b8+9);Word(q,0)=1;Word(q,3)=8;Word(q,5)=16;q[7]=12;
 for(U32 f=1107;f<=1200;f+=7){*(U32*)0x542530=f;ReplayAfterTick();}
 for(U32 n=initialEvents;n<ReplayControl.count;++n)if(ReplayControl.events[n].kind==11)sampledWork=true;
 Check(sampledWork,"work timers sample when callback misses exact 64-frame boundaries");
 U32 frozenCount=ReplayControl.count;ReplayAfterTick();Check(ReplayControl.count==frozenCount,"same frozen frame does not repeat periodic samples");
 *(U32*)0x542530=9000;U32 jumpStart=ReplayControl.count;ReplayAfterTick();U32 jumpFull=0;
 for(U32 n=jumpStart;n<ReplayControl.count;++n)if(ReplayControl.events[n].kind==12&&ReplayControl.events[n].actor==1)++jumpFull;
 Check(jumpFull==1&&replayFullFrame==9000,"large callback gap captures current snapshot once without fabricated history");
 World();*(U32*)0x542530=400;ReplayControl.mode=1;ReplayLoaded();Check(replayStatsFrame==400&&replayEntitiesFrame==400&&replayFullFrame==400,"new recording resets every sampling clock");
 World();ReplayControl.mode=1;ReplayLoaded();WallOrder(1,0x4b,Point{21,20});ReplayEvent wallEvent=ReplayControl.events[ReplayControl.count-1];Check(wallEvent.kind==1&&wallEvent.action==0x4b&&wallEvent.context==1,"deferred wall segment records as replayable local input");Check(!internalOrder,"wall dispatch restores caller input context");
 ReplayControl.mode=0;World();AutocastReset();AutocastControl.units[1].actor=1;AutocastControl.units[1].owner=1;AutocastControl.units[1].type=13;AutocastControl.units[1].modes[3]=5;
 FILE*ac=fopen("work/autocast/save-fixture.NSV","wb");Check(ac!=0,"create isolated autocast save fixture");char sig[10]={};fwrite(sig,1,10,ac);for(int i=0;i<25;++i){U32 h[2]={1,1};fwrite(h,1,8,ac);fputc(0,ac);}fclose(ac);GetFullPathNameA("work/autocast/save-fixture.NSV",260,(char*)0x4b48e2,0);strcpy((char*)0x4b49e6,(char*)0x4b48e2);AutocastSave();AutocastReset();AutocastRestore();Check(AutocastControl.units[1].modes[3]==5,"actual save append and scan restores combined autocast modes");
 insightResearch=2;InsightSave();InsightReset();InsightRestore();Check(insightResearch==2,"actual save append/restore preserves paid Insight clan research");
 InsightResearchRecord ir={1,16,0x49525757,1,4,0};ir.check=ir.magic^ir.version^ir.mask^0x6ab7e431u;Check(InsightRestoreRecord(ir)&&insightResearch==4,"research record restores distinct clan");ir.check^=1;Check(!InsightRestoreRecord(ir)&&insightResearch==4,"corrupt research footer cannot unlock a clan");InsightReset();
 AutocastReset();autocastSave.check^=1;Check(!AutocastRestoreRecord(autocastSave)&&!AutocastControl.units[1].actor,"corrupt autocast record rejected");autocastSave.check^=1;autocastSave.units[1].modes[1]=1;autocastSave.check=AutocastCheck(autocastSave);Check(!AutocastRestoreRecord(autocastSave),"unsupported spell modes rejected on restore");
 World();TacticsAssign(1,2,0,Point{40,20});FILE*tp=fopen("work/guard-patrol/save-fixture.NSV","wb");Check(tp!=0,"create isolated tactics save");char tsig[10]={};fwrite(tsig,1,10,tp);for(int i=0;i<25;++i){U32 h[2]={1,1};fwrite(h,1,8,tp);fputc(0,tp);}fclose(tp);GetFullPathNameA("work/guard-patrol/save-fixture.NSV",260,(char*)0x4b48e2,0);strcpy((char*)0x4b49e6,(char*)0x4b48e2);TacticsSave();TacticsReset();TacticsRestore();Check(tacticPlans[1].mode==2&&tacticPlans[1].end.x==40&&tacticPlans[1].start.x==20,"real save/load restores patrol endpoints");tacticsSave.check^=1;TacticsReset();Check(!TacticsRestoreRecord(tacticsSave)&&!tacticPlans[1].actor,"corrupt tactics record rejected");
 // Stop must finish through a Windows message without any simulation/frame callback.
 World();ReplayControl.mode=1;ReplayLoaded();*(U8*)0x650000=1;*(U32*)0x542530=5;U32 beforeStop=ReplayHash();ReplayControl.mode=9;
 LRESULT reply=ReplayWindowEntry((HWND)1,0x8357,0x4c525757,0);
 Check(reply==0x4c525757&&ReplayControl.mode==5&&ReplayControl.stopFrame==5,"window message acknowledges Stop without a running tick");
 Check(*(U8*)0x650000==1&&ReplayHash()==beforeStop,"background Stop leaves pause and world state untouched");
 bool stopStart=false,stopEnd=false;for(U32 n=0;n<ReplayControl.count;++n){ReplayEvent&e=ReplayControl.events[n];if(e.frame!=5||e.kind!=12)continue;if(e.actor==1)stopStart=true;else if(e.actor==2&&stopStart)stopEnd=true;}Check(stopEnd,"background Stop finishes full paired snapshot before supplementary work facts");
 U32 stoppedEvents=ReplayControl.count;ReplayWindowEntry((HWND)1,0x8357,0x4c525757,0);Check(ReplayControl.count==stoppedEvents,"repeated Stop wakeups do not duplicate final snapshot");
 U8 windowStub[]={0xb8,0x23,0x01,0,0,0xc2,0x10,0};memcpy((void*)0x656000,windowStub,sizeof(windowStub));
 Check(ReplayWindowEntry((HWND)1,0x100,65,0)==0x123,"unrelated window input forwards through original control chain");
 World();ReplayControl.mode=1;ReplayLoaded();*(U8*)0x650000=0;ReplayControl.mode=9;ReplayWindowEntry((HWND)1,0x8357,0x4c525757,0);Check(ReplayControl.mode==5&&!*(U8*)0x650000,"background Stop does not force pause on an unpaused match");
 // A real posted Windows message must finish a frozen background recording.
 HWND window=CreateWindowExA(0,"STATIC","Replay background-stop fixture",0,0,0,10,10,0,0,GetModuleHandleA(0),0);Check(window!=0,"create hidden message-pump fixture");
 WNDPROC old=(WNDPROC)SetWindowLongA(window,GWL_WNDPROC,(LONG)ReplayWindowEntry);
 World();ReplayControl.mode=1;ReplayLoaded();*(U8*)0x650000=1;beforeStop=ReplayHash();ReplayControl.mode=9;
 Check(PostMessageA(window,0x8357,0x4c525757,0)!=0,"post stop wakeup while simulation remains frozen");
 MSG message;DWORD deadline=GetTickCount()+1000;while(ReplayControl.mode==9&&GetTickCount()<deadline){if(PeekMessageA(&message,window,0,0,PM_REMOVE))DispatchMessageA(&message);}
 Check(ReplayControl.mode==5&&ReplayHash()==beforeStop&&*(U8*)0x650000==1,"real Windows dispatch finalizes paused recording without simulation callbacks");
 SetWindowLongA(window,GWL_WNDPROC,(LONG)old);DestroyWindow(window);
 World();ReplayControl.mode=1;ReplayLoaded();AiTraceReset();U32 beforeTrace=ReplayControl.count,hashBefore=ReplayHash();
 AiTraceDecision(2,2,5);AiTraceDecision(2,2,5);AiTraceProduction(2,1,0x800,5000,8,2);AiTraceVisibility(2,1,3);AiTraceVisibility(2,1,3);
 int decisions=0,production=0,visibility=0;for(U32 n=beforeTrace;n<ReplayControl.count;++n){decisions+=ReplayControl.events[n].kind==13;production+=ReplayControl.events[n].kind==14;visibility+=ReplayControl.events[n].kind==15;}
 Check(decisions==1&&production==1&&visibility==1,"extended native channels record decision, production and visibility transitions without duplicate spam");Check(hashBefore==ReplayHash(),"diagnostic traces do not change world state");
 Check(ReplayWorkerClass(1)==1,"idle worker classification uses native task, path and cargo");Word(Unit(1),22)=10;Check(ReplayWorkerClass(1)==3,"carried load is delivery rather than idle");Word(Unit(1),22)=0;*(U32*)(Unit(1)+4)=1;Check(ReplayWorkerClass(1)==4,"queued path is movement rather than idle");*(U32*)(Unit(1)+4)=0;
 beforeTrace=ReplayControl.count;Unit(1)[21]=7;ReplayWorkers(0);ReplayWorkers(0);int workerStates=0;for(U32 n=beforeTrace;n<ReplayControl.count;++n)workerStates+=ReplayControl.events[n].kind==16;Check(workerStates>=1,"worker state changes enter the recording");
 World();ReplayControl.mode=0;Thing(2)[24]=1;*(Point*)(Thing(2)+4)={22,20};Unit(1)[28]=8;Flags(Thing(2))=4;
 Check(!AutocastTarget(1,2,18,4),"native visitor flags reject auto-cast before hire");
 Native(0x424204,(int)(Thing(2)+16),0x80,1);Native(0x424204,(int)(Thing(2)+16),4,2);
 Check((Flags(Thing(2))&0x80)&&!(Flags(Thing(2))&4)&&AutocastTarget(1,2,18,4),"native hiring bit operations make the same worker auto-cast eligible");

 World();ReplayControl.mode=1;ReplayLoaded();U32 telemetryHash=ReplayHash();int nativeEligibility=Native(0x47a32c,2,14);beforeTrace=ReplayControl.count;int wrappedEligibility=Native((U32)ReplayEligibilityEntry,2,14);Check(wrappedEligibility==nativeEligibility,"eligibility wrapper preserves actual native result");bool eligibilityEvent=false;for(U32 n=beforeTrace;n<ReplayControl.count;++n)if(ReplayControl.events[n].kind==18&&ReplayControl.events[n].actor==2&&(ReplayControl.events[n].action&255)==14)eligibilityEvent=true;Check(eligibilityEvent,"native eligibility and contemporaneous blockers recorded");Check(ReplayHash()==telemetryHash,"native telemetry does not change observed world hash");
 *(U16*)(0x587b54+2*0x7628+14*11)=2;*(U8*)0x474cb9=0xe9;*(U32*)0x474cba=(U32)QueueTailFixture-0x474cbe;int queueAnswer=Native((U32)ReplayQueueEntry,2,14);ReplayEvent queued=ReplayControl.events[ReplayControl.count-1];Check(queueAnswer==0x2468&&queued.kind==18&&queued.target==2&&((queued.action>>8)&255)==2,"queue wrapper preserves native result and captures exact assigned actor");
 ReplayControl.mode=0;beforeTrace=ReplayControl.count;queueAnswer=Native((U32)ReplayQueueEntry,2,14);Check(queueAnswer==0x2468&&ReplayControl.count==beforeTrace,"idle native queue wrapper has no diagnostic events");
 World();ReplayControl.mode=1;ReplayLoaded();beforeTrace=ReplayControl.count;*(U32*)0x542530=1000;ReplayClockProbe(true);ReplayEvent clockEvent=ReplayControl.events[ReplayControl.count-1];Check(clockEvent.kind==17&&clockEvent.action==0&&clockEvent.frame==1000,"clock jump is captured without inventing work callbacks");ReplayBeforeTick();ReplayClockProbe(true);Check(ReplayControl.events[ReplayControl.count-1].action==1,"actual work callback counted independently of frame clock");
 Flags(Thing(2))&=~0x80u;ReplayEntity(2,1000);Flags(Thing(2))|=0x80;ReplayEntity(2,1000);Check(ReplayControl.events[ReplayControl.count-1].kind==23&&ReplayControl.events[ReplayControl.count-1].action==2,"hired transition captured even when entity position/task is unchanged");
 *(int*)0x4b3ae4=1;U8*trainingTimer=(U8*)(0x5425b8+9);Word(trainingTimer,0)=1;trainingTimer[7]=12;ReplayTimerEnds(1000);*(int*)0x4b3ae4=0;ReplayTimerEnds(1000);Check(ReplayControl.events[ReplayControl.count-1].kind==22,"training timer removal recorded explicitly");
 aiOrphan[2].phase=1;ReplayLeaderStates(1000);bool orphanObserved=false;for(U32 n=beforeTrace;n<ReplayControl.count;++n)if(ReplayControl.events[n].kind==20&&ReplayControl.events[n].actor==2&&(ReplayControl.events[n].action&255)==1)orphanObserved=true;Check(orphanObserved,"leader-loss protection phase observed without issuing orders");
 // Exercise causal groups through the real recorder, order boundary, callback
 // scheduling and frozen Stop path. The native clone must remain read-only.
 World();ReplayControl.mode=1;ReplayLoaded();U32 causalStart=ReplayControl.count;
 U32 clonedBefore=NativeWorldHash();ReplayObserve(1,1,131,0,145+23*192);
 Check(NativeWorldHash()==clonedBefore,"canonical training-order observation leaves full native clone unchanged");
 bool canonicalPair=false;for(U32 n=causalStart;n+1<ReplayControl.count;++n){ReplayEvent&e=ReplayControl.events[n],&next=ReplayControl.events[n+1];if(e.kind==25&&(e.tile&255)==5&&e.context==1&&e.extra==131)canonicalPair=next.kind==2&&next.actor==1&&next.action==131&&next.context==1&&e.target==n;}
 Check(canonicalPair,"canonical order is immediately preceded by matching causal context with zero-based ordinal");
 Unit(1)[21]=27;Word(Unit(1),12)=7;Word(Unit(1),14)=8;*(U32*)(Unit(1)+4)=0xdeadbeef;
 ReplayAiWorkSnapshot(0,true);bool requestedTraining=false;for(U32 n=causalStart;n<ReplayControl.count;++n){ReplayEvent&e=ReplayControl.events[n];if(e.kind==28&&e.actor==1&&(e.action&255)==0)requestedTraining=e.context==(145u|(23u<<16))&&((e.action>>24)&64)&&((e.action>>24)&32);}
 Check(requestedTraining,"integrated canonical training argument supplies requested coordinates without reading path pointer");
 *(Point*)(Thing(1)+4)={22,20};causalStart=ReplayControl.count;clonedBefore=NativeWorldHash();
 for(int n=0;n<16;++n){ReplayBeforeTick();ReplayAfterTick();}
 Check(NativeWorldHash()==clonedBefore,"same-frame work callbacks modify recorder only, including full native-memory hash");
 bool callbackWork=false;for(U32 n=causalStart;n<ReplayControl.count;++n){ReplayEvent&e=ReplayControl.events[n];if(e.kind==25&&(e.tile&255)==2&&e.action==16&&e.frame==0)callbackWork=true;}
 Check(callbackWork&&replayCallbacks==16,"training observations use actual callback budget while simulation frame is unchanged");
 *(U8*)0x650000=1;causalStart=ReplayControl.count;clonedBefore=NativeWorldHash();ReplayObserve(1,1,7,0,10+10*192);ReplayBeforeTick();
 bool pausedOrderContext=false;for(U32 n=causalStart;n+1<ReplayControl.count;++n){ReplayEvent&e=ReplayControl.events[n],&next=ReplayControl.events[n+1];if(e.kind==25&&(e.tile&255)==5&&e.context==1&&e.extra==7)pausedOrderContext=(e.tile&0x10000)&&e.action==16&&next.kind==1&&next.action==7&&(next.extra&2);}
 Check(pausedOrderContext&&replayCallbacks==16,"tactical-pause order retains its causal callback and paused state without advancing callback counter");
 Check(NativeWorldHash()==clonedBefore,"paused order observation preserves native memory and tactical pause");
 *(U32*)0x544124=5450;causalStart=ReplayControl.count;clonedBefore=NativeWorldHash();ReplayAfterTick();bool sameFrameBank=false;
 for(U32 n=causalStart;n<ReplayControl.count;++n){ReplayEvent&e=ReplayControl.events[n];if(e.kind==31&&e.actor==1)sameFrameBank=e.action==1&&e.target==5000&&e.tile==5450&&e.context==450;}
 Check(sameFrameBank&&NativeWorldHash()==clonedBefore,"same-frame callback captures observed net bank change without attributing or changing it");
 Unit(1)[21]=7;*(U32*)(Unit(1)+4)=0;*(U32*)0x544124=4800;causalStart=ReplayControl.count;clonedBefore=NativeWorldHash();ReplayControl.mode=9;ReplayHeartbeat();
 bool finalBank=false,finalWorker=false,contextValid=true;for(U32 n=0;n<ReplayControl.count;++n){ReplayEvent&e=ReplayControl.events[n];if(e.kind==25&&e.target!=n)contextValid=false;if(n<causalStart)continue;if(e.kind==31&&e.actor==1)finalBank=e.action==2&&e.target==5450&&e.tile==4800&&e.context==650;if(e.kind==29&&e.actor==1)finalWorker=true;if(e.kind>=28&&e.kind<=31){bool joined=false;for(U32 j=causalStart;j<n;++j){ReplayEvent&c=ReplayControl.events[j];if(c.kind==25&&c.actor==e.extra&&(c.tile&0x10000)&&c.action==16)joined=true;}if(!joined)contextValid=false;}}
 Check(finalBank&&finalWorker&&contextValid,"frozen Stop captures final bank and worker facts joined to valid paused causal groups");
 Check(ReplayControl.mode==5&&NativeWorldHash()==clonedBefore,"causal final Stop remains read-only across the entire native clone");
 if(argc>2){FILE*out=fopen(argv[2],"wb");Check(out!=0,"integrated native event export opened");Check(fwrite(ReplayControl.events,sizeof(ReplayEvent),ReplayControl.count,out)==ReplayControl.count,"actual integrated native wire events exported");fclose(out);}
 ReplayControl.mode=0;free(events);printf("PASS %d recorder/injection/observer fixture checks. Full War Wind match determinism is not established by this fixture.\n",checks);return 0;}


