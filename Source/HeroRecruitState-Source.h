// Per-match rejection masks: one bit per clan, one byte per named hero.
static U8 heroRejected[15];
static void HeroRecruitReset(){memset(heroRejected,0,sizeof(heroRejected));}
static bool HeroRejectedBy(int type,int playerIndex){return type>=52&&type<=66&&playerIndex>=0&&playerIndex<8&&(heroRejected[type-52]&(1u<<playerIndex));}
static void HeroRecordRejection(int id){
 if(id<1||id>=2048)return;U8*t=Thing(id);int type=t[0],owner=t[24];
 if(t[1]==2&&type>=52&&type<=66&&owner>=1&&owner<=8)heroRejected[type-52]|=(U8)(1u<<(owner-1));
}
struct HeroRecruitSaveRecord{U32 size,count,magic,version,check;U8 units[15];U8 pad;};
static HeroRecruitSaveRecord heroRecruitSave;
static U32 HeroRecruitCheck(const HeroRecruitSaveRecord&r){U32 hash=2166136261u;const U8*p=(const U8*)r.units;for(unsigned i=0;i<sizeof(r.units);++i)hash=(hash^p[i])*16777619u;return hash^r.magic^r.version;}
static bool HeroRecruitRestoreRecord(const HeroRecruitSaveRecord&r){
 if(r.size!=1||r.count!=sizeof(r)-8||r.magic!=0x52485757||r.version!=1||r.check!=HeroRecruitCheck(r))return false;
 memcpy(heroRejected,r.units,sizeof(r.units));return true;
}
static void HeroRecruitSave(){
 bool any=false;for(int i=0;i<15;++i)if(heroRejected[i])any=true;if(!any)return;
 heroRecruitSave.size=1;heroRecruitSave.count=sizeof(heroRecruitSave)-8;heroRecruitSave.magic=0x52485757;heroRecruitSave.version=1;memcpy(heroRecruitSave.units,heroRejected,sizeof(heroRecruitSave.units));heroRecruitSave.check=HeroRecruitCheck(heroRecruitSave);
 HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b48e2,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;DWORD done=0;SETUP_API(BOOL(WINAPI*)(HANDLE,LPCVOID,DWORD,LPDWORD,LPOVERLAPPED),"KERNEL32.dll","WriteFile")(h,&heroRecruitSave,sizeof(heroRecruitSave),&done,0);SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);
}
static void HeroRecruitRestore(){
 HeroRecruitReset();HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b49e6,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;
 typedef BOOL(WINAPI*ReadFn)(HANDLE,LPVOID,DWORD,LPDWORD,LPOVERLAPPED);typedef DWORD(WINAPI*SeekFn)(HANDLE,LONG,PLONG,DWORD);ReadFn read=SETUP_API(ReadFn,"KERNEL32.dll","ReadFile");SeekFn seek=SETUP_API(SeekFn,"KERNEL32.dll","SetFilePointer");DWORD done=0;bool ok=seek(h,10,0,FILE_BEGIN)!=INVALID_SET_FILE_POINTER,found=false;
 for(int i=0;i<10000&&ok;++i){U32 header[2];ok=read(h,header,8,&done,0)&&done==8;if(!ok)break;
  if(i>=25&&header[0]==1&&header[1]==sizeof(heroRecruitSave)-8){heroRecruitSave.size=header[0];heroRecruitSave.count=header[1];ok=read(h,&heroRecruitSave.magic,header[1],&done,0)&&done==header[1];if(ok&&heroRecruitSave.magic==0x52485757){found=true;break;}}
  else{ok=header[0]&&header[1]&&header[0]<1000000&&header[1]<1000000&&header[0]<=64000000/header[1];if(ok)ok=seek(h,header[0]*header[1],0,FILE_CURRENT)!=INVALID_SET_FILE_POINTER;}
 }
 SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);if(ok&&found)HeroRecruitRestoreRecord(heroRecruitSave);
}
extern "C" __declspec(naked) void HeroRejectEntry(){__asm{
 pushfd
 pushad
 movzx eax,word ptr [ebp-8]
 push eax
 call HeroRecordRejection
 add esp,4
 popad
 popfd
 xor eax,eax
 mov ax,[ebp-8]
 push 0x48c1c2
 ret
}}
