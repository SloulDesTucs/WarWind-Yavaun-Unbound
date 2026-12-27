// Single-player setup presentation. All native control IDs and launch commands
// stay intact; map files and the native scenario initialization are unchanged.
#include <windows.h>
static int RefreshCountedMaps(int window);
static int setupWindow;static bool setupOriginal;static int setupPreviewIndex=-2;
static bool SetupActive(int window){return setupWindow==window;}
static HBRUSH setupBrush,setupInputBrush;static HFONT setupFont;
static U32 setupPixels[192*192];static bool setupPreviewValid;
static U8 setupLevel[170998];static bool setupLegacyOwners;
static int SetupPlayerOwner(int raw){return setupLegacyOwners?raw:raw>=9&&raw<=12?raw-4:raw<=4?raw:0;}
static int SetupRawOwner(int player){return player>=5&&player<=8?player+4:player;}
struct SetupStarts {int count,x[8],y[8],owner[8];};
static SetupStarts setupStarts;
static int setupNumbers[8];
static bool SetupValidNumbers(const int*n){if(!setupPreviewValid||setupStarts.count<1)return false;if(LastStandSelected(setupWindow)){if(setupStarts.count>3)return false;for(int i=0;i<setupStarts.count;++i)if(setupStarts.owner[i]<1||setupStarts.owner[i]>3)return false;}int supported=0;for(int slot=0;slot<8;++slot)if(*(U8*)(0x6127c5+slot*42))++supported;if(supported!=setupStarts.count)return false;for(int i=0;i<setupStarts.count;++i){int matches=0;for(int j=0;j<setupStarts.count;++j)if(n[j]==setupStarts.owner[i])++matches;if(matches!=1)return false;}return true;}
// Resolve presentation APIs from the system export table. The renderer's
// GetProcAddress/GetSystemMetrics/SetWindowPos wrappers use a 640x480 game canvas;
// a desktop dialog must use the actual Windows coordinates and drawing APIs.
static void* SetupExport(const char*module,const char*name,int depth){
 if(depth>4)return 0;U8*base=(U8*)(*(TeamModuleFn*)0x620564)(module);if(!base)return 0;
 U8*nt=base+*(U32*)(base+60);U32 rva=*(U32*)(nt+120),size=*(U32*)(nt+124);if(!rva)return 0;U8*exports=base+rva;
 U32*names=(U32*)(base+*(U32*)(exports+32));U16*ordinals=(U16*)(base+*(U32*)(exports+36));U32*functions=(U32*)(base+*(U32*)(exports+28));U32 address=0;
 for(U32 i=0;i<*(U32*)(exports+24);++i){const char*entry=(const char*)(base+names[i]);int k=0;for(;name[k]&&name[k]==entry[k];++k){}if(!name[k]&&!entry[k]){address=functions[ordinals[i]];break;}}
 if(!address)return 0;
 if(address>=rva&&address<rva+size){const char*forward=(const char*)(base+address);char target[96];int k=0;for(;k<85&&forward[k]&&forward[k]!='.';++k)target[k]=forward[k];if(forward[k]!='.')return 0;target[k]=0;return SetupExport(target,forward+k+1,depth+1);}
 return base+address;
}
static void* SetupApi(const char*module,const char*name){void*value=SetupExport(module,name,0);if(value)return value;int handle=(*(TeamModuleFn*)0x620564)(module);return (void*)(*(TeamProcFn*)0x620568)(handle,name);}
#define SETUP_API(type,module,name) ((type)SetupApi(module,name))
// Keep the game's software-cursor nesting balanced across the hosted WinForms UI.
static bool setupGeneratorCursorPending,setupGeneratorRendererPending;static int setupGeneratorCursorLevel;
static void SetupSyncGamePointer(){HWND owner=(HWND)*(U32*)0x4c2c20;POINT point;if(!SETUP_API(BOOL(WINAPI*)(HWND),"USER32.dll","IsWindow")(owner))return;if(SETUP_API(BOOL(WINAPI*)(LPPOINT),"USER32.dll","GetCursorPos")(&point)&&SETUP_API(BOOL(WINAPI*)(HWND,LPPOINT),"USER32.dll","ScreenToClient")(owner,&point))SETUP_API(BOOL(WINAPI*)(HWND,UINT,WPARAM,LPARAM),"USER32.dll","PostMessageA")(owner,WM_MOUSEMOVE,0,MAKELPARAM(point.x,point.y));}
static void SetupRestoreGeneratorCursor(){if(!setupGeneratorCursorPending)return;setupGeneratorCursorPending=false;int target=setupGeneratorCursorLevel>1?1:setupGeneratorCursorLevel;for(int i=0;i<256;++i){int current=*(signed char*)0x4c2c24;if(current==target)break;Native(current>target?0x413fc8:0x413ff8);}SetupSyncGamePointer();}
static void SetupBeginGeneratorCursor(int window){SETUP_API(BOOL(WINAPI*)(HWND,UINT_PTR),"USER32.dll","KillTimer")((HWND)window,0x435047);SetupRestoreGeneratorCursor();setupGeneratorCursorLevel=*(signed char*)0x4c2c24;setupGeneratorCursorPending=true;setupGeneratorRendererPending=true;}
static void CALLBACK SetupGeneratorCursorTimer(HWND window,UINT,UINT_PTR timer,DWORD){SETUP_API(BOOL(WINAPI*)(HWND,UINT_PTR),"USER32.dll","KillTimer")(window,timer);if(SetupActive((int)window))SetupRestoreGeneratorCursor();}
static void SetupEndGeneratorCursor(int window){HWND captured=SETUP_API(HWND(WINAPI*)(),"USER32.dll","GetCapture")();if(captured== (HWND)window||captured==(HWND)*(U32*)0x4c2c20||SETUP_API(BOOL(WINAPI*)(HWND,HWND),"USER32.dll","IsChild")((HWND)window,captured))SETUP_API(BOOL(WINAPI*)(),"USER32.dll","ReleaseCapture")();SETUP_API(UINT_PTR(WINAPI*)(HWND,UINT_PTR,UINT,TIMERPROC),"USER32.dll","SetTimer")((HWND)window,0x435047,80,SetupGeneratorCursorTimer);}
// The hidden modal setup temporarily disables its game owner. Explicitly hand
// input back after Play/Cancel, then once after the modal loop has unwound.
static void SetupRestoreGameInput(bool foreground){
 HWND owner=(HWND)*(U32*)0x4c2c20;
 if(!SETUP_API(BOOL(WINAPI*)(HWND),"USER32.dll","IsWindow")(owner))return;
 SETUP_API(BOOL(WINAPI*)(HWND,BOOL),"USER32.dll","EnableWindow")(owner,TRUE);
 SETUP_API(BOOL(WINAPI*)(),"USER32.dll","ReleaseCapture")();
 if(foreground)SETUP_API(BOOL(WINAPI*)(HWND),"USER32.dll","SetForegroundWindow")(owner);
 SETUP_API(HWND(WINAPI*)(HWND),"USER32.dll","SetActiveWindow")(owner);
 SETUP_API(HWND(WINAPI*)(HWND),"USER32.dll","SetFocus")(owner);SetupSyncGamePointer();
}
// The renderer unlocks mouse control when the external generator takes focus.
// Returning to the setup dialog is not an activation of the game canvas, and
// closing that dialog does not cause another cross-process activation event.
static void SetupReacquireRendererMouse(HWND owner){
 if(!setupGeneratorRendererPending||!SETUP_API(BOOL(WINAPI*)(HWND),"USER32.dll","IsWindow")(owner)||SETUP_API(HWND(WINAPI*)(),"USER32.dll","GetForegroundWindow")()!=owner)return;
 setupGeneratorRendererPending=false;
 if(SetupExport("ddraw.dll","WWFX_Available",0))SETUP_API(LRESULT(WINAPI*)(HWND,UINT,WPARAM,LPARAM),"USER32.dll","SendMessageA")(owner,WM_ACTIVATEAPP,TRUE,0);
 SetupSyncGamePointer();
}
static void CALLBACK SetupFocusTimer(HWND owner,UINT,UINT_PTR timer,DWORD){
 SETUP_API(BOOL(WINAPI*)(HWND,UINT_PTR),"USER32.dll","KillTimer")(owner,timer);
 // Do not reclaim focus if the player has deliberately switched to another app
 // or if a new game error/settings dialog is in front.
 if(SETUP_API(HWND(WINAPI*)(),"USER32.dll","GetForegroundWindow")()==owner){SetupRestoreGameInput(false);SetupReacquireRendererMouse(owner);}
}
static void SetupFinishInput(){
 SetupRestoreGameInput(true);HWND owner=(HWND)*(U32*)0x4c2c20;
 if(SETUP_API(BOOL(WINAPI*)(HWND),"USER32.dll","IsWindow")(owner))
  SETUP_API(UINT_PTR(WINAPI*)(HWND,UINT_PTR,UINT,TIMERPROC),"USER32.dll","SetTimer")(owner,0x435046,80,SetupFocusTimer);
}
static int SetupApplyNumbers(const int*n){
 if(!SetupValidNumbers(n))return 0;bool changed=false;for(int i=0;i<setupStarts.count;++i)if(n[i]!=setupStarts.owner[i])changed=true;
 if(!changed)return 1;
 static U8 copy[170998];for(int i=0;i<170998;++i)copy[i]=setupLevel[i];
 const int objects=92226;for(int id=1;id<2048;++id){U8*t=copy+objects+id*32;if(!t[1])continue;int owner=SetupPlayerOwner(t[24]);for(int i=0;i<setupStarts.count;++i)if(owner==setupStarts.owner[i]){t[24]=(U8)SetupRawOwner(n[i]);break;}}
 char folder[260],path[260];DWORD length=SETUP_API(DWORD(WINAPI*)(DWORD,LPSTR),"KERNEL32.dll","GetTempPathA")(220,folder);if(!length||length>=220)return -1;
 CommunityCopy(folder+length,"WarWind-CmdPause-Starts",260-length);SETUP_API(BOOL(WINAPI*)(LPCSTR,LPSECURITY_ATTRIBUTES),"KERNEL32.dll","CreateDirectoryA")(folder,0);
 U32 hash=2166136261u;for(int i=0;i<170998;++i){hash^=copy[i];hash*=16777619u;}CommunityCopy(path,folder,260);int end=0;while(path[end])++end;path[end++]='\\';const char*hex="0123456789ABCDEF";for(int i=7;i>=0;--i)path[end++]=hex[(hash>>(i*4))&15];CommunityCopy(path+end,".LVL",260-end);
 HANDLE file=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")(path,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);if(file==INVALID_HANDLE_VALUE)return -1;DWORD wrote=0;BOOL ok=SETUP_API(BOOL(WINAPI*)(HANDLE,LPCVOID,DWORD,LPDWORD,LPOVERLAPPED),"KERNEL32.dll","WriteFile")(file,copy,sizeof(copy),&wrote,0);SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(file);if(!ok||wrote!=sizeof(copy))return -1;
 CommunityCopy((char*)0x6129f4,path,260);return 1;
}


static int setupWidth=1100,setupHeight=760;
static int SX(int value){return value*setupWidth/1100;}static int SY(int value){return value*setupHeight/760;}
static int setupControlHeight[1024];static unsigned setupMoves;
static void SetupPosition(int window,int id,int x,int y,int w,int h){
 HWND control=(HWND)TeamItem()(window,id);if(!control)return;int px=SX(x),py=SY(y),pw=SX(w),ph=SY(h);RECT current;
 if(SETUP_API(BOOL(WINAPI*)(HWND,LPRECT),"USER32.dll","GetWindowRect")(control,&current)){
  SETUP_API(int(WINAPI*)(HWND,HWND,LPPOINT,UINT),"USER32.dll","MapWindowPoints")(0,(HWND)window,(POINT*)&current,2);
  // Combo boxes report their collapsed height. Remember the requested drop height.
  if(current.left==px&&current.top==py&&current.right-current.left==pw&&id<1024&&setupControlHeight[id]==ph)return;
 }
 SETUP_API(BOOL(WINAPI*)(HWND,HWND,int,int,int,int,UINT),"USER32.dll","SetWindowPos")(control,0,px,py,pw,ph,0x14);if(id<1024)setupControlHeight[id]=ph;++setupMoves;
}
static void SetupShow(int window,int id,bool show){HWND control=(HWND)TeamItem()(window,id);if(!control)return;LONG style=SETUP_API(LONG(WINAPI*)(HWND,int),"USER32.dll","GetWindowLongA")(control,GWL_STYLE);if(((style&WS_VISIBLE)!=0)!=show)SETUP_API(BOOL(WINAPI*)(HWND,int),"USER32.dll","ShowWindow")(control,show?SW_SHOW:SW_HIDE);}

static int SetupControl(int window,const char*kind,const char*text,U32 style,int id){int c=TeamItem()(window,id);if(c)return c;c=(*(TeamCreateFn*)0x6203a0)(0,kind,text,style,0,0,0,0,window,id,0,0);TeamSend()(c,0x30,(U32)setupFont,1);return c;}
static void SetupInvalidate(int window){
 typedef BOOL(WINAPI*InvalidateFn)(HWND,const RECT*,BOOL);InvalidateFn invalidate=SETUP_API(InvalidateFn,"USER32.dll","InvalidateRect");
 invalidate((HWND)window,0,FALSE);
 // WS_CLIPCHILDREN prevents a parent redraw from repainting owner-drawn tabs.
 // Repaint both from the same selection state, erasing the previous underline.
 for(int id=501;id<=502;++id){HWND tab=(HWND)TeamItem()(window,id);if(tab)invalidate(tab,0,FALSE);}
}
static void SetupSelectDefaultMap(int window){
 int combo=TeamItem()(window,300),count=TeamSend()(combo,CB_GETCOUNT,0,0);if(count<=0)return;
 // Counted multiplayer maps are sorted highest player count first. Preserve
 // the prior last-entry default for uncounted original scenario lists.
 char first[256]={};TeamSend()(combo,CB_GETLBTEXT,0,(int)first);
 int selection=first[0]=='('&&first[1]>='1'&&first[1]<='8'&&first[2]==')'?0:count-1;
 TeamSend()(combo,CB_SETCURSEL,selection,0);TeamSend()(window,WM_COMMAND,MAKEWPARAM(300,CBN_SELCHANGE),combo);
}
static void SetupTypeMenu(int window){int combo=TeamItem()(window,529);if(!combo)return;TeamSend()(combo,CB_RESETCONTENT,0,0);const int original[6]={0,1,3,4,5,6};const char*names[7]={"Scenario","Rabbit","Skirmish","Seven vs. Computer","Battle Royal","Scavenger Hunt","Escort"};int selected=0;for(int i=0;i<(setupOriginal?6:3);++i){int type=setupOriginal?original[i]:i+2;const char*name=setupOriginal?names[type]:i==0?"Skirmish":i==1?"Convoy":"Last Stand";int row=TeamSend()(combo,CB_ADDSTRING,0,(int)name);TeamSend()(combo,CB_SETITEMDATA,row,type);if(*(U8*)(0x612afc+type))selected=row;}TeamSend()(combo,CB_SETCURSEL,selected,0);}
static void SetupSyncSelection(int combo,int selection){
 if(combo&&!TeamSend()(combo,CB_GETDROPPEDSTATE,0,0)&&TeamSend()(combo,CB_GETCURSEL,0,0)!=selection)TeamSend()(combo,CB_SETCURSEL,selection,0);
}
#include "RacePresets-UI.h"
static void SetupLayout(int window){
 if(setupWindow!=window)return;
 if(TeamSend()(TeamItem()(window,300),CB_GETCURSEL,0,0)<0){char description[256]={};TeamSend()(TeamItem()(window,1000),WM_GETTEXT,256,(int)description);const char*brief="Choose a map, then assign players, races and teams.";int k=0;for(;brief[k]&&brief[k]==description[k];++k){}if(brief[k]||description[k])TeamSend()(TeamItem()(window,1000),WM_SETTEXT,0,(int)brief);}

 SetupPosition(window,501,26,24,260,40);SetupPosition(window,502,296,24,260,40);
 SetupPosition(window,532,625,24,130,32);SetupPosition(window,504,765,27,95,26);SetupPosition(window,503,860,24,200,32);
 SetupPosition(window,300,250,124,306,360);SetupPosition(window,531,26,129,220,26);SetupShow(window,1000,false);
 SetupShow(window,1013,false);
 const int order[7]={202,200,201,203,204,205,206};
 for(int id=200;id<=206;++id)SetupShow(window,id,false);
 SetupPosition(window,530,26,92,200,26);SetupPosition(window,529,250,87,274,200);SetupPosition(window,533,528,87,28,24);

 SetupPosition(window,1011,116,244,128,22);SetupPosition(window,1012,250,244,46,22);SetupPosition(window,490,376,244,35,22);SetupShow(window,490,true);SetupPosition(window,528,472,244,84,22);
 SetupControl(window,"BUTTON","Preset",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,534);SetupPosition(window,534,300,239,70,26);(*(TeamEnableFn*)0x6203b0)(TeamItem()(window,534),TeamPresetAllowed(window)&&RacePresetAllowed(0,TeamSupportedCount()));
 for(int i=0;i<8;++i){int y=274+i*26;SetupPosition(window,430+i,26,y+4,84,25);SetupPosition(window,400+i,116,y,128,230);SetupPosition(window,410+i,250,y,120,220);SetupPosition(window,480+i,376,y,90,230);SetupShow(window,480+i,true);SetupPosition(window,520+i,472,y,84,220);// Owner-drawn combos use their own selection height; match the native controls.
 int colour=TeamItem()(window,520+i),reference=TeamItem()(window,410+i);RECT a,b;
 if(colour&&reference&&SETUP_API(BOOL(WINAPI*)(HWND,LPRECT),"USER32.dll","GetWindowRect")((HWND)reference,&a)&&SETUP_API(BOOL(WINAPI*)(HWND,LPRECT),"USER32.dll","GetWindowRect")((HWND)colour,&b)){
 int delta=(a.bottom-a.top)-(b.bottom-b.top),height=TeamSend()(colour,CB_GETITEMHEIGHT,(U32)-1,0);
 if(delta&&height>=0&&height+delta>0)TeamSend()(colour,CB_SETITEMHEIGHT,(U32)-1,height+delta);
 }
 SetupShow(window,420+i,false);}
 SetupShow(window,1010,false);SetupShow(window,1001,false);
 bool last=LastStandSelected(window);for(int id=507;id<=509;++id)SetupShow(window,id,last);
 SetupPosition(window,509,625,665,190,26);SetupPosition(window,507,820,660,100,30);SetupPosition(window,508,930,660,100,30);
 (*(TeamEnableFn*)0x6203b0)(TeamItem()(window,508),last&&TeamSend()(TeamItem()(window,507),BM_GETCHECK,0,0)==BST_UNCHECKED);
 bool preset=TeamPresetAllowed(window);if(!preset)teamPresetChoice=0;SetupSyncSelection(TeamItem()(window,510),teamPresetChoice);(*(TeamEnableFn*)0x6203b0)(TeamItem()(window,510),preset);
 SetupPosition(window,513,26,166,220,26);SetupPosition(window,512,250,161,306,100);SetupSyncSelection(TeamItem()(window,512),goalChoice);(*(TeamEnableFn*)0x6203b0)(TeamItem()(window,512),GoalAllowed(window));
 SetupShow(window,511,false);SetupPosition(window,510,412,239,54,160);
 SetupPosition(window,506,26,203,220,26);SetupPosition(window,505,250,198,58,24);
 // Match the collapsed dropdown height using its actual Windows dimensions.
 HWND resourceBox=(HWND)TeamItem()(window,505),teamBox=(HWND)TeamItem()(window,510);RECT resourceRect,teamRect;
 if(resourceBox&&teamBox&&SETUP_API(BOOL(WINAPI*)(HWND,LPRECT),"USER32.dll","GetWindowRect")(resourceBox,&resourceRect)&&SETUP_API(BOOL(WINAPI*)(HWND,LPRECT),"USER32.dll","GetWindowRect")(teamBox,&teamRect)&&resourceRect.bottom-resourceRect.top!=teamRect.bottom-teamRect.top)
  SETUP_API(BOOL(WINAPI*)(HWND,HWND,int,int,int,int,UINT),"USER32.dll","SetWindowPos")(resourceBox,0,0,0,resourceRect.right-resourceRect.left,teamRect.bottom-teamRect.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
 SetupPosition(window,8,750,697,150,38);SetupPosition(window,2,915,697,145,38);
}
static void SetupFromGameFolder(const char*relative,char*out){
 if(relative[0]=='\\'||relative[0]=='/'||relative[1]==':'){CommunityCopy(out,relative,1024);return;}
 SETUP_API(DWORD(WINAPI*)(HMODULE,LPSTR,DWORD),"KERNEL32.dll","GetModuleFileNameA")(0,out,1024);
 int end=0;for(int i=0;out[i];++i)if(out[i]=='\\'||out[i]=='/')end=i+1;
 CommunityCopy(out+end,relative,1024-end);
}
static void SetupPreview(int window){
 int combo=TeamItem()(window,300),selected=TeamSend()(combo,CB_GETCURSEL,0,0),index=selected<0?-1:TeamSend()(combo,CB_GETITEMDATA,selected,0);
 if(index==setupPreviewIndex)return;setupPreviewIndex=index;setupPreviewValid=false;setupStarts.count=0;
 if(index<0||index>=*(int*)0x612af8){SetupInvalidate(window);return;}
 char*record=(char*)(*(U32*)0x612760+index*294);char path[1024];CommunityEntry*external=CommunityRecord(record);
 if(external)CommunityCopy(path,external->level,1024);else{
  char scenario[1024];scenario[0]=0;Native(0x486b34,(int)scenario);int n=0;while(n<700&&scenario[n])++n;const char*network="network\\";for(int i=0;network[i];++i)scenario[n++]=network[i];CommunityCopy(scenario+n,record,1024-n);
  typedef DWORD(WINAPI*ProfileFn)(LPCSTR,LPCSTR,LPCSTR,LPSTR,DWORD,LPCSTR);
  SETUP_API(ProfileFn,"KERNEL32.dll","GetPrivateProfileStringA")("General","MapPath","",path,1024,scenario);
  if(!path[0]){char absolute[1024];SetupFromGameFolder(scenario,absolute);SETUP_API(ProfileFn,"KERNEL32.dll","GetPrivateProfileStringA")("General","MapPath","",path,1024,absolute);}
 }
 if(!path[0]){SetupInvalidate(window);return;}
 HANDLE file=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);
 if(file==INVALID_HANDLE_VALUE){char absolute[1024];SetupFromGameFolder(path,absolute);file=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")(absolute,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);}
 U8*map=setupLevel;DWORD got=0;
 if(file!=INVALID_HANDLE_VALUE){SETUP_API(BOOL(WINAPI*)(HANDLE,LPVOID,DWORD,LPDWORD,LPOVERLAPPED),"KERNEL32.dll","ReadFile")(file,map,sizeof(setupLevel),&got,0);SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(file);}
 if(got==sizeof(setupLevel)&&map[0]=='W'&&map[1]=='A'&&map[2]=='R'&&map[3]=='M'&&map[4]=='A'&&map[5]=='P'){
  // Block 3 is native 192x192 collision terrain, following both palettes and artwork.
  int collision=10+8+8+8+8+8+18432+8;
  for(int y=0;y<192;++y)for(int x=0;x<192;++x){int at=(y*192+x)*2+collision,kind=(*(U16*)(map+at))>>11;U32 color=kind==30?0x102c60:kind==29?0x9f8248:kind<2?0x285633:kind==6||kind==7?0x28bad5:kind==28?0x5d5144:0x797346;if(kind==31){int tile=(y/2)*96+x/2,word=*(U16*)(map+50+tile*2),slot=(word>>2)&15,ground=slot<8?map[18+slot]:5;color=ground==0?0x9f8248:ground==7?0x5d5144:ground==3?0xb6cbd0:ground==2?0x898b81:0x797346;}setupPixels[y*192+x]=color;}
  int objects=collision+73728+8;
  bool low=false,high=false;for(int id=1;id<2048;++id){U8*t=map+objects+id*32;if(t[1]==2&&(t[0]==12||t[0]==22||t[0]==32||t[0]==42)){if(t[24]>=5&&t[24]<=8)low=true;if(t[24]>=9&&t[24]<=12)high=true;}}
  setupLegacyOwners=GeneratedSkirmish(window)&&low&&!high;
  for(int id=1;id<2048;++id){U8*t=map+objects+id*32;if(t[1]!=2||!(t[0]==12||t[0]==22||t[0]==32||t[0]==42))continue;int x=*(U16*)(t+4),y=*(U16*)(t+6),owner=SetupPlayerOwner(t[24]);bool found=false;for(int i=0;i<setupStarts.count;++i)if(setupStarts.owner[i]==owner)found=true;if(owner>=1&&owner<=8&&!found&&setupStarts.count<8){int n=setupStarts.count++;setupStarts.x[n]=x;setupStarts.y[n]=y;setupStarts.owner[n]=setupNumbers[n]=owner;}for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx)if((unsigned)(x+dx)<192&&(unsigned)(y+dy)<192)setupPixels[(y+dy)*192+x+dx]=0xffdd70;}
  setupPreviewValid=true;
 }
 SetupInvalidate(window);
}
// Menu defaults to 5000 and accepts one to four digits. Commit only on Play.
static int SetupResourceAmount(int window){
 if(setupWindow!=window)return -1;char text[16]={};TeamSend()(TeamItem()(window,505),WM_GETTEXT,16,(int)text);if(!text[0])return -2;
 int amount=0;for(int i=0;text[i];++i){if(i>=4||text[i]<'0'||text[i]>'9')return -2;amount=amount*10+text[i]-'0';if(amount>9999)return -2;}return amount;
}
static bool CommitSetupResources(int window){
 int amount=SetupResourceAmount(window);if(amount==-2){SETUP_API(int(WINAPI*)(HWND,LPCSTR,LPCSTR,UINT),"USER32.dll","MessageBoxA")((HWND)window,"Enter starting resources from 0 to 9999 (up to four digits).","Starting resources",MB_OK|MB_ICONINFORMATION);return false;}
 if(amount>=0)for(int slot=0;slot<8;++slot)if(*(U8*)(0x6127c5+slot*42))*(U16*)(0x6127c8+slot*42)=(U16)amount;return true;
}
// Duration is a launch setting, independent of authored map files. Zero is unlimited.
static int SetupDurationSeconds(int window){
 if(setupWindow!=window)return 0;
 if(TeamSend()(TeamItem()(window,507),BM_GETCHECK,0,0)!=BST_UNCHECKED)return 0;
 char text[16]={};TeamSend()(TeamItem()(window,508),WM_GETTEXT,16,(int)text);if(!text[0])return -2;
 int minutes=0;for(int i=0;text[i];++i){if(text[i]<'0'||text[i]>'9')return -2;minutes=minutes*10+text[i]-'0';if(minutes>180)return -2;}
 return minutes>=1?minutes*60:-2;
}
static bool ValidateSetupDuration(int window){
 if(!LastStandSelected(window)||SetupDurationSeconds(window)!=-2)return true;
 SETUP_API(int(WINAPI*)(HWND,LPCSTR,LPCSTR,UINT),"USER32.dll","MessageBoxA")((HWND)window,"Enter 1-180 minutes or select Unlimited.","Map duration",MB_OK|MB_ICONINFORMATION);return false;
}
static void CommitSetupName(int window){if(setupWindow!=window)return;char name[52];name[0]=0;TeamSend()(TeamItem()(window,503),WM_GETTEXT,52,(int)name);if(!name[0])CommunityCopy(name,"Player",52);CommunityCopy((char*)0x612510,name,52);CommunityCopy((char*)0x612569,name,52);Native(0x4788f0,0x4b1ad8,0x612510);}
extern "C" int __stdcall SetupWizardEntry(int){
 *(U32*)0x612550=1;*(U32*)0x61254c=1;
 Native(0x478970,0x4b1ad8,0x612510,52,0x4b1a98);
 if(!*(char*)0x612510)CommunityCopy((char*)0x612510,"Player",52);
 Native(0x48635c);return 1;
}
static void SetupInitialize(int window){
 // Reset the filter before filling Map type; a previous Last Stand choice
 // must not become the displayed selection when this screen opens again.
 for(int i=0;i<7;++i)*(U8*)(0x612afc+i)=(U8)(i==2);
 setupWindow=window;setupOriginal=false;setupPreviewIndex=-2;for(int i=0;i<1024;++i)setupControlHeight[i]=0;
 typedef HBRUSH(WINAPI*BrushFn)(COLORREF);
 setupBrush=SETUP_API(BrushFn,"GDI32.dll","CreateSolidBrush")(RGB(45,39,31));setupInputBrush=SETUP_API(BrushFn,"GDI32.dll","CreateSolidBrush")(RGB(22,21,16));
 typedef HFONT(WINAPI*FontFn)(int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,LPCSTR);
 setupFont=SETUP_API(FontFn,"GDI32.dll","CreateFontA")(-16,0,0,0,400,0,0,0,0,0,0,0,0,"Segoe UI");
 MONITORINFO monitor={};monitor.cbSize=sizeof(monitor);HMONITOR screen=SETUP_API(HMONITOR(WINAPI*)(HWND,DWORD),"USER32.dll","MonitorFromWindow")((HWND)*(U32*)0x4c2c20,MONITOR_DEFAULTTONEAREST);
 RECT work={0,0,SETUP_API(int(WINAPI*)(int),"USER32.dll","GetSystemMetrics")(0),SETUP_API(int(WINAPI*)(int),"USER32.dll","GetSystemMetrics")(1)};
 if(SETUP_API(BOOL(WINAPI*)(HMONITOR,LPMONITORINFO),"USER32.dll","GetMonitorInfoA")(screen,&monitor))work=monitor.rcWork;
 int sw=work.right-work.left,sh=work.bottom-work.top;setupWidth=sw-60<1440?sw-60:1440;setupHeight=sh-80<920?sh-80:920;
 RECT outer={0,0,setupWidth,setupHeight};U32 style=SETUP_API(LONG(WINAPI*)(HWND,int),"USER32.dll","GetWindowLongA")((HWND)window,GWL_STYLE);
 style=(style&~(WS_CAPTION|WS_SYSMENU|WS_THICKFRAME|DS_MODALFRAME))|WS_CLIPCHILDREN;SETUP_API(LONG(WINAPI*)(HWND,int,LONG),"USER32.dll","SetWindowLongA")((HWND)window,GWL_STYLE,style);
 SETUP_API(BOOL(WINAPI*)(LPRECT,DWORD,BOOL,DWORD),"USER32.dll","AdjustWindowRectEx")(&outer,style,FALSE,0);
 // Opaque redirected window prevents the DirectDraw menu from showing through.
 LONG extended=SETUP_API(LONG(WINAPI*)(HWND,int),"USER32.dll","GetWindowLongA")((HWND)window,GWL_EXSTYLE);
 SETUP_API(LONG(WINAPI*)(HWND,int,LONG),"USER32.dll","SetWindowLongA")((HWND)window,GWL_EXSTYLE,extended|WS_EX_LAYERED);
 SETUP_API(BOOL(WINAPI*)(HWND,COLORREF,BYTE,DWORD),"USER32.dll","SetLayeredWindowAttributes")((HWND)window,0,255,LWA_ALPHA);
 SETUP_API(BOOL(WINAPI*)(HWND,HWND,int,int,int,int,UINT),"USER32.dll","SetWindowPos")((HWND)window,0,work.left+(sw-(outer.right-outer.left))/2,work.top+(sh-(outer.bottom-outer.top))/2,outer.right-outer.left,outer.bottom-outer.top,0x14);
 SetupControl(window,"BUTTON","Community Maps",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW|WS_TABSTOP,501);SetupControl(window,"BUTTON","Original game maps",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW|WS_TABSTOP,502);
 SetupControl(window,"BUTTON","Map generator",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW|WS_TABSTOP,532);
 SetupControl(window,"STATIC","Player name",WS_CHILD|WS_VISIBLE,504);SetupControl(window,"EDIT",(char*)0x612510,WS_CHILD|WS_VISIBLE|WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,503);TeamSend()(TeamItem()(window,503),EM_SETLIMITTEXT,51,0);
 SetupControl(window,"STATIC","Select map:",WS_CHILD|WS_VISIBLE,531);
 SetupControl(window,"BUTTON","...",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW|WS_TABSTOP,533);
 SetupControl(window,"STATIC","Map type",WS_CHILD|WS_VISIBLE,530);SetupControl(window,"COMBOBOX","",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,529);SetupTypeMenu(window);
 SetupControl(window,"STATIC","Goal",WS_CHILD|WS_VISIBLE,513);SetupControl(window,"COMBOBOX","",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,512);TeamSend()(TeamItem()(window,512),CB_ADDSTRING,0,(int)"Annihilation");TeamSend()(TeamItem()(window,512),CB_ADDSTRING,0,(int)"Assassinate");TeamSend()(TeamItem()(window,512),CB_SETCURSEL,0,0);
 SetupControl(window,"STATIC","Number of teams",WS_CHILD|WS_VISIBLE,511);SetupControl(window,"COMBOBOX","",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,510);for(int i=0;i<4;++i)TeamSend()(TeamItem()(window,510),CB_ADDSTRING,0,(int)(i==0?"None":i==1?"2":i==2?"3":"4"));TeamSend()(TeamItem()(window,510),CB_SETCURSEL,0,0);
 SetupControl(window,"STATIC","Starting resources (all players)",WS_CHILD|WS_VISIBLE,506);SetupControl(window,"EDIT","5000",WS_CHILD|WS_VISIBLE|WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL|ES_NUMBER,505);TeamSend()(TeamItem()(window,505),EM_SETLIMITTEXT,4,0);
 SetupControl(window,"STATIC","Map duration (minutes)",WS_CHILD|WS_VISIBLE,509);SetupControl(window,"BUTTON","Unlimited",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_AUTOCHECKBOX,507);TeamSend()(TeamItem()(window,507),BM_SETCHECK,BST_UNCHECKED,0);
 SetupControl(window,"EDIT","35",WS_CHILD|WS_VISIBLE|WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL|ES_NUMBER,508);TeamSend()(TeamItem()(window,508),EM_SETLIMITTEXT,3,0);
 for(int id=200;id<=1013;++id){int c=TeamItem()(window,id);if(c)TeamSend()(c,WM_SETFONT,(U32)setupFont,1);}
 for(int i=0;i<2;++i){int c=TeamItem()(window,i?2:8);U32 buttonStyle=SETUP_API(LONG(WINAPI*)(HWND,int),"USER32.dll","GetWindowLongA")((HWND)c,GWL_STYLE);SETUP_API(LONG(WINAPI*)(HWND,int,LONG),"USER32.dll","SetWindowLongA")((HWND)c,GWL_STYLE,(buttonStyle&~15)|BS_OWNERDRAW);TeamSend()(c,WM_SETFONT,(U32)setupFont,1);}
 TeamSend()(TeamItem()(window,1013),WM_SETTEXT,0,(int)"Map types");TeamSend()(TeamItem()(window,1011),WM_SETTEXT,0,(int)"Player");TeamSend()(TeamItem()(window,1012),WM_SETTEXT,0,(int)"Race");TeamSend()(TeamItem()(window,2),WM_SETTEXT,0,(int)"Cancel");TeamSend()(TeamItem()(window,8),WM_SETTEXT,0,(int)"Play");SetupLayout(window);SetupInvalidate(window);
 // The desktop setup is the active interface for every display mode.


}
static void SetupText(HDC dc,int x,int y,int w,int h,const char*text,UINT format){RECT r={SX(x),SY(y),SX(x+w),SY(y+h)};SETUP_API(int(WINAPI*)(HDC,LPCSTR,int,LPRECT,UINT),"USER32.dll","DrawTextA")(dc,text,-1,&r,format);}
static void SetupDrawStartMarkers(HDC dc){
 if(!setupPreviewValid)return;
 typedef HGDIOBJ(WINAPI*SelectFn)(HDC,HGDIOBJ);typedef HGDIOBJ(WINAPI*DeleteFn)(HGDIOBJ);typedef HBRUSH(WINAPI*BrushFn)(COLORREF);typedef HPEN(WINAPI*PenFn)(int,int,COLORREF);typedef int(WINAPI*ColorFn)(HDC,COLORREF);typedef int(WINAPI*ModeFn)(HDC,int);typedef int(WINAPI*DrawTextFn)(HDC,LPCSTR,int,LPRECT,UINT);
 SelectFn select=SETUP_API(SelectFn,"GDI32.dll","SelectObject");DeleteFn erase=SETUP_API(DeleteFn,"GDI32.dll","DeleteObject");HBRUSH fill=SETUP_API(BrushFn,"GDI32.dll","CreateSolidBrush")(RGB(12,12,10));HPEN edge=SETUP_API(PenFn,"GDI32.dll","CreatePen")(PS_SOLID,1,RGB(238,220,164));HGDIOBJ oldBrush=select(dc,fill),oldPen=select(dc,edge),oldFont=select(dc,setupFont);SETUP_API(ModeFn,"GDI32.dll","SetBkMode")(dc,TRANSPARENT);SETUP_API(ColorFn,"GDI32.dll","SetTextColor")(dc,RGB(255,248,218));
 for(int i=0;i<setupStarts.count;++i){int cx=SX(625)+((setupStarts.x[i]*2+1)*SX(415))/(192*2),cy=SY(160)+((setupStarts.y[i]*2+1)*SY(415))/(192*2),rx=SX(9),ry=SY(9);SETUP_API(BOOL(WINAPI*)(HDC,int,int,int,int),"GDI32.dll","Ellipse")(dc,cx-rx,cy-ry,cx+rx+1,cy+ry+1);char number[2]={(char)(setupNumbers[i]>0&&setupNumbers[i]<=8?'0'+setupNumbers[i]:'?'),0};RECT label={cx-rx,cy-ry,cx+rx+1,cy+ry+1};SETUP_API(DrawTextFn,"USER32.dll","DrawTextA")(dc,number,-1,&label,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}
 select(dc,oldFont);select(dc,oldBrush);select(dc,oldPen);erase(fill);erase(edge);
}
static bool SetupStartClick(int window,unsigned message,int screenX,int screenY){
 if(!setupPreviewValid||screenX<SX(625)||screenX>=SX(1040)||screenY<SY(160)||screenY>=SY(575))return false;int hit=-1;long long best=0x7fffffffffffffffLL;
 for(int i=0;i<setupStarts.count;++i){int cx=SX(625)+((setupStarts.x[i]*2+1)*SX(415))/(192*2),cy=SY(160)+((setupStarts.y[i]*2+1)*SY(415))/(192*2);long long dx=screenX-cx,dy=screenY-cy,d=dx*dx+dy*dy;if(d<=((long long)SX(11)*SX(11))&&d<best){best=d;hit=i;}}
 if(hit<0)return false;bool decrease=message==WM_RBUTTONDOWN;int previous=0,next=9,first=9,last=0;for(int j=0;j<setupStarts.count;++j){int n=setupStarts.owner[j];if(n<1||n>8)continue;if(n<first)first=n;if(n>last)last=n;if(n<setupNumbers[hit]&&n>previous)previous=n;if(n>setupNumbers[hit]&&n<next)next=n;}setupNumbers[hit]=decrease?(previous?previous:last):(next==9?first:next);SetupInvalidate(window);return true;
}
static int SetupReloadCommunity(int window,U32 catalog,int wanted){
 if(!catalog)return 0;int incoming=*(int*)catalog,oldCount=*(int*)0x612af8;U8*old=*(U8**)0x612760;if(incoming<0||incoming>4096||oldCount<0||oldCount>100000||(!old&&oldCount))return 0;
 int keep=0;for(int i=0;i<oldCount;++i)if(old[i*294]!='@')++keep;U8*next=(U8*)Native(0x41056c,(keep+incoming+1)*294);if(!next)return 0;int at=0;
 for(int i=0;i<oldCount;++i)if(old[i*294]!='@'){for(int k=0;k<294;++k)next[at*294+k]=old[i*294+k];++at;}
 CommunityEntry*entries=(CommunityEntry*)(catalog+4);for(int i=0;i<incoming;++i)for(int k=0;k<294;++k)next[(keep+i)*294+k]=(U8)entries[i].record[k];
 TeamSend()(TeamItem()(window,300),CB_RESETCONTENT,0,0);CommunityCatalog=catalog;*(U8**)0x612760=next;*(int*)0x612af8=keep+incoming;if(old)Native(0x49a486,(int)old);setupPreviewIndex=-2;setupPreviewValid=false;
 if(wanted>=0&&wanted<incoming){setupOriginal=false;int category=(*(unsigned(__stdcall**)(const char*,const char*,int,const char*))0x620298)("General","CommunityType",0,entries[wanted].scenario);int type=category==1?3:category==2?4:2;for(int i=0;i<7;++i){*(U8*)(0x612afc+i)=i==type;TeamSend()(TeamItem()(window,200+i),BM_SETCHECK,i==type,0);}SetupTypeMenu(window);}
 RefreshCountedMaps(window);int combo=TeamItem()(window,300),count=TeamSend()(combo,CB_GETCOUNT,0,0),selection=-1;for(int i=0;i<count;++i)if(TeamSend()(combo,CB_GETITEMDATA,i,0)==keep+wanted&&wanted>=0)selection=i;
 if(selection>=0){TeamSend()(combo,CB_SETCURSEL,selection,0);TeamSend()(window,WM_COMMAND,MAKEWPARAM(300,CBN_SELCHANGE),combo);}else SetupSelectDefaultMap(window);SetupPreview(window);SetupLayout(window);SetupInvalidate(window);return 1;
}
static bool SetupMessage(int window,unsigned message,unsigned wParam,int lParam,int&result){
 if(window!=setupWindow||*(U32*)0x612550!=1)return false;
 if(message==0x8141){SetupBeginGeneratorCursor(window);result=1;return true;}
 if(message==0x8142){SetupEndGeneratorCursor(window);result=1;return true;}
 if(message==0x8140){result=SetupReloadCommunity(window,wParam,lParam);return true;}
 if(message==WM_COMMAND&&(wParam&65535)==534){if(HIWORD(wParam)==BN_CLICKED)RacePresetOpen(window);result=1;return true;}
 if(message==WM_COMMAND&&(wParam&65535)==533){*(U32*)0x652030=(U32)window;result=1;return true;}
 if(message==WM_COMMAND&&(wParam&65535)==532){*(U32*)0x652028=(U32)window;result=1;return true;}
 if(message==WM_ERASEBKGND){result=1;return true;}
 // Suppress only the OS cursor; the game paints its own cursor on the canvas.
 if(message==0x8133){HCURSOR previous=SETUP_API(HCURSOR(WINAPI*)(HCURSOR),"USER32.dll","SetCursor")(wParam==2?(HCURSOR)lParam:0);result=(int)previous;return true;}
 if(message==0x8132){HWND owner=(HWND)*(U32*)0x4c2c20;bool enabled=SETUP_API(BOOL(WINAPI*)(HWND),"USER32.dll","IsWindowEnabled")(owner)!=FALSE;if(wParam==1){SETUP_API(BOOL(WINAPI*)(HWND,BOOL),"USER32.dll","EnableWindow")(owner,TRUE);SETUP_API(HWND(WINAPI*)(HWND),"USER32.dll","SetActiveWindow")(owner);SETUP_API(HWND(WINAPI*)(HWND),"USER32.dll","SetFocus")(owner);}else if(wParam==2&&!lParam)SETUP_API(BOOL(WINAPI*)(HWND,BOOL),"USER32.dll","EnableWindow")(owner,FALSE);result=enabled?1:0;return true;}
 if(message==WM_LBUTTONDOWN||message==WM_LBUTTONDBLCLK||message==WM_RBUTTONDOWN){if(SetupStartClick(window,message,(short)LOWORD(lParam),(short)HIWORD(lParam))){result=1;return true;}}
 if(message==0x8134){SetupPreview(window);for(int i=setupStarts.count-1;i>=0;--i)if(!*(U8*)(0x6127c5+(setupStarts.owner[i]-1)*42)){for(int j=i;j+1<setupStarts.count;++j){setupStarts.x[j]=setupStarts.x[j+1];setupStarts.y[j]=setupStarts.y[j+1];setupStarts.owner[j]=setupStarts.owner[j+1];}--setupStarts.count;}result=setupPreviewValid?(int)&setupStarts:0;return true;}
 if(message==0x8138){result=TeamPresetAllowed(window)?TeamSupportedCount():0;return true;}
 if(message==0x8137){result=wParam==1?(ConvoySelected(window)?2:LastStandSelected(window)?1:0):(LastStandSelected(window)?SetupDurationSeconds(window):0);return true;}
 if(message==0x8136){result=SetupResourceAmount(window);return true;}
 if(message==0x8135){SetupPreview(window);result=lParam?SetupApplyNumbers((const int*)lParam):0;return true;}
 if(message==0x8131){SetupPreview(window);result=setupPreviewValid?(int)setupPixels:0;return true;}
 if(message==0x8130){result=1;return true;} // Retired enhanced setup route.

 if(message==WM_COMMAND&&(wParam&65535)==529){
  int combo=TeamItem()(window,529),notification=wParam>>16;
  // Confirm mouse choices after the list has its final selection; closed-list
  // keyboard changes still apply immediately. Other notifications stay local.
  if(notification==CBN_SELENDOK||(notification==CBN_SELCHANGE&&!TeamSend()(combo,CB_GETDROPPEDSTATE,0,0))){
   int row=TeamSend()(combo,CB_GETCURSEL,0,0),type=row<0?-1:TeamSend()(combo,CB_GETITEMDATA,row,0);bool changed=false;
   if(type>=0&&type<7){for(int i=0;i<7;++i)if((*(U8*)(0x612afc+i)!=0)!=(i==type))changed=true;
    if(changed){setupPreviewIndex=-2;for(int i=0;i<7;++i){*(U8*)(0x612afc+i)=i==type;TeamSend()(TeamItem()(window,200+i),BM_SETCHECK,i==type,0);}
     Native(0x48807c,window);Native(0x487d1c,window,1);SetupSelectDefaultMap(window);SetupPreview(window);SetupLayout(window);SetupInvalidate(window);
    }
   }
  }
  result=1;return true;
 }

 if(message==WM_COMMAND&&(wParam&65535)>=501&&(wParam&65535)<=502){
  bool original=(wParam&65535)==502;if(original!=setupOriginal){setupOriginal=original;TeamSend()(TeamItem()(window,203),WM_SETTEXT,0,(int)(original?"Seven vs. Computer":"Convoy"));TeamSend()(TeamItem()(window,204),WM_SETTEXT,0,(int)(original?"Battle Royal":"Last Stand"));setupPreviewIndex=-2;for(int i=0;i<7;++i){*(U8*)(0x612afc+i)=i==(original?0:2);TeamSend()(TeamItem()(window,200+i),BM_SETCHECK,i==(original?0:2),0);}SetupTypeMenu(window);RefreshCountedMaps(window);*(U32*)0x61254c=1;setupPreviewValid=false;for(int i=0;i<293;++i)teamMap[i]=0;TeamSend()(TeamItem()(window,1000),WM_SETTEXT,0,(int)"Choose a map to configure its players.");(*(TeamEnableFn*)0x6203b0)(TeamItem()(window,8),0);for(int i=0;i<8;++i){(*(TeamEnableFn*)0x6203b0)(TeamItem()(window,400+i),0);(*(TeamEnableFn*)0x6203b0)(TeamItem()(window,410+i),0);(*(TeamEnableFn*)0x6203b0)(TeamItem()(window,480+i),0);}SetupLayout(window);SetupInvalidate(window);SetupSelectDefaultMap(window);}result=1;return true;
 }
 if(message==WM_COMMAND&&(wParam&65535)==507){SetupLayout(window);SetupInvalidate(window);result=1;return true;}
 if(message==WM_TIMER||message==WM_COMMAND)SetupPreview(window);
 if(message==WM_CTLCOLORDLG||message==WM_CTLCOLORSTATIC||message==WM_CTLCOLOREDIT||message==WM_CTLCOLORLISTBOX||message==WM_CTLCOLORBTN){
  bool input=message==WM_CTLCOLOREDIT||message==WM_CTLCOLORLISTBOX;HDC dc=(HDC)wParam;
  SETUP_API(COLORREF(WINAPI*)(HDC,COLORREF),"GDI32.dll","SetTextColor")(dc,RGB(184,190,145));SETUP_API(COLORREF(WINAPI*)(HDC,COLORREF),"GDI32.dll","SetBkColor")(dc,input?RGB(22,21,16):RGB(45,39,31));result=(int)(input?setupInputBrush:setupBrush);return true;
 }
 if(message==WM_MEASUREITEM){MEASUREITEMSTRUCT*d=(MEASUREITEMSTRUCT*)lParam;if(d&&d->CtlID>=520&&d->CtlID<528){d->itemHeight=18;result=1;return true;}}
 if(message==WM_DRAWITEM){DRAWITEMSTRUCT*d=(DRAWITEMSTRUCT*)lParam;if(d&&d->CtlID>=520&&d->CtlID<528){
 HBRUSH back=SETUP_API(HBRUSH(WINAPI*)(COLORREF),"GDI32.dll","CreateSolidBrush")((d->itemState&ODS_SELECTED)?RGB(74,67,48):RGB(22,21,16));SETUP_API(int(WINAPI*)(HDC,const RECT*,HBRUSH),"USER32.dll","FillRect")(d->hDC,&d->rcItem,back);SETUP_API(BOOL(WINAPI*)(HGDIOBJ),"GDI32.dll","DeleteObject")(back);
 int n=(int)d->itemID;if(n>=0&&n<8){U32 rgb=colourRGB[n];HBRUSH brush=SETUP_API(HBRUSH(WINAPI*)(COLORREF),"GDI32.dll","CreateSolidBrush")(RGB(rgb>>16,(rgb>>8)&255,rgb&255));RECT swatch=d->rcItem;swatch.left+=3;swatch.top+=3;swatch.right=swatch.left+16;swatch.bottom-=3;SETUP_API(int(WINAPI*)(HDC,const RECT*,HBRUSH),"USER32.dll","FillRect")(d->hDC,&swatch,brush);SETUP_API(BOOL(WINAPI*)(HGDIOBJ),"GDI32.dll","DeleteObject")(brush);RECT text=d->rcItem;text.left+=24;SETUP_API(COLORREF(WINAPI*)(HDC,COLORREF),"GDI32.dll","SetTextColor")(d->hDC,RGB(219,222,173));SETUP_API(int(WINAPI*)(HDC,int),"GDI32.dll","SetBkMode")(d->hDC,TRANSPARENT);SETUP_API(int(WINAPI*)(HDC,LPCSTR,int,LPRECT,UINT),"USER32.dll","DrawTextA")(d->hDC,colourNames[n],-1,&text,DT_LEFT|DT_VCENTER|DT_SINGLELINE);}
 result=1;return true;}}
 if(message==WM_DRAWITEM){DRAWITEMSTRUCT*d=(DRAWITEMSTRUCT*)lParam;if(d&&(d->CtlID==501||d->CtlID==502||d->CtlID==532||d->CtlID==533||d->CtlID==534||d->CtlID==8||d->CtlID==2)){
  SETUP_API(int(WINAPI*)(HDC,const RECT*,HBRUSH),"USER32.dll","FillRect")(d->hDC,&d->rcItem,setupBrush);
  bool tab=d->CtlID==501||d->CtlID==502;bool active=tab?((d->CtlID==502)==setupOriginal):!(d->itemState&ODS_DISABLED);SETUP_API(COLORREF(WINAPI*)(HDC,COLORREF),"GDI32.dll","SetTextColor")(d->hDC,active?RGB(219,222,173):RGB(158,165,122));SETUP_API(int(WINAPI*)(HDC,int),"GDI32.dll","SetBkMode")(d->hDC,TRANSPARENT);RECT rect=d->rcItem;
  SETUP_API(int(WINAPI*)(HDC,LPCSTR,int,LPRECT,UINT),"USER32.dll","DrawTextA")(d->hDC,d->CtlID==501?"Community Maps":d->CtlID==502?"Original game maps":d->CtlID==532?"Map generator":d->CtlID==533?"...":d->CtlID==534?"Preset":d->CtlID==8?"Play":"Cancel",-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  if(active||!tab)SETUP_API(BOOL(WINAPI*)(HDC,LPRECT,UINT,UINT),"USER32.dll","DrawEdge")(d->hDC,&rect,(d->itemState&ODS_SELECTED)?EDGE_SUNKEN:EDGE_RAISED,tab?BF_BOTTOM:BF_RECT);result=1;return true;
 }}
 if(message==WM_PAINT||message==WM_PRINTCLIENT){PAINTSTRUCT paint;HDC output=message==WM_PRINTCLIENT?(HDC)wParam:SETUP_API(HDC(WINAPI*)(HWND,LPPAINTSTRUCT),"USER32.dll","BeginPaint")((HWND)window,&paint);
  // Compose the whole parent surface before presenting it. Background clearing
  // and its text must never be visible as separate frames.
  HDC dc=output,buffer=SETUP_API(HDC(WINAPI*)(HDC),"GDI32.dll","CreateCompatibleDC")(output);HBITMAP bitmap=buffer?SETUP_API(HBITMAP(WINAPI*)(HDC,int,int),"GDI32.dll","CreateCompatibleBitmap")(output,setupWidth,setupHeight):0;HGDIOBJ oldBitmap=0;
  if(bitmap){oldBitmap=SETUP_API(HGDIOBJ(WINAPI*)(HDC,HGDIOBJ),"GDI32.dll","SelectObject")(buffer,bitmap);dc=buffer;}
  RECT client={0,0,setupWidth,setupHeight};SETUP_API(int(WINAPI*)(HDC,const RECT*,HBRUSH),"USER32.dll","FillRect")(dc,&client,setupBrush);
  SETUP_API(HGDIOBJ(WINAPI*)(HDC,HGDIOBJ),"GDI32.dll","SelectObject")(dc,setupFont);SETUP_API(COLORREF(WINAPI*)(HDC,COLORREF),"GDI32.dll","SetTextColor")(dc,RGB(184,190,145));SETUP_API(int(WINAPI*)(HDC,int),"GDI32.dll","SetBkMode")(dc,TRANSPARENT);
  // Map type is now a single dropdown, without the old checkbox group.
  RECT border={SX(606),SY(90),SX(1060),SY(650)};SETUP_API(BOOL(WINAPI*)(HDC,LPRECT,UINT,UINT),"USER32.dll","DrawEdge")(dc,&border,EDGE_SUNKEN,BF_RECT);SetupText(dc,625,110,415,30,"Map preview",DT_CENTER);
  if(setupPreviewValid){BITMAPINFO info={};info.bmiHeader.biSize=40;info.bmiHeader.biWidth=192;info.bmiHeader.biHeight=-192;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
   SETUP_API(int(WINAPI*)(HDC,int,int,int,int,int,int,int,int,const void*,const BITMAPINFO*,UINT,DWORD),"GDI32.dll","StretchDIBits")(dc,SX(625),SY(160),SX(415),SY(415),0,0,192,192,setupPixels,&info,DIB_RGB_COLORS,SRCCOPY);SetupDrawStartMarkers(dc);
  }else SetupText(dc,635,300,395,90,"Select a map to see its terrain and starting positions.",DT_CENTER|DT_WORDBREAK);
  SetupText(dc,628,600,410,50,"Gold markers: player starts\nGreen: woods    Cyan: crystals",DT_CENTER|DT_WORDBREAK);
  if(bitmap){SETUP_API(BOOL(WINAPI*)(HDC,int,int,int,int,HDC,int,int,DWORD),"GDI32.dll","BitBlt")(output,0,0,setupWidth,setupHeight,buffer,0,0,SRCCOPY);SETUP_API(HGDIOBJ(WINAPI*)(HDC,HGDIOBJ),"GDI32.dll","SelectObject")(buffer,oldBitmap);SETUP_API(BOOL(WINAPI*)(HGDIOBJ),"GDI32.dll","DeleteObject")(bitmap);}if(buffer)SETUP_API(BOOL(WINAPI*)(HDC),"GDI32.dll","DeleteDC")(buffer);
  if(message==WM_PAINT)SETUP_API(BOOL(WINAPI*)(HWND,const PAINTSTRUCT*),"USER32.dll","EndPaint")((HWND)window,&paint);result=1;return true;
 }
 if(message==WM_DESTROY){SetupRestoreGeneratorCursor();setupWindow=0;SETUP_API(BOOL(WINAPI*)(HGDIOBJ),"GDI32.dll","DeleteObject")(setupBrush);SETUP_API(BOOL(WINAPI*)(HGDIOBJ),"GDI32.dll","DeleteObject")(setupInputBrush);SETUP_API(BOOL(WINAPI*)(HGDIOBJ),"GDI32.dll","DeleteObject")(setupFont);setupBrush=setupInputBrush=0;setupFont=0;}
 return false;
}


