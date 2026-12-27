// Offline FFA setup: standard dialog controls and the native scenario alliance
// bytes. No map files or save formats change; native combat/victory/sight use them.
typedef int (__stdcall *TeamSendFn)(int,unsigned,unsigned,int);
typedef int (__stdcall *TeamItemFn)(int,int);
typedef int (__stdcall *TeamCreateFn)(unsigned,const char*,const char*,unsigned,int,int,int,int,int,int,int,int);
typedef int (__stdcall *TeamEnableFn)(int,int);
typedef int (__stdcall *TeamShowFn)(int,int);
typedef int (__stdcall *TeamPosFn)(int,int,int,int,int,int,unsigned);
typedef int (__stdcall *TeamModuleFn)(const char*);
typedef U32 (__stdcall *TeamProcFn)(int,const char*);
typedef int (__stdcall *TeamMapFn)(int,int*);
#include "PlayerColours-Source.h"
static int teamChoices[8];static int teamPresetChoice,racePresetChoice;
#include "RacePresets-Logic.h"
#include "TeamPresets-Source.h"
static char teamMap[293];
static int teamDialog;
#include "SetupLocalPlayer-Source.h"
static void SetupLayout(int window);
static bool SetupActive(int window);
static TeamSendFn TeamSend(){return *(TeamSendFn*)0x620414;}
static TeamItemFn TeamItem(){return *(TeamItemFn*)0x6203c8;}
static bool TeamSlotActive(int i){U32 id=*(U32*)(0x61a15a+i*14);return *(U8*)(0x6127c5+i*42)&&id!=0xff&&id!=0xfe;}
static U8 TeamAlliance(int slot){
 U8 mask=0;if(!TeamSlotActive(slot)||teamChoices[slot]<1||teamChoices[slot]>8)return mask;
 for(int other=0;other<8;++other)if(other!=slot&&TeamSlotActive(other)&&teamChoices[other]==teamChoices[slot])mask|=(U8)(1<<other);
 return mask;
}
static bool TeamsAvailable(int window){return *(U32*)0x612550==1&&*(U32*)0x61254c&&*(U8*)0x612764==0&&TeamSend()(TeamItem()(window,300),0x147,0,0)>=0;}
static int TeamSupportedCount(){int count=0;for(int i=0;i<8;++i)if(*(U8*)(0x6127c5+i*42))++count;return count;}
static bool TeamPresetAllowed(int window){return TeamsAvailable(window)&&TeamSupportedCount()>=4&&!LastStandSelected(window);}
static void TeamPresetSelect(int window,int choice){
 if(choice<0||choice>3||!TeamPresetAllowed(window))return;
 int count=TeamSupportedCount(),teams=choice?choice+1:0,rank=0;teamPresetChoice=choice;
 for(int i=0;i<8;++i){teamChoices[i]=*(U8*)(0x6127c5+i*42)?(teams?TeamPresetForRank(rank++,count,teams):0):0;TeamSend()(TeamItem()(window,480+i),0x14e,teamChoices[i],0);}
 TeamSend()(TeamItem()(window,510),0x14e,choice,0);
}
static bool TeamNewMap(){
 bool changed=false;for(int i=0;i<33;++i)if(teamMap[i]!=((char*)0x612783)[i])changed=true;
 for(int i=0;i<260;++i)if(teamMap[33+i]!=((char*)0x6129f4)[i])changed=true;
 if(changed){ColourReset();teamPresetChoice=0;racePresetChoice=0;for(int i=0;i<33;++i)teamMap[i]=((char*)0x612783)[i];for(int i=0;i<260;++i)teamMap[33+i]=((char*)0x6129f4)[i];for(int i=0;i<8;++i)teamChoices[i]=0;}
 return changed;
}
static void TeamPlace(int window,int control,int x,int y,int w,int h){
 int rect[4]={x,y,x+w,y+h};int module=(*(TeamModuleFn*)0x620564)("USER32.dll");
 TeamMapFn map=(TeamMapFn)(*(TeamProcFn*)0x620568)(module,"MapDialogRect");if(!map||!map(window,rect))return;
 (*(TeamPosFn*)0x620430)(control,0,rect[0],rect[1],rect[2]-rect[0],rect[3]-rect[1],0x14);
}
// All non-closed Skirmish slots are configurable; authored scenario rules stay native.
static bool UnlockSkirmishSlots(){bool changed=false;for(int i=0;i<8;++i)if(*(U8*)(0x6127c5+i*42)){
 if(*(U8*)(0x6127c5+i*42)!=3||*(U8*)(0x6127c6+i*42)!=4)changed=true;
 *(U8*)(0x6127c5+i*42)=3;*(U8*)(0x6127c6+i*42)=4;
}return changed;}
static bool GeneratedSkirmish(int window){
 if(*(U32*)0x612550!=1)return false;
 int combo=TeamItem()(window,300),selection=TeamSend()(combo,0x147,0,0);if(selection<0)return false;
 int index=TeamSend()(combo,0x150,selection,0);if(index<0||index>=*(int*)0x612af8)return false;
 char*record=(char*)(*(U32*)0x612760+index*0x126);
 if(CommunityRecord(record))return true;
 char path[1024];path[0]=0;Native(0x486b34,(int)path);int length=0;while(length<700&&path[length])++length;const char*network="network\\";for(int i=0;network[i];++i)path[length++]=network[i];
 for(int i=0;i<260;++i){path[length+i]=record[i];if(!record[i])break;if(i==259)path[length+260]=0;}
 typedef unsigned (__stdcall *ProfileFn)(const char*,const char*,int,const char*);
 return (*(ProfileFn*)0x620298)("General","CommunityMap",0,path)!=0;
}
static U32 raceRollState;
static unsigned RollRace(U32 seed){
 raceRollState+=seed+0x9e3779b9u;U32 n=raceRollState;n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return (n^(n>>16))&3;
}
static void CommitRandomRaces(int window){
 if(!TeamsAvailable(window)||!GeneratedSkirmish(window))return;
 typedef U32 (__stdcall *ClockFn)();int module=(*(TeamModuleFn*)0x620564)("KERNEL32.dll");ClockFn clock=(ClockFn)(*(TeamProcFn*)0x620568)(module,"GetTickCount");U32 seed=clock?clock():raceRollState+1;
 for(int i=0;i<8;++i)if(TeamSlotActive(i)&&*(U8*)(0x61a159+i*14)==4){unsigned race=RollRace(seed+(U32)i);*(U8*)(0x61a159+i*14)=(U8)race;TeamSend()(TeamItem()(window,410+i),0x14e,race,0);}
}
static int RefreshSkirmishRaces(int window){
 // Native setup draws these names immediately after refreshing its race lists.
 // Normalize the source first, including newly selected Us vs. Them maps,
 // so no frame paints an authored name before a later UI correction.
 if(*(U32*)0x612550==1&&*(U32*)0x61254c&&(*(U8*)0x612764==0||*(U8*)0x612764==2)){
  for(int i=0;i<8;++i){char*name=(char*)(0x6127a4+i*42);const char*prefix="Player ";for(int k=0;k<7;++k)name[k]=prefix[k];name[7]=(char)('1'+i);name[8]=0;}
 }
 if(!TeamsAvailable(window))return 0;
 for(int i=0;i<8;++i){int combo=TeamItem()(window,410+i);TeamSend()(combo,0x14b,0,0);
  bool active=*(U8*)(0x6127c5+i*42)!=0;
  if(active){for(int race=0;race<5;++race){int name=race==4&&GeneratedSkirmish(window)?(int)"Random":Native(0x41094c,race<4?0x800001a5+race:0x8000022f);
    int index=TeamSend()(combo,0x143,0,name);TeamSend()(combo,0x151,index,race);}
   int race=*(U8*)(0x61a159+i*14);if(race>4)race=4;*(U8*)(0x61a159+i*14)=(U8)race;TeamSend()(combo,0x14e,race,0);
  }
  (*(TeamEnableFn*)0x6203b0)(combo,active);
 }
 return 1;
}
extern "C" __declspec(naked) void ScenarioRaceEntry(){__asm{
 pushad
 push eax
 call RefreshSkirmishRaces
 add esp,4
 test eax,eax
 popad
 jz native_races
 ret
 native_races:
 push ebx
 push ecx
 push edx
 push esi
 push edi
 push ebp
 push 0x487a8e
 ret
}}
// A dropped colour list owns its temporary highlighted selection. Timer refreshes
// must not put the previous colour back while the user is choosing a replacement.
static void ColourSyncCombo(int combo,int colour,bool reset=false){
 if(!combo||(!reset&&TeamSend()(combo,0x157,0,0)))return;
 if(TeamSend()(combo,0x147,0,0)!=colour)TeamSend()(combo,0x14e,colour,0);
}
static void TeamRefresh(int window){
 // Us vs. Them maps join offline Skirmish; preserve their authored objectives.
 if(*(U32*)0x612550==1&&*(U32*)0x61254c&&*(U8*)0x612764==2)*(U8*)0x612764=0;
 bool reset=TeamNewMap(),available=TeamsAvailable(window);int font=TeamSend()(TeamItem()(window,410),0x31,0,0);
 if(available){bool unlocked=UnlockSkirmishSlots();
  // Fill every supported slot once on map selection, preserving the human.
  // Later player edits must not be undone by timer/UI refreshes.
  if(reset)for(int i=0;i<8;++i)if(*(U8*)(0x6127c5+i*42)){
   U32*player=(U32*)(0x61a15a+i*14);if(*player==0xff||*player==0xfe)*player=0xfd;
  }
  bool defaulted=SetupDefaultLocalPlayer();
  if(reset||unlocked||defaulted)Native(0x487d1c,window,1);
 }
 int label=TeamItem()(window,490);
 if(!label){label=(*(TeamCreateFn*)0x6203a0)(0,"STATIC","Team",0x50000000,0,0,0,0,window,490,0,0);TeamSend()(label,0x30,font,1);TeamPlace(window,label,184,87,58,9);}
 (*(TeamShowFn*)0x620438)(label,(available||SetupActive(window))?5:0);(*(TeamEnableFn*)0x6203b0)(label,available);
 const char* names[9]={"No team","Team 1","Team 2","Team 3","Team 4","Team 5","Team 6","Team 7","Team 8"};
 for(int i=0;i<8;++i){int combo=TeamItem()(window,480+i);bool created=!combo;
  if(created){combo=(*(TeamCreateFn*)0x6203a0)(0,"COMBOBOX","",0x50210003,0,0,0,0,window,480+i,0,0);TeamSend()(combo,0x30,font,1);for(int n=0;n<9;++n)TeamSend()(combo,0x143,0,(int)names[n]);TeamPlace(window,combo,184,97+i*15,58,115);}
  if(LastStandSelected(window))teamChoices[i]=1;if(created||reset||LastStandSelected(window))TeamSend()(combo,0x14e,teamChoices[i],0);
  (*(TeamShowFn*)0x620438)(combo,(available||SetupActive(window))?5:0);(*(TeamEnableFn*)0x6203b0)(combo,available&&TeamSlotActive(i)&&!LastStandSelected(window));
  // Preserve the native player-status/name field beside the new column.
  if(!SetupActive(window))TeamPlace(window,TeamItem()(window,420+i),available?245:179,97+i*15,available?63:139,12);
 }
 bool colours=*(U32*)0x612550==1;int colourLabel=TeamItem()(window,528);
 if(!colourLabel){colourLabel=(*(TeamCreateFn*)0x6203a0)(0,"STATIC","Colour",0x50000000,0,0,0,0,window,528,0,0);TeamSend()(colourLabel,0x30,font,1);}
 (*(TeamShowFn*)0x620438)(colourLabel,colours?5:0);
 for(int i=0;i<8;++i){int combo=TeamItem()(window,520+i);if(!combo){combo=(*(TeamCreateFn*)0x6203a0)(0,"COMBOBOX","",0x50210213,0,0,0,0,window,520+i,0,0);TeamSend()(combo,0x30,font,1);for(int n=0;n<8;++n)TeamSend()(combo,0x143,0,(int)colourNames[n]);TeamSend()(combo,0x153,0,18);}
 ColourSyncCombo(combo,playerColours[i],reset);(*(TeamShowFn*)0x620438)(combo,colours?5:0);(*(TeamEnableFn*)0x6203b0)(combo,colours&&TeamSlotActive(i));}
 if(*(U32*)0x612550==1){SetupLayout(window);Native(0x486a9c,window);}
}
static void TeamCommit(int window){if(!TeamsAvailable(window))return;bool last=LastStandSelected(window);if(last)for(int i=0;i<8;++i)teamChoices[i]=1;for(int i=0;i<8;++i)*(U8*)(0x6127c7+i*42)=(U8)(TeamAlliance(i)|(last&&ConvoySelected(window)&&i<3?8:0));if(last&&ConvoySelected(window))*(U8*)(0x6127c7+3*42)=7;}
extern "C" __declspec(naked) int __stdcall OriginalScenarioDialog(int,unsigned,unsigned,int){__asm{
 push ebx
 push esi
 push edi
 push ebp
 mov ebp,[esp+0x14]
 push 0x4884c8
 ret
}}
// Reorder the existing controls; retain their IDs and native filter mapping.
static void PlaceSkirmishFirst(int window){
 typedef int (__stdcall *RectFn)(int,int*);
 typedef int (__stdcall *PointsFn)(int,int,int*,unsigned);
 int module=(*(TeamModuleFn*)0x620564)("USER32.dll");
 TeamProcFn proc=*(TeamProcFn*)0x620568;
 RectFn rect=(RectFn)proc(module,"GetWindowRect");PointsFn points=(PointsFn)proc(module,"MapWindowPoints");
 if(!rect||!points)return;
 int positions[3][4];for(int i=0;i<3;++i){if(!rect(TeamItem()(window,200+i),positions[i]))return;points(0,window,positions[i],2);}
 const int ids[3]={202,200,201};
 for(int row=0;row<3;++row)(*(TeamPosFn*)0x620430)(TeamItem()(window,ids[row]),0,positions[row][0],positions[row][1],0,0,0x15);
}
#include "SetupScreen-Source.h"
extern "C" int __stdcall ScenarioDialogEntry(int window,unsigned message,unsigned wParam,int lParam){
 int customResult;if(SetupMessage(window,message,wParam,lParam,customResult)){
  // Dialog procedures return a handled flag; custom SendMessage results must be
  // placed in DWLP_MSGRESULT or Windows discards the preview pointer or
  // catalog acknowledgment. A false failure must never release a live catalog.
  if((message>=0x8130&&message<=0x8138)||(message>=0x8140&&message<=0x8142)){
   SETUP_API(LONG(WINAPI*)(HWND,int,LONG),"USER32.dll","SetWindowLongA")((HWND)window,DWLP_MSGRESULT,customResult);
   return TRUE;
  }
  return customResult;
 }
 if(message==0x110||(!teamDialog&&message==0x113)){teamDialog=window;setupDefaultLocalPending=true;ColourReset();teamPresetChoice=0;racePresetChoice=0;goalChoice=0;for(int i=0;i<8;++i)teamChoices[i]=0;for(int i=0;i<293;++i)((volatile char*)teamMap)[i]=0;}
 if(message==0x111&&(wParam&0xffff)>=480&&(wParam&0xffff)<488){
  int slot=(wParam&0xffff)-480;if((wParam>>16)==1&&TeamsAvailable(window)){int choice=LastStandSelected(window)?1:TeamSend()(TeamItem()(window,480+slot),0x147,0,0);if(choice>=0&&choice<=8){teamChoices[slot]=choice;teamPresetChoice=0;racePresetChoice=0;TeamSend()(TeamItem()(window,510),0x14e,0,0);}}return 1;
 }
 // Keep every notification from these custom combos out of the native refresh.
 // Windows may deliver CLOSEUP before SELCHANGE; refreshing on CLOSEUP would
 // restore the old selection before it can be committed. SELENDOK also commits
 // the choice while the list still owns its final selection.
 if(message==WM_COMMAND&&(wParam&65535)>=520&&(wParam&65535)<528){
  int notification=wParam>>16,slot=(wParam&65535)-520;
  if((notification==CBN_SELCHANGE||notification==CBN_SELENDOK)&&*(U32*)0x612550==1&&TeamSlotActive(slot)){
   ColourSelect(slot,TeamSend()(TeamItem()(window,520+slot),CB_GETCURSEL,0,0));
   for(int i=0;i<8;++i)ColourSyncCombo(TeamItem()(window,520+i),playerColours[i]);
  }
  return 1;
 }
 if(message==WM_COMMAND&&(wParam&65535)==510){int notification=wParam>>16;if(notification==CBN_SELCHANGE||notification==CBN_SELENDOK){int choice=TeamSend()(TeamItem()(window,510),CB_GETCURSEL,0,0);TeamNewMap();racePresetChoice=0;TeamPresetSelect(window,choice);}return 1;}
 if(message==WM_COMMAND&&(wParam&65535)==512){int notification=wParam>>16;if((notification==CBN_SELCHANGE||notification==CBN_SELENDOK)&&GoalAllowed(window)){int choice=TeamSend()(TeamItem()(window,512),CB_GETCURSEL,0,0);if(choice==0||choice==1)goalChoice=choice;}return 1;}

 if(message==WM_COMMAND&&(wParam&65535)>=410&&(wParam&65535)<418&&((wParam>>16)==CBN_SELCHANGE||(wParam>>16)==CBN_SELENDOK))racePresetChoice=0;
 // Reselecting the same map also starts a fresh setup.
 if(message==0x111&&(wParam&0xffff)==300&&(wParam>>16)==1&&*(U32*)0x612550==1)teamMap[0]=0;
 if(message==0x111&&(wParam&0xffff)==8){if(SetupActive(window)){SetupPreview(window);if(!SetupValidNumbers(setupNumbers)){SETUP_API(int(WINAPI*)(HWND,LPCSTR,LPCSTR,UINT),"USER32.dll","MessageBoxA")((HWND)window,"Each player number must appear exactly once, and the number of positions must match the active players.","Starting positions",MB_OK|MB_ICONINFORMATION);return 1;}int applied=SetupApplyNumbers(setupNumbers);if(applied!=1){SETUP_API(int(WINAPI*)(HWND,LPCSTR,LPCSTR,UINT),"USER32.dll","MessageBoxA")((HWND)window,applied<0?"Could not prepare the edited starting positions.":"Each player number must appear exactly once.","Starting positions",MB_OK|MB_ICONINFORMATION);return 1;}}if(!ValidateSetupDuration(window)||!CommitSetupResources(window))return 1;CommitSetupName(window);TeamCommit(window);CommitRandomRaces(window);LastStandConfigure(window);GoalConfigure(window);ColourCommit();}
 bool closingSetup=SetupActive(window)&&message==WM_COMMAND&&(wParam>>16)==0&&((wParam&65535)==8||(wParam&65535)==2);
 if(closingSetup)SetupRestoreGeneratorCursor();
 int result=OriginalScenarioDialog(window,message,wParam,lParam);
 if(closingSetup){SetupFinishInput();return result;}
 // Native scenario loading can leave the previous map's current race bytes intact.
 // A newly selected generated Skirmish starts with Random, independently of that state.
 if(message==0x111&&(wParam&0xffff)==300&&(wParam>>16)==1&&GeneratedSkirmish(window)){
  for(int i=0;i<8;++i)*(U8*)(0x61a159+i*14)=4;
  RefreshSkirmishRaces(window);
 }
 // Set the initial offline filter once; later checkbox changes remain native.
 if(message==0x110){
  if(*(U32*)0x612550==1)SetupInitialize(window);else PlaceSkirmishFirst(window);
  TeamSend()(TeamItem()(window,200),0x0c,0,(int)"Scenario");
  // Reuse the retired Us vs. Them filter without adding a native game type.
  TeamSend()(TeamItem()(window,202),0x0c,0,(int)"Skirmish");if(*(U32*)0x612550==1){TeamSend()(TeamItem()(window,203),0x0c,0,(int)"Convoy");TeamSend()(TeamItem()(window,204),0x0c,0,(int)"Last Stand");}
  if(*(U32*)0x612550==1){
  for(int i=0;i<7;++i){*(U8*)(0x612afc+i)=(U8)(i==2);TeamSend()(TeamItem()(window,200+i),0xf1,i==2,0);}
  Native(0x48807c,window); // Rebuild the actual map list with the same filter.
  SetupSelectDefaultMap(window);
  }
 }
 if(window==teamDialog&&(message==0x110||message==0x111||message==0x113))TeamRefresh(window);
 if(message==2&&window==teamDialog)teamDialog=0;
 return result;
}

// Display-only map labels: retain each native record index for map selection.
typedef unsigned (__stdcall *MapProfileIntFn)(const char*,const char*,int,const char*);
static int MapLabelCompare(const char*a,const char*b){for(;;++a,++b){unsigned x=(U8)*a,y=(U8)*b;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return x<y?-1:1;if(!x)return 0;}}
static int MapPlayerLabelCount(const char*text){return text[0]=='('&&text[1]>='1'&&text[1]<='8'&&text[2]==')'?text[1]-'0':0;}
static int MapListCompare(const char*a,const char*b){int x=MapPlayerLabelCount(a),y=MapPlayerLabelCount(b);if(x!=y)return x>y?-1:1;return MapLabelCompare(a,b);}
static int RefreshCountedMaps(int window){
 if(*(U32*)0x612550!=1)return 0;
 int combo=TeamItem()(window,300);TeamSend()(combo,0x14b,0,0);
 char directory[1024];directory[0]=0;Native(0x486b34,(int)directory);
 int length=0;while(length<700&&directory[length])++length;
 const char*network="network\\";for(int k=0;network[k];++k)directory[length++]=network[k];directory[length]=0;
 int count=*(int*)0x612af8;U8*records=*(U8**)0x612760;
 if(count<0||count>100000||!records)return 1;
 for(int i=0;i<count;++i){U8*record=records+i*0x126;if(MapLabelCompare((const char*)record+0x104,"The Exiles II")==0||MapLabelCompare((const char*)record+0x104,"Let's Dance Together")==0||MapLabelCompare((const char*)record+0x104,"Survival-2")==0||MapLabelCompare((const char*)record+0x104,"Dark Mirror II")==0||MapLabelCompare((const char*)record+0x104,"X's and Ohhh's")==0)continue;int type=record[0x125];bool skirmish=type==0||type==2;
  if(skirmish){for(int k=0;k<260;++k){directory[length+k]=(char)record[k];if(!record[k])break;if(k==259)directory[length+260]=0;}
   // Generator export contract: [General] GameType=0, CommunityMap=1.
   // Keep the native game type valid; the marker only selects its UI category.
   CommunityEntry*external=CommunityRecord((char*)record);if(external)CommunityCopy(directory,external->scenario,1024);
   bool community=(*(MapProfileIntFn*)0x620298)("General","CommunityMap",0,directory)!=0;int category=community?(*(MapProfileIntFn*)0x620298)("General","CommunityType",0,directory):0;type=community?(category==1?3:category==2?4:2):0;
  }
  if(type>6||!*(U8*)(0x612afc+type))continue;
  if(setupWindow==window&&((setupOriginal&&type>=2&&type<=4&&skirmish)||(!setupOriginal&&!(skirmish&&type>=2&&type<=4))))continue;
  char label[40];int offset=0;
  if(skirmish){int n=0;
   for(int slot=0;slot<8;++slot){char key[6]={'T','y','p','e',(char)('1'+slot),0};if((*(MapProfileIntFn*)0x620298)("Players",key,0,directory)!=0)++n;}
   label[0]='(';label[1]=(char)('0'+n);label[2]=')';label[3]=' ';offset=4;
  }
  for(int k=0;k<32&&record[0x104+k];++k)label[offset++]=(char)record[0x104+k];label[offset]=0;
  int total=TeamSend()(combo,0x146,0,0),position=0;char other[256];
  for(;position<total;++position){other[0]=0;TeamSend()(combo,0x148,position,(int)other);if(MapListCompare(label,other)<0)break;}
  int index=TeamSend()(combo,0x14a,position,(int)label);if(index>=0)TeamSend()(combo,0x151,index,i);
 }
 return 1;
}
extern "C" __declspec(naked) void ScenarioMapListEntry(){__asm{
 pushad
 push eax
 call RefreshCountedMaps
 add esp,4
 test eax,eax
 popad
 jz native_maps
 ret
 native_maps:
 push ebx
 push ecx
 push edx
 push esi
 push edi
 push 0x488081
 ret
}}


