#include <windows.h>
#include <stdio.h>
static int checks;
static void Check(bool ok,const char* m){++checks;if(!ok){printf("FAIL %s\n",m);ExitProcess(1);}}
static void Ready(HWND window){DWORD fn=0x486a9c;__asm{
 pushad
 mov eax,window
 call fn
 popad
}}
int main(){
 for(DWORD address: {0x480000u,0x600000u})if(VirtualAlloc((void*)address,address==0x600000?0x30000:0x10000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE)!=(void*)address)return 77;
 FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 2;fseek(f,0x86a9c,SEEK_SET);fread((void*)0x486a9c,1,0x98,f);fclose(f);
 *(void**)0x6203c8=(void*)GetDlgItem;*(void**)0x620414=(void*)SendMessageA;*(void**)0x6203b0=(void*)EnableWindow;
 HWND parent=CreateWindowExA(0,"STATIC","Readiness test",WS_OVERLAPPEDWINDOW,0,0,640,480,0,0,0,0);
 HWND play=CreateWindowExA(0,"BUTTON","Play",WS_CHILD,0,0,100,30,parent,(HMENU)8,0,0);
 HWND map=CreateWindowExA(0,"COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,0,0,100,100,parent,(HMENU)300,0,0);SendMessageA(map,CB_ADDSTRING,0,(LPARAM)"8-player map");SendMessageA(map,CB_SETCURSEL,0,0);
 HWND players[8];for(int i=0;i<8;++i){players[i]=CreateWindowExA(0,"COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,0,0,100,100,parent,(HMENU)(400+i),0,0);for(const char* s:{"Closed","Open","Computer","Des"})SendMessageA(players[i],CB_ADDSTRING,0,(LPARAM)s);SendMessageA(players[i],CB_SETCURSEL,1,0);}
 *(DWORD*)0x61254c=1;Ready(parent);Check(!IsWindowEnabled(play),"open slots disable Play");
 for(int i=0;i<8;++i)SendMessageA(players[i],CB_SETCURSEL,i==0?3:2,0);
 Check(!IsWindowEnabled(play),"reproduce stale disabled Play after automatic setup");Ready(parent);Check(IsWindowEnabled(play),"native recheck enables completed eight-player setup");
 SendMessageA(players[7],CB_SETCURSEL,1,0);Ready(parent);Check(!IsWindowEnabled(play),"real open slot still blocks Play");SendMessageA(players[7],CB_SETCURSEL,2,0);Ready(parent);Check(IsWindowEnabled(play),"closing last open slot unlocks Play");
 SendMessageA(map,CB_SETCURSEL,(WPARAM)-1,0);Ready(parent);Check(!IsWindowEnabled(play),"no selected map remains blocked");SendMessageA(map,CB_SETCURSEL,0,0);Ready(parent);Check(IsWindowEnabled(play),"selected map enables ready setup");*(DWORD*)0x61254c=0;Ready(parent);Check(!IsWindowEnabled(play),"non-host mode remains blocked");
 DestroyWindow(parent);printf("PASS %d original-game Play readiness checks.\n",checks);
}
