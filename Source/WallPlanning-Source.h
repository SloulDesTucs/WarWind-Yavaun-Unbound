// Wall and road plans are UI/queue state only: no Thing, collision, HP or resource charge.
// Each front segment is handed to the unchanged native wall construction action.
struct WallPlan {int actor,owner,type,command,head,count,issued;U32 retry;U16 tiles[192];};
static WallPlan wallPlans[255];
struct WallTrace {U32 frame,reason,actor,action,caller,head,count,issued,task,tile;};
extern "C" {struct WallTraceBuffer {U32 magic,count;WallTrace rows[128];} WallPlanLog={0x474c5057,0};}
static U32 wallOrderCaller;
static void WallTraceEvent(int reason,int actor,int action=0){
 WallTrace&r=WallPlanLog.rows[WallPlanLog.count++%128];r=WallTrace{};r.frame=*(U32*)0x542530;r.reason=reason;r.actor=actor;r.action=action;r.caller=wallOrderCaller;
 if(actor>0&&actor<2048){int e=Word(Thing(actor),2);if(e>0&&e<255){WallPlan&j=wallPlans[e];r.head=j.head;r.count=j.count;r.issued=j.issued;r.task=Unit(actor)[21];if(j.head>=0&&j.head<j.count)r.tile=j.tiles[j.head];}}
}
struct WallDrag {int actor,command,count,axis;Point start,end;U16 tiles[192];};
static WallDrag wallDrag;
static int WallLine(Point a,Point b,U16*out){
 int x=a.x,y=a.y,dx=Abs(b.x-a.x),dy=-Abs(b.y-a.y),sx=a.x<b.x?1:-1,sy=a.y<b.y?1:-1,err=dx+dy,n=0;
 if(!Inside(a)||!Inside(b))return 0;
 for(;;){if(n==192)return 0;out[n++]=(U16)(y*192+x);if(x==b.x&&y==b.y)return n;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
}
static bool WallLineCommand(int command){return command>=0x4b&&command<=0x4e;}
static bool WallRoad(int command){return command==0x4d||command==0x4e;}
// Road drags retain visited corners; walls remain one direct line.
static bool RoadDragStep(Point p){
 int tile=p.y*192+p.x;
 for(int i=0;i<wallDrag.count;++i)if(wallDrag.tiles[i]==tile){wallDrag.count=i+1;wallDrag.end=p;return true;}
 if(wallDrag.count>=192)return false;
 wallDrag.tiles[wallDrag.count++]=(U16)tile;wallDrag.end=p;return true;
}
static void WallDragUpdate(Point p){
 if(!Inside(p))return;
 if(!WallRoad(wallDrag.command)){wallDrag.end=p;wallDrag.count=WallLine(wallDrag.start,p,wallDrag.tiles);return;}
 Point at=wallDrag.end;int dx=Abs(p.x-at.x),dy=Abs(p.y-at.y);
 int first=dx>dy?1:dy>dx?2:wallDrag.axis?wallDrag.axis:1;
 for(int pass=0;pass<2;++pass){int axis=pass?3-first:first;
  while(axis==1?at.x!=p.x:at.y!=p.y){if(axis==1)at.x+=(p.x>at.x?1:-1);else at.y+=(p.y>at.y?1:-1);if(!RoadDragStep(at))return;wallDrag.axis=axis;}
 }
}
static int WallPriceTable(int command){switch(command){case 0x4b:return 0x4b62b0;case 0x4c:return 0x4b62ba;case 0x4d:return 0x4b62c4;case 0x4e:return 0x4b62ce;}return 0;}
static bool WallMission(){return Eligible()&&*(U32*)0x4b25a4==0x41fd58&&!*(U16*)0x4b2648&&!*(U16*)0x4b26ca&&!*(U32*)0x652000;}
static bool WallMouse(Point*out){
 int x=*(short*)0x4c2c25,y=*(short*)0x4c2c27;bool wide=*(U32*)0x65c000==0x57494445;
 if(x<0||y<0||x>=(wide?1424:518)||y>=(wide?736:453))return false;
 out->x=(short)(x/24+*(U8*)0x5440e5);out->y=(short)(y/24+*(U8*)0x5440e4);return Inside(*out);
}
static bool WallBuilder(int id){
 if(id<=0||id>=2048)return false;U8*t=Thing(id);int ext=Word(t,2);
 bool special=t[1]==2&&(t[0]==32||t[0]==57)&&ext>0&&ext<255&&Word(Unit(id),0)==id&&Word(Unit(id),16)>0;
 return (Worker(id)||special)&&t[24]>=1&&t[24]<=8&&t[24]==*(U8*)0x4b342c&&!(Flags(t)&0x200020u);
}
static WallPlan* WallJob(int id){if(!WallBuilder(id))return 0;return &wallPlans[Word(Thing(id),2)];}
static void WallPlansReset(){memset(wallPlans,0,sizeof(wallPlans));wallDrag=WallDrag{};}
static void WallNewOrder(int id,int action=0,int tile=-1){if(id>0&&id<2048){int ext=Word(Thing(id),2);if(ext<255&&wallPlans[ext].actor==id){WallPlan&j=wallPlans[ext];
 // A delayed native acknowledgement of this very segment is not a replacement.
 if(j.issued&&j.head<j.count&&action==j.command&&tile==j.tiles[j.head])return;
 WallTraceEvent(5,id,(action&65535)|(tile<0?0:tile<<16));j=WallPlan{};}}}
// Native wall completion queues its own continuation. The explicit dragged
// plan owns continuation, so consume those deferred commands before execution.
static bool WallNativeContinuation(int id,int action){
 if(wallOrderCaller!=0x4893ea||id<=0||id>=2048)return false;
 return Eligible()&&WallBuilder(id)&&WallLineCommand(action);
}
static bool WallCanBuildLine(int id,int command){
 if(!WallBuilder(id))return false;
 if(command==0x4c)return ForcefieldCanBuild(id);
 if(WallRoad(command))return RoadOrderAllowed(id,command)&&!(Native(0x4508dc,Thing(id)[24],command==0x4e?9:10,Thing(id)[0])&~1u);
 return command==0x4b&&ConstructionActorAllowed(id,command);
}
static bool WallSelected(int id){int selected=*(U16*)0x4b2640;return selected==id||(selected==0x801&&(Flags(Thing(id))&1));}
static int WallChooseBuilder(Point p,int command=0x4b){int best=0,distance=0x7fffffff;for(int id=1;id<2048;++id)if(WallCanBuildLine(id,command)&&WallSelected(id)){int d=Distance(Pos(id),p);if(d<distance){distance=d;best=id;}}return best;}
static void WallLeavePlacement(){
 Native(0x41c6c0);*(U16*)0x4b60ec=0;*(U16*)0x4b60ee=1;Native(0x44c994);Native(0x44fed4);
 *(int*)0x4b33c4=0;*(int*)0x4b33cc=-1;
 if(*(int*)0x4b2748==1){*(int*)0x4b2748=0;Native(0x413ff8);Native(0x41403c);}
}
static bool WallCancelSelected(){bool cancelled=false;for(int e=1;e<255;++e){WallPlan&j=wallPlans[e];if(j.actor&&WallSelected(j.actor)){int id=j.actor;bool valid=WallBuilder(id);j=WallPlan{};if(valid)WallOrder(id,0x59,Pos(id));cancelled=true;}}return cancelled;}
static bool WallCommit(){
 WallPlan*j=WallJob(wallDrag.actor);if(!j||!wallDrag.count)return false;
 // A replacement line cancels this builder's old native order and waiting queue.
 int id=wallDrag.actor;WallOrder(id,0x59,Pos(id));*j=WallPlan{};j->actor=id;j->owner=Thing(id)[24];j->type=Thing(id)[0];j->command=wallDrag.command;j->count=wallDrag.count;
 for(int i=0;i<j->count;++i)j->tiles[i]=wallDrag.tiles[i];WallTraceEvent(1,id);return true;
}
static int WallInput(int message,int key){
 if(TacticsInput(message,key))return 1;
 if(WallReplayPlayback())return 0;
 if((message==8||(message==0x1c&&!key))&&wallDrag.actor){wallDrag=WallDrag{};WallLeavePlacement();return 0;}
 if(!WallMission()){wallDrag=WallDrag{};return 0;}
 if(message==0x100&&key==27){bool drag=wallDrag.actor!=0;wallDrag=WallDrag{};bool queued=WallCancelSelected();if(drag||queued){WallLeavePlacement();return 1;}return 0;}
 // Right-click belongs to the native selection controls (deselect/stop). Keep
 // the planned wall line intact; Escape or a replacement build order cancels it.
 if(message==0x204||message==0x205)return 0;
 Point p;
 if(message==0x201||message==0x203){int command=*(U16*)0x4b60ec;if(!WallLineCommand(command)||*(U16*)0x4b60ee<5||!WallMouse(&p))return 0;
  int actor=WallChooseBuilder(p,command);if(!actor){if(WallChooseBuilder(p)){WallLeavePlacement();return 1;}return 0;}wallDrag=WallDrag{};wallDrag.actor=actor;wallDrag.command=command;wallDrag.start=wallDrag.end=p;wallDrag.count=WallLine(p,p,wallDrag.tiles);
  // The original wall tool also reacts to held-button polling. Leave that
  // placement mode now, not at release, or it queues real walls behind the plan.
  WallLeavePlacement();return 1;
 }
 if(message==0x200&&wallDrag.actor){if(WallMouse(&p))WallDragUpdate(p);return 0;}
 if(message==0x202&&wallDrag.actor){if(WallMouse(&p)){WallDragUpdate(p);WallCommit();}wallDrag=WallDrag{};WallLeavePlacement();return 1;}
 return 0;
}
static bool WallExists(int tile,int command=0x4b){int id=Native(0x423e58,5,tile%192,tile/192);return id>0&&id<2048&&Thing(id)[1]==5&&(WallRoad(command)?(Thing(id)[0]==3||Thing(id)[0]==4):(Thing(id)[0]==1||Thing(id)[0]==2));}
static bool WallTimer(int id){int n=*(int*)0x4b3ae4;if(n<0||n>750)return false;for(int i=1;i<=n;++i){U8*r=(U8*)(0x5425b8+i*9);if((Word(r,0)&2047)==id&&r[7]==0x1d)return true;}return false;}
static void WallPlansTick(U32 frame){
 if(WallReplayPlayback())return;
 for(int e=1;e<255;++e){WallPlan&j=wallPlans[e];int id=j.actor;if(!id)continue;
  if(!WallBuilder(id)||Word(Thing(id),2)!=e||Thing(id)[24]!=j.owner||Thing(id)[0]!=j.type){WallTraceEvent(6,id);j=WallPlan{};continue;}
  if(!WallCanBuildLine(id,j.command)){j=WallPlan{};continue;}
  if(j.issued&&WallTimer(id))continue;
  while(j.head<j.count&&WallExists(j.tiles[j.head],j.command)){WallTraceEvent(3,id);++j.head;j.issued=0;j.retry=0;}
  if(j.head==j.count){WallOrder(id,0x59,Pos(id));j=WallPlan{};continue;}
  if(j.issued&&Unit(id)[21]!=0&&Unit(id)[21]!=j.command&&Unit(id)[21]!=j.command+1){WallTraceEvent(4,id);j=WallPlan{};continue;}
  if(j.issued&&Unit(id)[21]!=0)continue;
  if(j.retry&&frame>=j.retry&&frame-j.retry<64)continue;j.retry=frame;
  Point p={(short)(j.tiles[j.head]%192),(short)(j.tiles[j.head]/192)};
  // Native placement validation; never reserve resources for the rest of a line.
  Point at=Pos(id);
  // The native wall worker can step aside when standing on its own segment.
  if(WallRoad(j.command)?!Native(0x4249c8,0,p.x,p.y):((p.x!=at.x||p.y!=at.y)&&!Native(0x425568,-4,(int)&p,1))){++j.head;j.issued=0;continue;}
  int race=Native(0x42b3c0,id);if(race<0||race>3)continue;int cost=*(U16*)(WallPriceTable(j.command)+race*2);
  if(*(U32*)(0x544124+(j.owner-1)*257)<(U32)cost)continue;
  j.issued=1;WallTraceEvent(2,id,j.command);WallOrder(id,j.command,p);
 }
}
static void WallGhostTile(int tile,int command){
 if(WallExists(tile,command))return;int x=(tile%192-*(U8*)0x5440e5)*24,y=(tile/192-*(U8*)0x5440e4)*24;bool wide=*(U32*)0x65c000==0x57494445;
 if(x<0||y<0||x+24>(wide?1424:518)||y+24>(wide?736:453))return;
 if(*(U32*)(0x5425a0+8)+4>*(U32*)(0x5425a0+4))return;
 // Open, translucent-looking outline: the terrain stays visible inside it.
 InnProgressRect(x+2,y+5,20,1,11);InnProgressRect(x+2,y+19,20,1,11);InnProgressRect(x+2,y+5,1,15,11);InnProgressRect(x+21,y+5,1,15,11);
}
static void WallPlansDraw(){
 if(!WallMission())return;
 if(wallDrag.actor){Point p;if(!WallBuilder(wallDrag.actor)){wallDrag=WallDrag{};}else{if(WallMouse(&p))WallDragUpdate(p);for(int i=0;i<wallDrag.count;++i)WallGhostTile(wallDrag.tiles[i],wallDrag.command);}}
 for(int e=1;e<255;++e){WallPlan&j=wallPlans[e];if(!j.actor||!WallBuilder(j.actor))continue;for(int n=j.head;n<j.count;++n)WallGhostTile(j.tiles[n],j.command);}
}
// An optional WARSAV block, before the existing fixed mode trailers. The native
// save retains each worker's current construction timer; this stores only its
// remaining line. Restoring it must not charge for or restart that active timer.
struct WallPlanSave {U32 size,count,magic,version,check;WallPlan plans[255];};
static WallPlanSave wallSave;
static U32 WallSaveCheck(const WallPlanSave&r){U32 h=2166136261u;const U8*p=(const U8*)r.plans;for(unsigned i=0;i<sizeof(r.plans);++i)h=(h^p[i])*16777619u;return h^r.version^r.magic;}
static bool WallRestoreRecord(const WallPlanSave&r){
 if(r.size!=1||r.count!=sizeof(r)-8||r.magic!=0x4e4c5057||r.version!=1||r.check!=WallSaveCheck(r))return false;
 for(int e=0;e<255;++e){const WallPlan&j=r.plans[e];if(!j.actor)continue;
  if(!e||!WallBuilder(j.actor)||Word(Thing(j.actor),2)!=e||j.owner!=Thing(j.actor)[24]||j.type!=Thing(j.actor)[0]||!WallLineCommand(j.command)||j.count<1||j.count>192||j.head<0||j.head>j.count||(j.issued!=0&&j.issued!=1))return false;
  for(int n=0;n<j.count;++n)if(j.tiles[n]>=36864)return false;
 }
 for(int e=0;e<255;++e){wallPlans[e]=r.plans[e];wallPlans[e].retry=0;}return true;
}
#ifndef WALL_PLANNING_FIXTURE
static void WallPlansSave(){
 bool any=false;for(int e=1;e<255;++e)if(wallPlans[e].actor)any=true;if(!any)return;
 wallSave.size=1;wallSave.count=sizeof(wallSave)-8;wallSave.magic=0x4e4c5057;wallSave.version=1;for(int e=0;e<255;++e)wallSave.plans[e]=wallPlans[e];wallSave.check=WallSaveCheck(wallSave);
 HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b48e2,FILE_APPEND_DATA,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;DWORD done=0;SETUP_API(BOOL(WINAPI*)(HANDLE,LPCVOID,DWORD,LPDWORD,LPOVERLAPPED),"KERNEL32.dll","WriteFile")(h,&wallSave,sizeof(wallSave),&done,0);SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);
}
static void WallPlansRestore(){
 HANDLE h=SETUP_API(HANDLE(WINAPI*)(LPCSTR,DWORD,DWORD,LPSECURITY_ATTRIBUTES,DWORD,DWORD,HANDLE),"KERNEL32.dll","CreateFileA")((char*)0x4b49e6,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return;
 typedef BOOL(WINAPI*ReadFn)(HANDLE,LPVOID,DWORD,LPDWORD,LPOVERLAPPED);typedef DWORD(WINAPI*SeekFn)(HANDLE,LONG,PLONG,DWORD);ReadFn read=SETUP_API(ReadFn,"KERNEL32.dll","ReadFile");SeekFn seek=SETUP_API(SeekFn,"KERNEL32.dll","SetFilePointer");DWORD done=0;bool ok=seek(h,10,0,FILE_BEGIN)!=INVALID_SET_FILE_POINTER,found=false;
 for(int i=0;i<10000&&ok;++i){U32 header[2];ok=read(h,header,8,&done,0)&&done==8;if(!ok)break;
  if(i>=25&&header[0]==1&&header[1]==sizeof(wallSave)-8){wallSave.size=header[0];wallSave.count=header[1];ok=read(h,&wallSave.magic,header[1],&done,0)&&done==header[1];if(ok&&wallSave.magic==0x4e4c5057){found=true;break;}}
  else {ok=header[0]&&header[1]&&header[0]<1000000&&header[1]<1000000&&header[0]<=64000000/header[1];if(ok)ok=seek(h,header[0]*header[1],0,FILE_CURRENT)!=INVALID_SET_FILE_POINTER;}
 }
 SETUP_API(BOOL(WINAPI*)(HANDLE),"KERNEL32.dll","CloseHandle")(h);if(ok&&found)WallRestoreRecord(wallSave);
}
#endif
extern "C" __declspec(naked) void WallInputEntry(){__asm{
 pushfd
 pushad
 push edx
 push eax
 call WallInput
 add esp,8
 test eax,eax
 jz nativeWallInput
 popad
 popfd
 mov eax,1
 ret
 nativeWallInput:
 popad
 popfd
 // Continue through the existing control-group and tactical-pause input chain.
 // Do not bypass it by jumping straight back into the vanilla handler.
 push 0x650004
 ret
}}
