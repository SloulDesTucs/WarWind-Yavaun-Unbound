struct TacticsSaveRecord{U32 size,count,magic,version,check;TacticPlan units[255];};
static TacticsSaveRecord tacticsSave;
static U32 TacticsCheck(const TacticsSaveRecord&r){U32 hash=2166136261u;const U8*p=(const U8*)r.units;for(unsigned i=0;i<sizeof(r.units);++i)hash=(hash^p[i])*16777619u;return hash^r.magic^r.version;}
static bool TacticsRestoreRecord(const TacticsSaveRecord&r){
 if(r.size!=1||r.count!=sizeof(r)-8||r.magic!=0x47545757||r.version!=1||r.check!=TacticsCheck(r))return false;
 for(int e=1;e<255;++e){const TacticPlan&j=r.units[e];if(!j.actor)continue;if(j.ext!=e||!TacticsActor(j.actor)||Word(Thing(j.actor),2)!=e||Thing(j.actor)[24]!=j.owner||Thing(j.actor)[0]!=j.type||j.mode<1||j.mode>2||j.leg>1||!Inside(j.start)||!Inside(j.end))return false;}
 memcpy(tacticPlans,r.units,sizeof(r.units));for(int e=1;e<255;++e)tacticPlans[e].retry=0;return true;
}
static void TacticsSave(){
 bool any=false;for(int e=1;e<255;++e)if(tacticPlans[e].actor)any=true;if(!any)return;
 tacticsSave.size=1;tacticsSave.count=sizeof(tacticsSave)-8;tacticsSave.magic=0x47545757;tacticsSave.version=1;for(int e=0;e<255;++e)tacticsSave.units[e]=tacticPlans[e].actor&&TacticsManaged(tacticPlans[e].actor)?tacticPlans[e]:TacticPlan{};tacticsSave.check=TacticsCheck(tacticsSave);
 HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b48e2,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;DWORD done=0;SETUP_API(BOOL(WINAPI*)(HANDLE,LPCVOID,DWORD,LPDWORD,LPOVERLAPPED),"KERNEL32.dll","WriteFile")(h,&tacticsSave,sizeof(tacticsSave),&done,0);SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);
}
static void TacticsRestore(){
 TacticsReset();HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b49e6,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;
 typedef BOOL(WINAPI*ReadFn)(HANDLE,LPVOID,DWORD,LPDWORD,LPOVERLAPPED);typedef DWORD(WINAPI*SeekFn)(HANDLE,LONG,PLONG,DWORD);ReadFn read=SETUP_API(ReadFn,"KERNEL32.dll","ReadFile");SeekFn seek=SETUP_API(SeekFn,"KERNEL32.dll","SetFilePointer");DWORD done=0;bool ok=seek(h,10,0,FILE_BEGIN)!=INVALID_SET_FILE_POINTER,found=false;
 for(int i=0;i<10000&&ok;++i){U32 header[2];ok=read(h,header,8,&done,0)&&done==8;if(!ok)break;
  if(i>=25&&header[0]==1&&header[1]==sizeof(tacticsSave)-8){tacticsSave.size=header[0];tacticsSave.count=header[1];ok=read(h,&tacticsSave.magic,header[1],&done,0)&&done==header[1];if(ok&&tacticsSave.magic==0x47545757){found=true;break;}}
  else{ok=header[0]&&header[1]&&header[0]<1000000&&header[1]<1000000&&header[0]<=64000000/header[1];if(ok)ok=seek(h,header[0]*header[1],0,FILE_CURRENT)!=INVALID_SET_FILE_POINTER;}
 }
 SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);if(ok&&found)TacticsRestoreRecord(tacticsSave);
}