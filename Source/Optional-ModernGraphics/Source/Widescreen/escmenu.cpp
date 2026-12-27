#include "compat.h"
#include "escmenu.h"

#include <ddraw.h>
#include <stdio.h>
#include <string.h>

#include <vector>
#include <algorithm>

#include "canvas.h"
#include "game.h"
#include "gametext.h"
#include "hires.h"
#include "../hook.h"
#include "hudart.h"
#include "layout.h"
#include "log.h"
#include "menudraw.h"

using namespace layout;

namespace
{
// DrawMenu, in-game menu: DrawPanel9(art, [0x4B7728], 0x64, 12 rows, 18 cols) at 0x46DD6F, then
// one label per button; 0x46DDFE restores the font and returns.
constexpr DWORD kPanelDraw = 0x46DD6F, kPanelDrawResume = 0x46DD76, kLabelsDone = 0x46DDFE;
const BYTE kPanelDrawOrig[] = { 0x6A, 0x12, 0xB9, 0x0C, 0x00, 0x00, 0x00 };   // push 12h ; mov ecx, 0Ch
constexpr int kInGameMenu = 6, kBaseDialog = 0;

// Layout on the screen, the panel centred on the map area (ui_menus/mockups.py esc_menu).
constexpr int kPanelTile = 16;
constexpr int kCols = 50, kRows = 21;
constexpr int kPanelW = (kCols + 2) * kPanelTile, kPanelH = (kRows + 2) * kPanelTile;
constexpr int kPanelX = (kScreenViewW - kPanelW) / 2, kPanelY = (kScreenViewH - kPanelH) / 2;
constexpr int kButtonW = 196, kButtonH = 24, kPitch = 34, kLabelDY = 8;
constexpr int kLeftX = kPanelX + 40, kRightX = kPanelX + kPanelW - 40 - kButtonW, kTop = kPanelY + 82;
constexpr int kGoalX = kLeftX + kButtonW + 28, kGoalW = kRightX - 28 - kGoalX, kGoalH = 4 * kPitch - 10;
constexpr int kGoalLineH = 14, kGoalLines = 8;
constexpr int kHeaderDY = -20;
constexpr int kTitleY = kPanelY + 26, kRuleY = kPanelY + 46;
// The race's OK / back orb bar: RES.004 #10 + race, frame 6 (256x64).
constexpr DWORD kBarArt = 0x8004000A;
constexpr int kBarFrame = 6, kBarW = 256, kBarH = 64;
constexpr int kBarX = kPanelX + (kPanelW - kBarW) / 2, kBarY = kPanelY + kPanelH - 16 - 12 - kBarH - 14;
constexpr int kOrbLabelW = 150, kOrbLabelY = kBarY + kBarH + 4;

// Race panel fonts: big 0x800100E7 + 4 * race, small 0x800100E9 + 4 * race; +1 = highlighted.
constexpr DWORD kBigFont = 0x800100E7, kSmallFont = 0x800100E9;

enum MenuId : WORD
{
    kLoad = 0x01, kMainMenu = 0x07, kSoundOptions = 0x0D, kGameOptions = 0x0E, kQuit = 0x0F,
    kRestart = 0x10, kReviewGoal = 0x11, kSave = 0x13, kReturnToGame = 0x14,
};

struct Button
{
    WORD id;
    int x, y, w, h;
    bool orb;        // an orb of the bar (its label is under the bar), else a raised plate
};
const Button kButtons[] = {
    { kSave, kLeftX, kTop, kButtonW, kButtonH, false },
    { kLoad, kLeftX, kTop + kPitch, kButtonW, kButtonH, false },
    { kRestart, kLeftX, kTop + 2 * kPitch, kButtonW, kButtonH, false },
    { kGameOptions, kRightX, kTop + kPitch, kButtonW, kButtonH, false },
    { kSoundOptions, kRightX, kTop + 2 * kPitch, kButtonW, kButtonH, false },
    { kQuit, kBarX + 96, kBarY + 2, 64, 60, true },
    { kReviewGoal, kLeftX, kTop + 3 * kPitch, kButtonW, kButtonH, false },
    { kReturnToGame, kBarX + 6, kBarY + 2, 64, 60, true },
    { kMainMenu, kBarX + kBarW - 70, kBarY + 2, 64, 60, true },
};
constexpr int kOrbLabelX[] = { kBarX - 56, kBarX + kBarW - 94 };   // Return to Game, Return to Main Menu

bool g_enabled;
char g_clockIni[MAX_PATH];
bool g_clockOn = true, g_clockHot = false, g_clockPressed = false;
bool g_controlsHot=false,g_controlsPressed=false;
bool ControlsBridgeReady(){ MEMORY_BASIC_INFORMATION m={};return VirtualQuery((void*)0x652048,&m,sizeof(m)) && m.State==MEM_COMMIT && !(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)) && *(volatile DWORD*)0x652048==0x4b485757; }
constexpr int kControlsY=kTop;
constexpr int kClockY = kTop + 3 * kPitch;
std::vector<BYTE> g_scene;   // the dimmed mission behind the menu (map view)
bool g_sceneKept;
bool g_panelShown;           // the wide panel covers the kept scene

const game::MenuItem* FindItem(WORD id)
{
    for (const game::MenuItem* item = *game::menuItems; item; item = item->next)
        if (item->id == id)
            return item;
    return nullptr;
}

bool OverMission()
{
    return g_enabled && CanvasActive() && *game::currentScreenHandler == game::fnMenuScreenHandler;
}

bool Shown()
{
    return OverMission() && *game::menuScreen == kInGameMenu && *game::menuDialog == kBaseDialog &&
           !*game::menuConfirm;
}

bool LockCanvas(Pixels* out)
{
    return LockSurface((IDirectDrawSurface*)CanvasSurface(), out);
}

void UnlockCanvas()
{
    ((IDirectDrawSurface*)CanvasSurface())->Unlock(nullptr);
}

// Native command artwork: command 68 = ranger binoculars, 67 = warrior sword.
void DrawAllyRequestIcon(int command,bool selected,int x,int y){
 DWORD fn=game::fnDrawImageOffset,res=game::kCommandIcons,frame=2*command+(selected?1:0);x-=0x136;y-=0xe6;
 __asm{push ebx
 mov eax,res
 mov edx,frame
 mov ebx,x
 mov ecx,y
 push 0
 call fn
 pop ebx
 }
}
#include "escmenu-allies.h"

// Plates in the canvas at the screen layout shifted by (ox, oy).
void PaintPlates(int ox, int oy)
{
    Pixels p;
    if (!HudArtPrepare() || !LockCanvas(&p))
        return;
    PlateTones t = HudPlateTones();
    HudArtFill(p, ox + kPanelX + 40, oy + kRuleY, kPanelW - 80, 1, t.dark);
    HudArtFill(p, ox + kPanelX + 40, oy + kRuleY + 1, kPanelW - 80, 1, t.pale);
    for (const Button& b : kButtons)
        if (!b.orb && FindItem(b.id))
            PlateRaised(p, ox + b.x, oy + b.y, b.w, b.h, t, *game::menuHover == b.id ? t.dark : t.mid, false);
    PlateRaised(p, ox+kRightX, oy+kControlsY, kButtonW,kButtonH,t,g_controlsHot?t.dark:t.mid,false);
    PlateRaised(p, ox + kRightX, oy + kClockY, kButtonW, kButtonH, t, g_clockHot ? t.dark : t.mid, false);
    if (FindItem(kReviewGoal))
        PlateSunken(p, ox + kGoalX, oy + kTop, kGoalW, kGoalH, t, t.well);
    UnlockCanvas();
}

void PaintText(int ox, int oy)
{
    DWORD race = 4 * (*game::playerRace & 3);
    DWORD oldFont = WatcomCall(game::fnSelectFont, kBigFont + race);
    char title[96];
    _snprintf_s(title, sizeof(title), _TRUNCATE, "%s  -  %s", game::leaderName, game::clanName);
    PrintCentred(ox + kPanelX, oy + kTitleY, kPanelW, title);
    bool goal = FindItem(kReviewGoal) != nullptr && !AllyControl();
    if (goal)
    {
        DWORD text = game::kScenarioGoalBase + 20 * (*game::playerRace & 3) + 2 * *game::missionIndex;
        WatcomCall(game::fnSelectFont, kSmallFont + race);
        PrintWrapped(ox + kGoalX + 10, oy + kTop + 8, kGoalW - 20, kGoalLineH, kGoalLines, GameText(text));
    }

    WatcomCall(game::fnSelectFont, kSmallFont + race + 1);
    PrintCentred(ox + kLeftX, oy + kTop + kHeaderDY, kButtonW, "GAME");
    PrintCentred(ox + kRightX, oy + kTop + kHeaderDY, kButtonW, "OPTIONS");
    if (goal)
        PrintCentred(ox + kGoalX, oy + kTop + kHeaderDY, kGoalW, "SCENARIO GOAL");
    else if(AllyControl())PrintCentred(ox+kGoalX,oy+kTop+kHeaderDY,kGoalW,"MAP & ALLIES");

    int orb = 0;
    for (const Button& b : kButtons)
    {
        bool present = FindItem(b.id) != nullptr;
        bool hot = *game::menuHover == b.id;
        const char* label = b.id==kGameOptions ? "GAME OPTIONS" : b.id==kSoundOptions ? "SOUND OPTIONS" : b.id==kQuit ? "QUIT GAME" : GameText(game::kMenuLabelBase + b.id);
        if (present)
            WatcomCall(game::fnSelectFont, kSmallFont + race + (hot ? 1 : 0));
        if (b.orb)
        {
            if (present)
                PrintCentred(ox + (b.id==kQuit ? kBarX+83 : kOrbLabelX[orb]), oy + kOrbLabelY + AllyPanelExtra(), b.id==kQuit ? 90 : kOrbLabelW, label);
            if(b.id!=kQuit)++orb;
        }
        else if (present)
            PrintCentred(ox + b.x, oy + b.y + kLabelDY, b.w, label);
    }
    WatcomCall(game::fnSelectFont, kSmallFont + race + (g_clockHot ? 1 : 0));
    WatcomCall(game::fnSelectFont,kSmallFont+race+(g_controlsHot?1:0));
    PrintCentred(ox+kRightX,oy+kControlsY+kLabelDY,kButtonW,"GAME CONTROLS");
    WatcomCall(game::fnSelectFont,kSmallFont+race+(g_clockHot?1:0));
    PrintCentred(ox + kRightX, oy + kClockY + kLabelDY, kButtonW, g_clockOn ? "Clock: on" : "Clock: off");
    WatcomCall(game::fnSelectFont, oldFont);
}

// Reuse the return orb's native rim, then paint a shaded blue face and red X.
// The copied rim retains each race's original texture and palette.
void PaintQuitIcon(int ox,int oy){
    if(!FindItem(kQuit))return;
    PALETTEENTRY pal[256];Pixels p;
    if(!PaletteRead(pal)||!LockCanvas(&p))return;
    const bool hot=*game::menuHover==kQuit;
    const int cx=ox+kBarX+128,cy=oy+kBarY+32+AllyPanelExtra();
    const int sourceX=ox+kBarX+38;
    BYTE face[41][41];
    for(int y=-20;y<=20;++y)for(int x=-20;x<=20;++x){
        const int radius=x*x+y*y;
        int light=std::max(0,100-radius/5-(x+y)*2);
        face[y+20][x+20]=PaletteNearest(pal,3+light/12,20+light/2,90+light+(hot?25:0));
    }
    const BYTE red=PaletteNearest(pal,hot?255:235,30,25);
    const BYTE lightRed=PaletteNearest(pal,255,105,75),darkRed=PaletteNearest(pal,115,5,5);
    for(int y=-29;y<=29;++y)for(int x=-29;x<=29;++x){
        int r=x*x+y*y;if(r>29*29)continue;
        BYTE color=p.bits[(cy+y)*p.pitch+sourceX+x];
        if(r<=20*20)color=face[y+20][x+20];
        if(abs(x)<=14 && abs(y)<=14 && (abs(x-y)<=3 || abs(x+y)<=3)){
            color=(abs(x-y)==3 || abs(x+y)==3)?(y<0?lightRed:darkRed):red;
        }
        HudArtFill(p,cx+x,cy+y,1,1,color);
    }
    UnlockCanvas();
}

// Replaces the original panel and labels while the wide menu is shown.
bool __cdecl DrawPanel()
{
    if (!Shown())
        return false;
    int ox, oy;
    CanvasShownOffset(&ox, &oy);   // canvas = screen + the map offset shown
    oy += AllyPanelYShift();
    HiresSuspendShift(true);
    DrawTarget target((IDirectDrawSurface*)CanvasSurface(), kCanvasW, kCanvasH);

    WatcomCall5(game::fnDrawPanel9, *game::menuPanelArt, ox + kPanelX, oy + kPanelY, kRows + AllyPanelExtra() / kPanelTile, kCols);
    PaintPlates(ox, oy);
    PaintAllyPlates(ox, oy);
    if (FindItem(kReturnToGame) || FindItem(kMainMenu))
        WatcomCall5(game::fnDrawImage, kBarArt + (*game::playerRace & 3), kBarFrame, ox + kBarX, oy + kBarY + AllyPanelExtra(), 0);
    PaintQuitIcon(ox,oy);
    PaintText(ox, oy);
    if(AllyControl()){DWORD old=WatcomCall(game::fnSelectFont,kSmallFont+4*(*game::playerRace&3));PaintAllyText(ox,oy);WatcomCall(game::fnSelectFont,old);}
    HiresSuspendShift(false);
    g_panelShown = true;
    return true;
}

// Map view rows between the canvas and g_scene.
void CopyScene(bool keep)
{
    Pixels p;
    if (!LockCanvas(&p))
        return;
    for (int y = 0; y < kViewH; ++y)
    {
        BYTE* row = p.bits + y * p.pitch;
        BYTE* kept = &g_scene[(size_t)y * kViewW];
        if (keep)
            memcpy(kept, row, kViewW);
        else
            memcpy(row, kept, kViewW);
    }
    UnlockCanvas();
}

// A dialog other than the wide panel (options, sound, goal, a Yes / No question) is drawn over the
// mission, as in the original, not over the panel.
void __cdecl BeforeDrawMenu()
{
    if (g_panelShown && g_sceneKept && OverMission() && !Shown())
    {
        CopyScene(false);
        g_panelShown = false;
    }
}


__declspec(naked) void PanelThunk()
{
    __asm
    {
        pushad
        call DrawPanel
        test al, al
        popad
        jnz drawn
        push 12h
        mov ecx, 0Ch
        push kPanelDrawResume
        ret
    drawn:
        push kLabelsDone
        ret
    }
}
}  // namespace

void EscMenuInstall(const char* iniPath)
{
    strncpy_s(g_clockIni, sizeof(g_clockIni), iniPath, _TRUNCATE);
    g_clockOn = GetPrivateProfileIntA("UI", "Clock", 1, iniPath) != 0;
    if (!GetPrivateProfileIntA("UI", "WideMenus", 1, iniPath))
        return;
    if (!HookVerify(kPanelDraw, kPanelDrawOrig, sizeof(kPanelDrawOrig), "wide in-game menu"))
        return;
    if (!MenuDrawHook(BeforeDrawMenu, nullptr))
        return;
    HookJump(kPanelDraw, PanelThunk, sizeof(kPanelDrawOrig));
    g_scene.resize((size_t)kViewW * kViewH);
    g_enabled = true;
    Log("escmenu: wide in-game menu");
}

void EscMenuSceneDrawn()
{
    if (!OverMission())
        return;
    PALETTEENTRY pal[256];
    Pixels p;
    if (!PaletteRead(pal) || !LockCanvas(&p))
        return;
    // Copy the game-rendered minimap before dimming: native exploration, fog
    // and visible-unit rules are retained. Never sample hidden world tiles.
    if(AllyControl()){for(int y=0;y<96;++y)memcpy(g_tacticalMap+y*96,p.bits+(135+y)*p.pitch+kColumnX+12,96);g_tacticalMapReady=true;}else{g_tacticalMapReady=false;g_targetX=g_targetY=-1;g_allyPopup=false;}
    BYTE dim[256];
    for (int i = 0; i < 256; ++i)
        dim[i] = PaletteNearest(pal, pal[i].peRed * 2 / 5, pal[i].peGreen * 2 / 5, pal[i].peBlue * 2 / 5);
    for (int y = 0; y < kViewH; ++y)
    {
        BYTE* row = p.bits + y * p.pitch;
        for (int x = 0; x < kViewW; ++x)
            row[x] = dim[row[x]];
    }
    UnlockCanvas();
    CopyScene(true);
    g_sceneKept = true;
    g_panelShown = false;
}

bool EscMenuMouse(int screenX, int screenY, LPARAM* menuPos)
{
    if (!Shown())
        return false;
    screenY -= AllyPanelYShift();
    *menuPos = MAKELPARAM(0, 0);   // left of every original button
    for (const Button& b : kButtons)
    {
        int y = b.y + (b.orb ? AllyPanelExtra() : 0);
        if (screenX < b.x || screenX >= b.x + b.w || screenY < y || screenY >= y + b.h)
            continue;
        if (const game::MenuItem* item = FindItem(b.id))
            *menuPos = MAKELPARAM((item->left + item->right) / 2, (item->top + item->bottom) / 2);
    }
    return true;
}

// A local option has no native menu item: consume its clicks before native translation.
bool EscMenuClockInput(UINT message, int x, int y)
{
    y -= AllyPanelYShift();
    if(AllyMenuInput(message,x,y))return true;
    if (!Shown()) { g_controlsHot=g_controlsPressed=false; g_clockHot = g_clockPressed = false; return false; }
    bool oldControls=g_controlsHot;
    g_controlsHot=x>=kRightX && x<kRightX+kButtonW && y>=kControlsY && y<kControlsY+kButtonH;
    if(oldControls!=g_controlsHot)*game::menuRedraw=1;
    if(message==WM_LBUTTONDOWN && g_controlsHot){g_controlsPressed=true;return true;}
    if(message==WM_LBUTTONUP && g_controlsPressed){g_controlsPressed=false;if(g_controlsHot && ControlsBridgeReady())*(volatile DWORD*)0x65204c=1;*game::menuRedraw=1;return true;}
    if(g_controlsHot && (message==WM_LBUTTONDBLCLK || message==WM_RBUTTONDOWN || message==WM_RBUTTONUP))return true;
    bool wasHot = g_clockHot;
    g_clockHot = x >= kRightX && x < kRightX + kButtonW && y >= kClockY && y < kClockY + kButtonH;
    if (wasHot != g_clockHot) *game::menuRedraw = 1;
    if (message == WM_LBUTTONDOWN && g_clockHot) { g_clockPressed = true; return true; }
    if (message == WM_LBUTTONUP && g_clockPressed) {
        g_clockPressed = false;
        if (g_clockHot && WritePrivateProfileStringA("UI", "Clock", g_clockOn ? "0" : "1", g_clockIni))
        {
            g_clockOn = !g_clockOn;
            *game::menuRedraw = 1;
        }
        return true;
    }
    return g_clockHot && (message == WM_LBUTTONDBLCLK || message == WM_RBUTTONDOWN || message == WM_RBUTTONUP);
}

bool EscMenuAlliesWheel(int delta){return AllyMenuWheel(delta);}
