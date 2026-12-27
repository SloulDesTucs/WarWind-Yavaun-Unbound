struct InsightResearchRecord{U32 size,count,magic,version,mask,check;};
static bool InsightRestoreRecord(const InsightResearchRecord&r){if(r.size!=1||r.count!=16||r.magic!=0x49525757||r.version!=1||(r.mask&~0x1feu)||r.check!=(r.magic^r.version^r.mask^0x6ab7e431u))return false;insightResearch=r.mask;return true;}
static void InsightSave(){
 InsightResearchRecord r={1,16,0x49525757,1,insightResearch,0};r.check=r.magic^r.version^r.mask^0x6ab7e431u;
 HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b48e2,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;DWORD done=0;SETUP_API(BOOL(WINAPI*)(HANDLE,LPCVOID,DWORD,LPDWORD,LPOVERLAPPED),"KERNEL32.dll","WriteFile")(h,&r,sizeof(r),&done,0);SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);
}
static void InsightRestore(){
 InsightReset();InsightTick();insightResearch=0;bool found=false;HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b49e6,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
 if(h!=INVALID_HANDLE_VALUE){typedef BOOL(WINAPI*ReadFn)(HANDLE,LPVOID,DWORD,LPDWORD,LPOVERLAPPED);typedef DWORD(WINAPI*SeekFn)(HANDLE,LONG,PLONG,DWORD);ReadFn read=SETUP_API(ReadFn,"KERNEL32.dll","ReadFile");SeekFn seek=SETUP_API(SeekFn,"KERNEL32.dll","SetFilePointer");DWORD done=0;bool ok=seek(h,10,0,FILE_BEGIN)!=INVALID_SET_FILE_POINTER;
 for(int i=0;i<10000&&ok;++i){U32 header[2];ok=read(h,header,8,&done,0)&&done==8;if(!ok)break;if(i>=25&&header[0]==1&&header[1]==16){InsightResearchRecord r={1,16};ok=read(h,&r.magic,16,&done,0)&&done==16;if(ok&&r.magic==0x49525757){found=InsightRestoreRecord(r);break;}}else{ok=header[0]&&header[1]&&header[0]<1000000&&header[1]<1000000&&header[0]<=64000000/header[1];if(ok)ok=seek(h,header[0]*header[1],0,FILE_CURRENT)!=INVALID_SET_FILE_POINTER;}}
 SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);}
 // Existing learned Insight remains castable independently of clan research.
}
