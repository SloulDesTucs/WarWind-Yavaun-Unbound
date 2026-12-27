#include "compat.h"
#include "attackalerts.h"
#include "camera.h"
#include "game.h"
#include "layout.h"
#include "../hook.h"
#include "log.h"
#include <ddraw.h>
namespace {
struct Ping{int x,y;DWORD born;bool valid;};
Ping pings[8];int nextPing,lastX,lastY;bool hasLast;DWORD lastFrame;bool frameKnown;DWORD soundOriginal=0x4111f8;
bool LauncherState(){MEMORY_BASIC_INFORMATION m={};return VirtualQuery((void*)0x650000,&m,sizeof(m))&&m.State==MEM_COMMIT&&m.AllocationBase==(void*)0x650000;}
bool Mission(){return LauncherState()&& *game::currentScreenHandler==game::fnInGameScreenHandler&&!*game::modalDialog&&!*game::endScreen&&!*(DWORD*)0x652000;}
bool Wide(){return *game::screenWidth==1280&&*game::screenHeight==720;}
void Frame(){DWORD frame=*(DWORD*)0x542530;if(frameKnown&&frame<lastFrame)AttackAlertsReset();lastFrame=frame;frameKnown=true;}
void Record(void* ptr){
 Frame();if(!Mission())return;BYTE*t=(BYTE*)ptr;
 if(t<(BYTE*)0x50451c||t>=(BYTE*)(0x5044a0+2048*124)||((DWORD)t-0x5044a0)%124||t[24]!=*game::playerClan||!t[24])return;
 int x=*(short*)(t+4),y=*(short*)(t+6);if(x<0||x>=192||y<0||y>=192)return;
 int left,top,width=518,height=453;if(Wide()){CameraWorldPosition(&left,&top);width=layout::kScreenViewW;height=layout::kScreenViewH;}else{left=*game::smallStartX*24;top=*game::smallStartY*24;}
 int wx=x*24+12,wy=y*24+12;if(wx>=left&&wx<left+width&&wy>=top&&wy<top+height)return;
 DWORD now=GetTickCount();lastX=x;lastY=y;hasLast=true;
 for(auto&p:pings)if(p.valid&&p.x==x&&p.y==y){p.born=now;return;}
 pings[nextPing]={x,y,now,true};nextPing=(nextPing+1)%8;
}
__declspec(naked) void SoundThunk(){__asm{
 pushfd
 pushad
 push ecx
 call Record
 add esp,4
 popad
 popfd
 jmp dword ptr [soundOriginal]
}}
}
void AttackAlertsReset(){for(auto&p:pings)p.valid=false;hasLast=false;nextPing=0;frameKnown=false;}
void AttackAlertsInstall(){
 const DWORD sites[]={0x45b3e0,0x45b788,0x45b8f9};
 for(DWORD site:sites){BYTE expected[5]={0xe8};*(DWORD*)(expected+1)=0x4111f8-site-5;if(!HookVerify(site,expected,5,"attack alert sound call"))return;}
 for(DWORD site:sites)HookCall(site,SoundThunk);
 Log("attack alerts: three-second minimap pulse and remappable F5 camera jump");
}
bool AttackAlertsInput(UINT message,WPARAM key,LPARAM flags){
 if(*game::currentScreenHandler==game::fnMainMenuHandler||*game::currentScreenHandler==game::fnBriefingHandler||*game::endScreen)AttackAlertsReset();
 if(message!=WM_KEYDOWN&&message!=WM_KEYUP)return false;
 if(key>255||!Mission()||*(BYTE*)0x5440da)return false;
 MEMORY_BASIC_INFORMATION info={};if(!VirtualQuery((void*)0x650200,&info,sizeof(info))||info.State!=MEM_COMMIT||info.AllocationBase!=(void*)0x650000)return false;
 if(((BYTE*)0x650200)[key]!=VK_F5)return false;
 if(GetKeyState(VK_CONTROL)<0||GetKeyState(VK_MENU)<0)return false;
 Frame();if(message==WM_KEYDOWN&&!(flags&(1L<<30))&&hasLast){
  if(Wide())CameraJumpTo(lastX*24+12,lastY*24+12);
  else{int x=(lastX*24+12-259)/24,y=(lastY*24+12-226)/24;x=x<0?0:x>170?170:x;y=y<0?0:y>172?172:y;*game::smallStartX=(BYTE)x;*game::smallStartY=(BYTE)y;*game::bigStartX=(BYTE)(x/2);*game::bigStartY=(BYTE)(y/2);WatcomCall(game::fnRedrawMapSurface,1);}
  *game::panelDirtyBits|=2;
 }
 return true;
}
void AttackAlertsDraw(BYTE*bits,int pitch,bool wide){
 if(!bits||!Mission())return;Frame();DWORD now=GetTickCount();int left=wide?10:530,top=wide?layout::kScreenViewH+22:136;
 for(auto&p:pings)if(p.valid){DWORD age=now-p.born;if(!wide&&age<3200)*game::panelDirtyBits|=2;if(age>=3000){if(age>=3200)p.valid=false;continue;}
  int cx=left+p.x/2,cy=top+p.y/2,phase=(age%600)/100,radius=3+(phase<3?phase:5-phase);
  for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx){int distance=dx*dx+dy*dy;if(distance>radius*radius)continue;int x=cx+dx,y=cy+dy;if(x<left||x>=left+96||y<top||y>=top+96)continue;
   BYTE colour=distance<=2?0x0f:distance<=5?0x0a:0x0e;
   if(age>2400&&distance>5&&((x+y)&1))continue;
   bits[y*pitch+x]=colour;
  }
 }
}
void AttackAlertsClassicFrame(){
 if(Wide()||!Mission())return;auto*back=(IDirectDrawSurface*)*game::lpBackBuffer;DDSURFACEDESC desc={sizeof(desc)};
 if(back&&SUCCEEDED(back->Lock(nullptr,&desc,DDLOCK_WAIT,nullptr))){if(desc.dwWidth==640&&desc.dwHeight==480&&desc.ddpfPixelFormat.dwRGBBitCount==8)AttackAlertsDraw((BYTE*)desc.lpSurface,desc.lPitch,false);back->Unlock(nullptr);}
}
#ifdef CMDPAUSE_TEST
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestAttackInstall(){AttackAlertsInstall();}
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestAttackRecord(void*t){Record(t);}
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestAttackDraw(BYTE*b,int p,int wide){AttackAlertsDraw(b,p,wide!=0);}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestAttackLatest(int*out){if(!hasLast)return 0;out[0]=lastX;out[1]=lastY;return 1;}
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestAttackAge(DWORD ms){DWORD now=GetTickCount();for(auto&p:pings)if(p.valid)p.born=now-ms;}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestAttackInput(UINT m,WPARAM k,LPARAM l){return AttackAlertsInput(m,k,l);}
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestAttackReset(){AttackAlertsReset();}
#endif
