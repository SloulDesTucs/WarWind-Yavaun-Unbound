#include "compat.h"
#include "hud.h"

#include <windows.h>
#include <windowsx.h>
#include <ddraw.h>

#include <stdio.h>
#include <string.h>

#include "canvas.h"
#include "camera.h"
#include "controls.h"
#include "gametext.h"
#include "hudart.h"
#include "hudselection.h"
#include "game.h"
#include "../hook.h"
#include "layout.h"
#include "log.h"
#include "patch.h"
#include "selection.h"
#include "unitstats.h"
#include "autocast-protocol.h"

using namespace layout;

namespace
{
constexpr int kHudTop = kScreenViewH;   // screen y of the HUD

// HUD layout (screen x, y relative to the HUD top). The HUD is carved stone with sunken plates;
// the game's own panels are shown through pieces of its column (canvas x kColumnX + column x,
// rows as in the original 640x480 panel), and the mouse over a piece reaches the game there.
constexpr int kRim = 8;                                 // raised rim along the HUD top

struct Piece
{
    int x, y, w, h;          // HUD position
    int columnX, columnY;    // source in the column
    bool well;               // shown inside a sunken plate
};

const Piece kMinimap = { 10, 22, 97, 97, 12, 135, true };
const Piece kLeaderName = { 178, 20, 96, 16, 13, 5, true };
const Piece kResources = { 194, 46, 63, 24, 29, 107, false };
const Piece kOrbs = { 165, 76, kColumnW, 48, 0, 232, false };
// Copy the native influence pole and moving flag, including the stone behind it.
// Vertically centered beside the minimap (22 + (97 - 76) / 2).
// The game still computes and draws the flag height; no influence logic is changed.
const Piece kInfluence = { 116, 32, 45, 76, 68, 24, true };
const Piece kUnitCard = { 294, 10, 106, 116, 8, 278, false };
// Stats are the native alternate portrait view (0x4B2658). Split before the
// Special heading at row 382, keeping the heading, ability and stealth together.
const Piece kUnitStats = { 294, 10, 106, 104, 8, 278, false };
const Piece kSpecialStats = { 412, 27, 106, 71, 8, 382, false };
const Piece kBioDiagram = { 412, 40, 106, 58, 8, 395, false };
const Piece kTruckCargo = { 412, 40, 106, 70, 8, 395, false };
const Piece kCruiserCargo = { 412, 40, 106, 46, 8, 395, false };
const Piece* const kPieces[] = { &kMinimap, &kLeaderName, &kResources, &kOrbs, &kInfluence, &kUnitCard };

// Command grid: 5 x 3 slots in hotkey order (GridKeys), right-aligned.
constexpr int kCols = 5, kRows = 3, kSlot = 32, kSlotGap = 6;
constexpr int kGridW = kCols * kSlot + (kCols - 1) * kSlotGap, kGridH = kRows * kSlot + (kRows - 1) * kSlotGap;
constexpr int kGridX = kScreenW - kGridW - 12, kGridY = kHudTop + kRim + (kHudH - kRim - kGridH) / 2;
constexpr int kSlots = kCols * kRows;

// Info well (status text) between the selection and the grid.
constexpr int kInfoX = 836, kInfoY = 50, kInfoW = kGridX - 14 - kInfoX, kInfoH = 70;
constexpr int kLineH = 12;

HudBlock g_blocks[8];
int g_blockCount;

bool g_enabled;

// Keep the native right-click command bar alongside the bottom command grid.
// Both drawing and submenu hit-testing must choose the same direction across
// the expanded map; the original code assumes a 22-tile-wide viewport.
constexpr DWORD kPopupDrawCall = 0x41AC24;
const BYTE kPopupDrawCallOrig[] = { 0xE8, 0xEB, 0x1D, 0x03, 0x00 };
void InstallNativePopup()
{
    const BYTE oldLimit[]={0x3C,0x15}, oldSide[]={0x3C,0x0C};
    // The display patch can already have widened these three comparisons.
    const BYTE wideLimit[]={0x3C,0x3B},wideSide[]={0x3C,0x1E};
    if(!HookVerify(kPopupDrawCall,kPopupDrawCallOrig,5,"native command bar draw") ||
       (memcmp((void*)0x44CA47,wideLimit,2)&&!HookVerify(0x44CA47,oldLimit,2,"command bar view width")) ||
       (memcmp((void*)0x44CA4F,wideSide,2)&&!HookVerify(0x44CA4F,oldSide,2,"command bar drawing direction")) ||
       (memcmp((void*)0x44FF4A,wideSide,2)&&!HookVerify(0x44FF4A,oldSide,2,"command bar submenu direction"))) return;
    const BYTE limit[]={0x3C,(BYTE)(kViewCols-1)};
    const BYTE side[]={0x3C,(BYTE)((kViewCols+1)/2)};
    PatchWrite(0x44CA47,limit,2);
    PatchWrite(0x44CA4F,side,2);
    PatchWrite(0x44FF4A,side,2);
}

struct Commands
{
    int page;
    DWORD mask;
    int count;
};

int g_hoverSlot = -1;
bool g_pressed;

BYTE* PanelLevel(int level)
{
    return (BYTE*)(game::kPanelLevels + game::kPanelLevelSize * level);
}

bool OwnSelection()
{
    WORD first = SelectionFirst();
    return first && game::things[first].owner == *game::playerClan;
}

// OpenCommandPopup's per-unit state copies (see game.h), saved so a display-only evaluation
// leaves the game exactly as it was.
struct SavedCopies
{
    BYTE* where[0x800];
    BYTE value[0x800];
    int count;

    void Save()
    {
        count = 0;
        for (WORD id = SelectionFirst(); id && count < 0x800; id = SelectionNext(id))
        {
            const game::Thing& t = game::things[id];
            BYTE* p = nullptr;
            if (t.category == 2)
                p = (BYTE*)(game::kUnitExtCopy + t.ext * game::kUnitExtSize);
            else if (t.category == 3)
                p = (BYTE*)(game::kResExtCopy + t.ext * game::kResExtSize);
            if (p)
            {
                where[count] = p;
                value[count++] = *p;
            }
        }
    }

    void Restore()
    {
        for (int i = 0; i < count; ++i)
            *where[i] = value[i];
    }
} g_saved;

// The buttons the active level shows, or level 0 for the selection when no level exists yet
// (as the game computes it for a hotkey).
bool CurrentCommands(Commands* out)
{
    if (*game::panelDepth)
    {
        const BYTE* level = PanelLevel(*game::panelActive);
        out->page = *(WORD*)level;
        out->mask = *(DWORD*)(level + 2);
        out->count = *(WORD*)(level + 8);
        return out->mask != 0;
    }
    if (!OwnSelection())
        return false;
    BYTE panel[0xA0];
    memcpy(panel, (void*)0x4B60F0, sizeof(panel));
    g_saved.Save();
    bool ok = WatcomCall(game::fnOpenCommandPopup) != 0;
    if (ok)
    {
        const BYTE* level = PanelLevel(0);
        out->page = *(WORD*)level;
        out->mask = *(DWORD*)(level + 2);
        out->count = *(WORD*)(level + 8);
    }
    g_saved.Restore();
    memcpy((void*)0x4B60F0, panel, sizeof(panel));
    return ok && out->mask;
}

int BitOfSlot(DWORD mask, int slot)
{
    for (int bit = 0; bit < 32; ++bit)
        if ((mask >> bit) & 1 && slot-- == 0)
            return bit;
    return -1;
}

bool SlotAt(int x, int y, int* slot)
{
    x -= kGridX;
    y -= kGridY;
    if (x < 0 || y < 0 || x >= kGridW || y >= kGridH)
        return false;
    int col = x / (kSlot + kSlotGap), row = y / (kSlot + kSlotGap);
    if (x % (kSlot + kSlotGap) >= kSlot || y % (kSlot + kSlotGap) >= kSlot)
        return false;
    *slot = row * kCols + col;
    return true;
}

// ---- drawing into the canvas HUD strip

void DrawImage(DWORD res, DWORD frame, int x, int y)
{
    DWORD fn = game::fnDrawImage;
    __asm
    {
        push ebx
        mov eax, res
        mov edx, frame
        mov ebx, x
        mov ecx, y
        push 0
        call fn
        pop ebx
    }
}

// Command icons are drawn like the popup does (0x44CCBA): through DrawImage's second entry, which
// applies the frames' stored offset of (310, 230).
void DrawIcon(DWORD frame, int x, int y)
{
    DWORD fn = game::fnDrawImageOffset;
    x -= 0x136;
    y -= 0xE6;
    DWORD res = game::kCommandIcons;
    __asm
    {
        push ebx
        mov eax, res
        mov edx, frame
        mov ebx, x
        mov ecx, y
        push 0
        call fn
        pop ebx
    }
}

void FillRect(int x, int y, int w, int h, int color)
{
    DWORD fn = game::fnFillRect;
    __asm
    {
        push ebx
        mov eax, x
        mov edx, y
        mov ebx, w
        mov ecx, h
        push color
        call fn
        pop ebx
    }
}

int CanvasY(int screenY)
{
    return screenY - kHudTop + kHudY;
}

int SlotX(int slot)
{
    return kGridX + (slot % kCols) * (kSlot + kSlotGap);
}

int SlotY(int slot)
{
    return kGridY + (slot / kCols) * (kSlot + kSlotGap);
}

bool SingleUnitSelected()
{
    WORD cur = *game::curSelected;
    return cur && cur < 0x800;
}

bool TruckCargoShown()
{
    WORD id=*game::curSelected;
    return SingleUnitSelected() && game::things[id].category==3 &&
           (game::things[id].type==0 || game::things[id].type==2) && !*(const BYTE*)0x4B2658 && !HudSelectionShowsFaces();
}

const Piece& CargoPanel()
{
    const game::Thing& t=game::things[*game::curSelected];
    if(t.type!=2)return kTruckCargo;
    // Retain a fourth visible row for occupants loaded from older saves.
    if(t.ext<100 && *(const WORD*)(0x4E9800+t.ext*40+18))return kBioDiagram;
    return kCruiserCargo;
}

void AddBlock(const Piece& piece)
{
    g_blocks[g_blockCount++] = { piece.x, kHudTop + piece.y, piece.w, piece.h,
                                 kColumnX + piece.columnX, piece.columnY };
}

void UpdateBlocks()
{
    g_blockCount = 0;
    bool stats = SingleUnitSelected() && *(const BYTE*)0x4B2658 != 0;
    for (const Piece* piece : kPieces)
        AddBlock(stats && piece == &kUnitCard ? kUnitStats : *piece);
    if (SingleUnitSelected() && !HudSelectionShowsFaces())
    {
        if (!TruckCargoShown())
            AddBlock(stats ? kSpecialStats : kBioDiagram);
    }
}

// Background, plates and slot wells, painted straight into the locked canvas.
void PaintPanels(const Pixels& p)
{
    int top = kHudY;
    HudArtBackground(p, 0, top, kScreenW, kHudH);
    for (const Piece* piece : kPieces)
        if (piece->well)
            HudArtWell(p, piece->x, top + piece->y, piece->w, piece->h);
    HudArtWell(p, kInfoX, top + kInfoY, kInfoW, kInfoH);
    if (TruckCargoShown())
    {
        const Piece& cargo=CargoPanel();
        HudArtWell(p, cargo.x, top+cargo.y, cargo.w, cargo.h);
    }
    UnitStatsPaint(p, top);
    HudSelectionPaint(p, top);
    if (g_enabled)
        for (int slot = 0; slot < kSlots; ++slot)
        {
            int x = SlotX(slot), y = CanvasY(SlotY(slot));
            HudArtWell(p, x, y, kSlot, kSlot, slot == g_hoverSlot ? HudTone::Mid : HudTone::Well);
        }
}

bool PaintLocked()
{
    auto canvas = (IDirectDrawSurface*)CanvasSurface();
    DDSURFACEDESC desc = { sizeof(desc) };
    if (!canvas || FAILED(canvas->Lock(nullptr, &desc, DDLOCK_WAIT | DDLOCK_WRITEONLY, nullptr)))
        return false;
    PaintPanels({ (BYTE*)desc.lpSurface, desc.lPitch });
    canvas->Unlock(nullptr);
    return true;
}

#include "autocast-hud.h"

void DrawSlotContent(int slot, const Commands& commands)
{
    int bit = BitOfSlot(commands.mask, slot);
    if (bit < 0)
        return;
    int x = SlotX(slot), y = CanvasY(SlotY(slot));
    DWORD command = game::pageFirstButton[commands.page] + bit;
    DrawIcon(2 * command + (slot == g_hoverSlot ? 1 : 0), x + (kSlot - 24) / 2, y + (kSlot - 24) / 2);
    AutocastBorder(slot, commands, x, y);
    static bool labels=true,held=false; int toggle=VK_F5; MEMORY_BASIC_INFORMATION mem={}; if(VirtualQuery((void*)0x650200,&mem,sizeof(mem))&&mem.State==MEM_COMMIT&&!(mem.Protect&(PAGE_NOACCESS|PAGE_GUARD))){toggle=0;for(int k=1;k<256;++k)if(((BYTE*)0x650200)[k]==119){toggle=k;break;}} bool down=toggle&&(GetAsyncKeyState(toggle)&0x8000);if(down&&!held)labels=!labels;held=down; char key = labels?ControlsGridKey(slot):0;
    if (key)
    {
        char text[2] = { key, 0 };
        PrintAt(x + kSlot - 6, y + kSlot - 8, text);
    }
}

// Copies text without the hotkey markers ("<M>ove" -> "Move").
// What the game's status bar shows now, as the bar itself picks it (0x4171D4).
int PopupStatusKey()
{
    if (*game::panelMode != 2 || !*game::panelDepth || g_hoverSlot >= 0 ||
        *game::statusTimer != 0xFFFF || *game::playerRace >= 4)
        return 0;
    const int active = *game::panelActive;
    if (active >= 7 || active >= *game::panelDepth)
        return 0;
    const BYTE* level = PanelLevel(active);
    const int page = *(const WORD*)level;
    if (page >= 7)
        return 0;
    const DWORD mask = *(const DWORD*)(level + 2);
    // Native +6 stores the visible slot, rather than the command-mask bit.
    const int bit = BitOfSlot(mask, *(const WORD*)(level + 6));
    if (bit < 0 || bit >= 30)
        return 0;
    const DWORD command = game::pageFirstButton[page] + bit;
    const DWORD index = (game::raceLabelBase[*game::playerRace] + command) & 0x7FFFFFFF;
    const DWORD resource = *game::statusResource;
    // Only decorate the native popup's current hover message. Keep gameplay
    // messages intact. Hire uses a formatted name/price instead of a resource.
    if (resource ? (resource & 0x7FFFFFFF) != index : command != 0x12)
        return 0;
    return ControlsCommandKey(page, bit, mask);
}

void AppendShortcut(char* text, size_t size, int physicalKey)
{
    char key[48];
    ControlsKeyName(physicalKey, key, sizeof(key));
    const size_t n = strlen(text);
    if (*key && n < size)
        _snprintf_s(text + n, size - n, _TRUNCATE, "  [%s]", key);
}

// Spell-command labels use command IDs 50..69 on the spell page. Show the
// current mana cost in the same status line as the spell name and hotkey.
void AppendSpellManaCost(char* text, size_t size, const Commands& commands, int bit)
{
    if (commands.page != 2 || bit < 0)
        return;
    const int command = game::pageFirstButton[commands.page] + bit;
    if (command < 50 || command >= 70)
        return;
    const int spell = command - 50;
    int cost = *(const BYTE*)(0x4B63EE + spell * 18);
    // These two spells have custom effects with a fixed 20-mana charge.
    if (spell == 17 || spell == 19)
        cost = 20;
    const size_t n = strlen(text);
    if (n < size)
        _snprintf_s(text + n, size - n, _TRUNCATE, " (%d mana)", cost);
}

bool StatusMessage(char* out, size_t size)
{
    if (!*game::statusTimer)
        return false;
    const char* text = *game::statusResource
                           ? GameText(*game::statusResource)
                           : game::statusText;
    CopyPlain(text ? text : "", out, size);
    if (out[0])
        AppendShortcut(out, size, PopupStatusKey());
    return out[0] != 0;
}

// Marks a space the word wrap must not break at; printed as a space.
constexpr char kKeepTogether = '';

// Without a message: the selection by unit type, e.g. "3 Executioner, 2 Rogue".
void SelectionSummary(char* out, size_t size)
{
    int types[64] = {}, counts[64] = {}, kinds = 0;
    for (WORD id = SelectionFirst(); id; id = SelectionNext(id))
    {
        const game::Thing& t = game::things[id];
        if (t.category != 2 || t.owner != *game::playerClan)
            continue;
        int k = 0;
        while (k < kinds && types[k] != t.type)
            ++k;
        if (k == kinds && kinds < 64)
            types[kinds++] = t.type;
        if (k < kinds)
            ++counts[k];
    }
    out[0] = 0;
    size_t n = 0;
    for (int k = 0; k < kinds && n + 1 < size; ++k)
    {
        char name[64];
        CopyPlain(GameText(game::kUnitNameBase + types[k]), name, sizeof(name));
        for (char* c = name; *c; ++c)
            if (*c == ' ')
                *c = kKeepTogether;
        n += _snprintf_s(out + n, size - n, _TRUNCATE, "%s%d%c%s", k ? ",  " : "", counts[k], kKeepTogether, name);
    }
}

// Status message (or the selection summary) word-wrapped into the info well.
void DrawInfoText()
{
    char message[256];
    const char* autoHint=AutocastHoverText();
    if(autoHint)strcpy(message,autoHint);
    else if (!StatusMessage(message, sizeof(message)))
        SelectionSummary(message, sizeof(message));
    bool keep[sizeof(message)] = {};
    for (size_t i = 0; message[i]; ++i)
        if (message[i] == kKeepTogether)
        {
            message[i] = ' ';
            keep[i] = true;
        }
    int y = CanvasY(kHudTop + kInfoY) + 3;
    int lines = (CanvasY(kHudTop + kInfoY + kInfoH) - y) / kLineH;
    PrintWrapped(kInfoX + 5, y, kInfoW - 10, kLineH, lines, message, keep);
}

void DrawTruckCargoNames()
{
    if (!TruckCargoShown()) return;
    WORD vehicle=*game::curSelected;
    const game::Thing& t=game::things[vehicle];
    if (t.owner!=*game::playerClan || t.ext>=100) return;
    const BYTE* cargo=(const BYTE*)(0x4E9800+t.ext*40);
    const Piece& panel=CargoPanel();
    int saved[4];memcpy(saved,game::clipRect,sizeof(saved));
    const int clip[]={panel.x+3,panel.x+panel.w-4,
                      kHudY+panel.y+3,kHudY+panel.y+panel.h-4};
    memcpy(game::clipRect,clip,sizeof(clip));
    int row=0;
    for(int slot=0;slot<(t.type==0?5:4);++slot){
        WORD id=*(const WORD*)(cargo+(slot==4?26:12+slot*2));
        if(!id||id>=0x800) continue;
        const game::Thing& passenger=game::things[id];const char* name=nullptr;
        if(passenger.category==6&&passenger.type<=2)
            name=passenger.type==1?"Wood":passenger.type==2?"Crystal Shards":"Resources";
        else if(passenger.category==2&&passenger.ext<255&&*(const BYTE*)(0x4EA7A0+passenger.ext*120+43))
            name=(const char*)(0x4EA7A0+passenger.ext*120+43);
        else name=GameText(0x8000015A+passenger.type);
        if(name)PrintAt(panel.x+5,kHudY+panel.y+5+row++*kLineH,name);
    }
    memcpy(game::clipRect,saved,sizeof(saved));
}

void ShowLabel(const Commands& commands, int slot)
{
    int bit = BitOfSlot(commands.mask, slot);
    if (bit < 0)
        return;
    DWORD index = game::raceLabelBase[*game::playerRace] + game::pageFirstButton[commands.page] + bit;
    static char label[192];
    CopyPlain(GameText(0x80000000 | index), label, sizeof(label) - 52);
    AppendSpellManaCost(label, sizeof(label) - 16, commands, bit);
    AppendShortcut(label, sizeof(label), ControlsCommandKey(commands.page,bit,commands.mask));
    WatcomCall(game::fnSetStatusText, (DWORD)label, 0xFFFF);
}

// Presses a slot the way the game's hotkey handler does (0x47B7BB): open level 0 for the
// selection when needed, then press the button with the panel in popup mode.
void PressSlot(int slot)
{
    if (*game::panelMode >= 5)
        return;
    if (!*game::panelDepth)
    {
        if (!OwnSelection())
            return;
        if (*game::cursorHidden)
        {
            *game::panelMode = 1;
            WatcomCall(game::fnClosePopupLevel);
            *game::cursorHidden = 0;
            WatcomCall(game::fnShowCursor);
        }
        if (!WatcomCall(game::fnOpenCommandPopup))
            return;
    }
    const BYTE* level = PanelLevel(*game::panelActive);
    int bit = BitOfSlot(*(DWORD*)(level + 2), slot);
    if (bit < 0)
    {
        if (*game::panelMode < 2)
            WatcomCall(game::fnResetPanel);
        return;
    }
    *game::panelMode = 2;
    WatcomCall(game::fnPanelPressButton, bit, slot);
    WatcomCall(game::fnPopupClick, 0);
}
}  // namespace

void HudInstall(const char* iniPath)
{
    ControlsInstall(iniPath);
    g_enabled = GetPrivateProfileIntA("UI", "CommandGrid", 1, iniPath) != 0;
    InstallNativePopup();
    Log("hud: native right-click command bar and bottom HUD, command grid %s", g_enabled ? "on" : "off");
}

bool HudGridEnabled()
{
    return g_enabled;
}

const HudBlock* HudBlocks(int* count)
{
    *count = g_blockCount;
    return g_blocks;
}

void HudDraw()
{
    if (!HudArtPrepare())
        return;
    UpdateBlocks();
    if (!PaintLocked())
        return;

    int saved[4];
    memcpy(saved, game::clipRect, sizeof(saved));
    const int strip[4] = { 0, kScreenW - 1, kHudY, kHudY + kHudH - 1 };
    memcpy(game::clipRect, strip, sizeof(strip));
    DWORD oldFont = WatcomCall(game::fnSelectFont, game::kPanelFontBase + 4 * *game::playerRace);

    if (g_enabled)
    {
        Commands commands;
        if (CurrentCommands(&commands))
        {
            for (int slot = 0; slot < kSlots; ++slot)
                DrawSlotContent(slot, commands);
            if (g_hoverSlot >= 0)
                ShowLabel(commands, g_hoverSlot);
        }
    }
    AutocastPopupDraw();
    UnitStatsDraw(kHudY);
    DrawInfoText();
    DrawTruckCargoNames();
    HudSelectionDraw(kHudY);

    WatcomCall(game::fnSelectFont, oldFont);
    memcpy(game::clipRect, saved, sizeof(saved));
}

bool HudOnMouse(UINT msg, int x, int y)
{
    if(msg==WM_LBUTTONDOWN && y>=kHudTop) *(DWORD*)0x652064=0;
    if(g_enabled && AutocastMouse(msg,x,y)) return true;
    if (UnitStatsVisible() && x>=kUnitCard.x && x<kUnitCard.x+kUnitCard.w &&
        y>=kHudTop+kUnitCard.y && y<kHudTop+kUnitCard.y+kUnitCard.h &&
        (msg==WM_RBUTTONDOWN || msg==WM_RBUTTONUP || msg==WM_RBUTTONDBLCLK))
        return true;
    if (!g_enabled)
        return false;
    int slot;
    bool inGrid = SlotAt(x, y, &slot);
    if (msg == WM_MOUSEMOVE)
    {
        g_hoverSlot = inGrid ? slot : -1;
        return false;
    }
    if (!inGrid && HudSelectionClick(x, y, false, false))
    {
        if (msg == WM_LBUTTONUP)
            HudSelectionClick(x, y, (GetKeyState(((BYTE*)0x650300)[VK_SHIFT]) & 0x8000) != 0, true);
        return msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP || msg == WM_LBUTTONDBLCLK;
    }
    if (!inGrid && !(g_pressed && msg == WM_LBUTTONUP))
        return false;
    switch (msg)
    {
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        g_pressed = true;
        return true;
    case WM_LBUTTONUP:
        if (g_pressed && inGrid)
            PressSlot(slot);
        g_pressed = false;
        return true;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
        return true;
    }
    return false;
}
#ifdef CMDPAUSE_TEST
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestHud(){UpdateBlocks();}
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestPopupStatusKey(){return PopupStatusKey();}
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestAppendShortcut(char* text,int size,int key){AppendShortcut(text,size,key);}
#endif

// Grid shortcuts precede action translation, but never consume text entry or groups.
bool HudGridKey(UINT message, WPARAM key, LPARAM flags)
{
    if(!g_enabled || *(BYTE*)0x5440da || *game::currentScreenHandler!=game::fnInGameScreenHandler) return false;
    if(GetKeyState(VK_CONTROL)<0 || GetKeyState(VK_MENU)<0 || GetKeyState(VK_SHIFT)<0) return false;
    for(int slot=0;slot<kSlots;++slot) if(ControlsGridKey(slot) && key==(WPARAM)ControlsGridKey(slot)){
        if(message==WM_KEYDOWN){if(!(flags&0x40000000))PressSlot(slot);return true;}
        return message==WM_KEYUP;
    }
    return false;
}
