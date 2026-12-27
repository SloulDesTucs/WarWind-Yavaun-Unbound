#include "compat.h"
#include "idleworkers.h"
#include "fx.h"
#include "game.h"
#include "canvas.h"
#include "camera.h"
#include "layout.h"
#include "hires.h"
#include "saveload.h"
#include "offscreen.h"
#include "selection.h"
#include "../hook.h"
#include <string.h>
#include <vector>
#include <algorithm>
#include "gametext.h"
#include <map>
#include "heroportraits.h"
#include "population.h"

namespace {
constexpr int W=27, H=35, X=10, Y=layout::kScreenViewH-H-6;
constexpr int kKinds=2, kGap=6;
struct Indicator {
    BYTE portrait[H][W] = {};
    int portraitRace=-1, count=0;
    WORD last=0;
};
Indicator indicators[kKinds]; // 0: workers; 1: Architects/Engineers/Artisans/Designers.
struct UnitPortrait {BYTE pixels[H][W]={};DWORD resource=0,frame=0;bool ready=false;};
std::vector<WORD> unitButtons;
std::map<WORD,UnitPortrait> unitPortraits;
int pressed=-1, pressedX=0,pressedY=0;
WORD pressedUnit=0;

bool Visible() {
    return *game::currentScreenHandler==game::fnInGameScreenHandler &&
        !*game::modalDialog && !*game::endScreen && !SaveLoadActive();
}
bool Idle(WORD id,int kind=0) {
    const auto& t=game::things[id];
    // Native worker types: Servant, Worker, Scrub, Initiate. Leaders use slot 1,
    // workers slot 2. State zero is the native no-order state (also tested by AI).
    // Clan ownership alone also matches unhired tavern candidates. The native
    // hiring handler sets Thing.flags bit 0x80 (0x48C33A); the Inn roster
    // explicitly lists units without it (0x456F1C).
    if(t.category!=2 || t.owner!=*game::playerClan || !t.owner ||
       (t.type!=13+kind && t.type!=23+kind && t.type!=33+kind && t.type!=43+kind) ||
       t.ext>=255 || !(t.flags&0x80) || (t.flags&0x20) || (t.flags2&0x20) ||
       t.tileX<0 || t.tileY<0 || t.tileX>=192 || t.tileY>=192) return false;
    const BYTE* ext=(const BYTE*)(0x4EA7A0+t.ext*0x78);
    return *(const WORD*)(ext+0x10)!=0 && ext[0x15]==0;
}
bool Available(WORD id,bool hired) {
    if(!id || id>=2048)return false;
    const auto& t=game::things[id];
    if(t.category!=2 || !t.owner || t.owner!=*game::playerClan || t.ext>=255 ||
       (hired && !(t.flags&0x80)) || (t.flags&0x20) || (t.flags2&0x20) ||
       t.tileX<0 || t.tileY<0 || t.tileX>=192 || t.tileY>=192)return false;
    return *(const WORD*)(0x4EA7A0+t.ext*0x78+0x10)!=0;
}
WORD ClanLeader() {
    int clan=*game::playerClan;
    if(clan<1 || clan>8)return 0;
    // Same clan-record field used by the native single-unit leader card.
    WORD id=*(const WORD*)(0x544192+(clan-1)*257);
    return Available(id,false)?id:0;
}
void Refresh() {
    for(auto& button:indicators)button.count=0;
    unitButtons.clear();
    if(!Visible())return;
    WORD leader=ClanLeader();if(leader)unitButtons.push_back(leader);
    for(WORD id=1;id<2048;++id) {
        const auto& t=game::things[id];
        if(id!=leader && t.type>=0x34 && t.type<=0x46 && Available(id,false))unitButtons.push_back(id);
        for(int kind=0;kind<kKinds;++kind)if(Idle(id,kind))++indicators[kind].count;
    }
    // The leader owns the first slot. Group the remaining heroes by their
    // native race, then by the displayed game name (including localized names).
    struct HeroKey {int race;char name[128];bool ready;};
    std::map<WORD,HeroKey> keys;
    const int raceOrder[]={3,1,0,2}; // Eaggra, Obblinox, Shama'Li, Tha'Roon.
    const int playerRace=*game::playerRace&3;
    const size_t first=leader?1:0;
    for(size_t i=first;i<unitButtons.size();++i){
        WORD id=unitButtons[i];int type=game::things[id].type;
        HeroKey& key=keys[id];
        if(!key.ready){
            key.race=(int)WatcomCall(0x42B3C0,id);
            CopyPlain(GameText(game::kUnitNameBase+type),key.name,sizeof(key.name));
            key.ready=true;
        }
    }
    auto rank=[&](int race){return race==playerRace?-1:(race>=0&&race<4?raceOrder[race]:4);};
    std::stable_sort(unitButtons.begin()+first,unitButtons.end(),[&](WORD a,WORD b){
        const HeroKey& ka=keys[a];
        const HeroKey& kb=keys[b];
        if(rank(ka.race)!=rank(kb.race))return rank(ka.race)<rank(kb.race);
        int order=CompareStringA(LOCALE_USER_DEFAULT,NORM_IGNORECASE|SORT_STRINGSORT,ka.name,-1,kb.name,-1);
        if(order==CSTR_LESS_THAN)return true;
        if(order==CSTR_GREATER_THAN)return false;
        return a<b; // Stable identity order when two heroes share a name.
    });
}
bool CaptureImage(DWORD resource,DWORD frame,BYTE* output) {
    Offscreen scratch;
    if(!scratch.Create(55,71)) return false;
    Pixels p;
    if(!scratch.Lock(&p))return false;
    for(int y=0;y<71;++y) memset(p.bits+y*p.pitch,0,55);
    scratch.Unlock();
    HiresSuspendShift(true);
    {
        DrawTarget target(scratch.Surface(),55,71);
        WatcomCall5(game::fnDrawImage,resource,frame,0,0,0);
    }
    HiresSuspendShift(false);
    if(!scratch.Lock(&p,true))return false;
    for(int y=0;y<H;++y)for(int x=0;x<W;++x)
        output[y*W+x]=p.bits[(y*71/H)*p.pitch+x*55/W];
    scratch.Unlock();
    return true;
}
bool Capture(int race,int kind) {
    if(!CaptureImage(0x800100D3+race,1+kind,&indicators[kind].portrait[0][0]))return false;
    indicators[kind].portraitRace=race;return true;
}
void PrepareUnitPortrait(WORD id) {
    const auto& t=game::things[id];DWORD res=0,frame=0;
    int race=(int)WatcomCall(0x42B3C0,id);
    if(!HeroPortrait(t.type,race,&res,&frame)) {
        res=0x800100D3+race;frame=*(const BYTE*)(0x4B3C38+t.type*32)-1;
    }
    UnitPortrait& face=unitPortraits[id];
    if(face.ready && face.resource==res && face.frame==frame)return;
    face.ready=false;
    if(CaptureImage(res,frame,&face.pixels[0][0])){face.resource=res;face.frame=frame;face.ready=true;}
}
constexpr int kSlotsPerRow=(layout::kScreenViewW-X+kGap)/(W+kGap);
int SlotX(int slot){return X+(slot%kSlotsPerRow)*(W+kGap);}
int SlotY(int slot){return Y-(slot/kSlotsPerRow)*(H+kGap);}
int ButtonSlot(int kind){return (int)unitButtons.size()+(kind==1 && indicators[0].count?1:0);}
int ButtonX(int kind){return SlotX(ButtonSlot(kind));}
int ButtonY(int kind){return SlotY(ButtonSlot(kind));}
bool Inside(int x,int y,int left,int top) {return x>=left && x<left+W && y>=top && y<top+H;}
bool SelectUnit(WORD id,bool center=true) {
    if(!SelectionAdd(id,true))return false;
    SelectionUpdateCurrent();*game::panelDirtyBits|=0xF;
    if(center){const auto& t=game::things[id];CameraJumpTo(t.tileX*layout::kTile+layout::kTile/2,t.tileY*layout::kTile+layout::kTile/2);}
    return true;
}
void SelectNext(int kind) {
    Indicator& button=indicators[kind];
    for(int n=1;n<2048;++n) {
        WORD id=(WORD)((button.last+n-1)%2047+1);
        if(Idle(id,kind) && SelectUnit(id)){button.last=id;return;}
    }
}
// Compact, legible count, drawn after scaling so its pixels remain sharp.
const BYTE digits[10][5]={{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},
    {5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}};
}
void IdleWorkersPrepare() {
    Refresh();
    for(WORD id:unitButtons)PrepareUnitPortrait(id);
    for(int kind=0;kind<kKinds;++kind)
        if(indicators[kind].count && indicators[kind].portraitRace!=(*game::playerRace&3))Capture(*game::playerRace&3,kind);
}
int IdleWorkersTop() {
    Refresh();
    int count=(int)unitButtons.size()+!!indicators[0].count+!!indicators[1].count;
    return count?SlotY(count-1):Y;
}
void IdleWorkersDraw(BYTE* pixels,int pitch) {
    if(!Visible())return;
    // Fixed HUD strip below the portraits and above the minimap.
    PopulationDraw(pixels,pitch,X,layout::kScreenViewH+7);
    for(size_t i=0;i<unitButtons.size();++i){
        if(SlotY((int)i)<0)break;
        auto face=unitPortraits.find(unitButtons[i]);
        if(face==unitPortraits.end() || !face->second.ready)continue;
        for(int y=0;y<H;++y)memcpy(pixels+(SlotY((int)i)+y)*pitch+SlotX((int)i),face->second.pixels[y],W);
        // Overlay portraits are UI, independent of the map beneath them.
        WideFxMarkScreenUi(SlotX((int)i),SlotY((int)i),W,H);
    }
    for(int kind=0;kind<kKinds;++kind){
        const Indicator& button=indicators[kind];
        if(!button.count || button.portraitRace!=(*game::playerRace&3))continue;
        const int origin=ButtonX(kind),originY=ButtonY(kind);
        if(originY<0)continue;
        for(int y=0;y<H;++y)memcpy(pixels+(originY+y)*pitch+origin,button.portrait[y],W);
        WideFxMarkScreenUi(origin,originY,W,H);
        if(button.count<2)continue;
        int value=button.count, number[4], length=0;
        do{number[length++]=value%10;value/=10;}while(value && length<4);
        const int width=length*4-1, left=origin+W-width-2, top=originY+H-7;
        for(int y=-1;y<6;++y)memset(pixels+(top+y)*pitch+left-1,0,width+2);
        for(int n=0;n<length;++n)for(int y=0;y<5;++y)for(int x=0;x<3;++x)
            if(digits[number[length-1-n]][y]&(4>>x))pixels[(top+y)*pitch+left+n*4+x]=93;
    }
}
bool IdleWorkersMouse(UINT message,int x,int y) {
    if(message==WM_KILLFOCUS || message==WM_ACTIVATEAPP){pressed=-1;return false;}
    if(message==WM_LBUTTONUP && pressed>=0){
        int kind=pressed, origin=pressedX,top=pressedY;WORD unit=pressedUnit;pressed=-1;Refresh();
        // Cancel if the button disappeared or moved while held. Never turn a
        // press on one category into a click on the category taking its place.
        if(!Visible() || !CanvasActive())return true;
        if(kind==2){
            for(size_t i=0;i<unitButtons.size();++i)
                if(unitButtons[i]==unit && SlotX((int)i)==origin && SlotY((int)i)==top && top>=0 && Inside(x,y,origin,top)){
                    static WORD lastPortraitClick=0;static DWORD lastPortraitClickTime=0;
                    DWORD now=GetTickCount();bool twice=lastPortraitClick==unit&&now-lastPortraitClickTime<=GetDoubleClickTime();
                    lastPortraitClick=unit;lastPortraitClickTime=now;SelectUnit(unit,twice);break;
                }
        } else if(indicators[kind].count && ButtonX(kind)==origin && ButtonY(kind)==top && Inside(x,y,origin,top))SelectNext(kind);
        return true;
    }
    if(!Visible() || !CanvasActive())return false;
    if(message==WM_LBUTTONDOWN || message==WM_LBUTTONDBLCLK) {
        Refresh();
        for(size_t i=0;i<unitButtons.size();++i){
            if(SlotY((int)i)<0)break;
            auto face=unitPortraits.find(unitButtons[i]);
            if(face!=unitPortraits.end() && face->second.ready && Inside(x,y,SlotX((int)i),SlotY((int)i))){
                pressed=2;pressedUnit=unitButtons[i];pressedX=SlotX((int)i);pressedY=SlotY((int)i);return true;
            }
        }
        for(int kind=0;kind<kKinds;++kind)
            if(indicators[kind].count && ButtonY(kind)>=0 && indicators[kind].portraitRace==(*game::playerRace&3) && Inside(x,y,ButtonX(kind),ButtonY(kind))){
                pressed=kind;pressedX=ButtonX(kind);pressedY=ButtonY(kind);return true;
            }
    }
    return false;
}
#ifdef CMDPAUSE_TEST
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestIdleCount(){Refresh();return indicators[0].count;}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestIsIdle(int id){return id>0 && id<2048 && Idle((WORD)id);}
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestIdlePrepare(){for(auto& b:indicators)b.portraitRace=-1;IdleWorkersPrepare();}
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestIdleDraw(BYTE* p,int pitch){for(int kind=0;kind<kKinds;++kind){indicators[kind].portraitRace=*game::playerRace&3;memset(indicators[kind].portrait,77+11*kind,sizeof(indicators[kind].portrait));}Refresh();for(size_t i=0;i<unitButtons.size();++i){auto& face=unitPortraits[unitButtons[i]];face.ready=true;memset(face.pixels,99+(int)i,sizeof(face.pixels));}IdleWorkersDraw(p,pitch);}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestIdleSpecialistCount(){Refresh();return indicators[1].count;}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestIsIdleSpecialist(int id){return id>0&&id<2048&&Idle((WORD)id,1);}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestIdleButtonX(int kind){Refresh();return ButtonX(kind);}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestIdleMouse(UINT msg,int x,int y){return IdleWorkersMouse(msg,x,y);}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestBarCount(){Refresh();return (int)unitButtons.size();}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestBarUnit(int slot){Refresh();return slot>=0&&slot<(int)unitButtons.size()?unitButtons[slot]:0;}
#endif
