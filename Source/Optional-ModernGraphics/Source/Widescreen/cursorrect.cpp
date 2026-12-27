#include "compat.h"
#include "cursorrect.h"

#include <string.h>
#include <ddraw.h>

#include "canvas.h"
#include "fx.h"
#include "game.h"
#include "../hook.h"
#include "input.h"
#include "layout.h"
#include "log.h"

using namespace layout;

namespace
{
// DrawGameFrame: DrawRectOutline(left, top, right, bottom, thickness, colour) of the rectangle
// InGameMouseTick left at 0x4C2DB0 (canvas coordinates), while dragging or placing.
constexpr DWORD kOutlineCall = 0x41ABD3;
const BYTE kOutlineCallOrig[] = { 0xE8, 0xB0, 0x9C, 0xFF, 0xFF };   // call 414888h
DWORD g_drawRectOutline = 0x414888;

struct Recorded
{
    bool valid;
    bool placement;          // footprint snapped to tiles, else the box-selection drag
    int left, top, right, bottom;
    BYTE color;
    int mouseX, mouseY;      // canvas mouse position the game computed the rectangle from
} g_rect;

bool __cdecl Record(const int* args)
{
    if (!CanvasActive())
        return false;
    g_rect.valid = true;
    g_rect.placement = *game::cursorHidden != 0;
    g_rect.left = args[0];
    g_rect.top = args[1];
    g_rect.right = args[2];
    g_rect.bottom = args[3];
    g_rect.color = (BYTE)args[5];
    g_rect.mouseX = *game::mouseX;
    g_rect.mouseY = *game::mouseY;
    return true;
}

// Replaces the call: records the six stack arguments (ret 18h like the original), or draws when
// the canvas is not attached.
__declspec(naked) void OutlineThunk()
{
    __asm
    {
        pushad
        lea eax, [esp + 36]
        push eax
        call Record
        add esp, 4
        test al, al
        popad
        jz draw
        ret 18h
    draw:
        jmp dword ptr [g_drawRectOutline]
    }
}

int TileFloor(int v)
{
    return (v >= 0 ? v : v - (kTile - 1)) / kTile * kTile;
}

void Span(BYTE* bits, int pitch, int y, int x0, int x1, BYTE color)
{
    x0 = WinMax(x0, 0);
    x1 = WinMin(x1, kScreenViewW - 1);
    if (y < 0 || y >= kScreenViewH || x1 < x0)
        return;
    memset(bits + y * pitch + x0, color, x1 - x0 + 1);
    WideFxMarkScreenUi(x0, y, x1 - x0 + 1, 1);
}

void Column(BYTE* bits, int pitch, int x, int y0, int y1, BYTE color)
{
    y0 = WinMax(y0, 0);
    y1 = WinMin(y1, kScreenViewH - 1);
    if (x < 0 || x >= kScreenViewW || y1 < y0)
        return;
    for (int y = y0; y <= y1; ++y)
        bits[y * pitch + x] = color;
    WideFxMarkScreenUi(x, y0, 1, y1 - y0 + 1);
}

void* tacticsCursorOriginal;
int TacticsCursorMode(){MEMORY_BASIC_INFORMATION info={};if(!CanvasActive()||*game::currentScreenHandler!=game::fnInGameScreenHandler||*game::modalDialog||*game::endScreen||*(DWORD*)0x652000)return 0;
 if(!VirtualQuery((void*)0x652064,&info,sizeof(info))||info.State!=MEM_COMMIT||info.AllocationBase!=(void*)0x650000)return 0;int m=*(int*)0x652064;return m==1||m==2?m:0;}
#include "tactics-shape.h"

BYTE TacticsColour(const PALETTEENTRY*p,int r,int g,int b){int best=0x7fffffff,index=0;for(int i=0;i<256;++i){int dr=p[i].peRed-r,dg=p[i].peGreen-g,db=p[i].peBlue-b,d=dr*dr+dg*dg+db*db;if(d<best){best=d;index=i;}}return(BYTE)index;}
bool TacticsCursorDraw(void*surface){int mode=TacticsCursorMode(),mx,my;if(!mode)return false;CanvasScreenMouse(&mx,&my);if(mx<0||my<0||mx>=kScreenViewW||my>=kScreenViewH)return false;
 auto*back=(IDirectDrawSurface*)surface;if(!back)return false;DDSURFACEDESC desc={sizeof(desc)};if(FAILED(back->Lock(nullptr,&desc,DDLOCK_WAIT,nullptr)))return false;
 if(desc.ddpfPixelFormat.dwRGBBitCount!=8){back->Unlock(nullptr);return false;}PALETTEENTRY palette[256]={};IDirectDrawPalette*pal=nullptr;BYTE fill=1,edge=9,point=15;if(FAILED(back->GetPalette(&pal))&&*game::lpPrimary)((IDirectDrawSurface*)*game::lpPrimary)->GetPalette(&pal);if(pal){if(SUCCEEDED(pal->GetEntries(0,0,256,palette))){fill=TacticsColour(palette,12,30,85);edge=TacticsColour(palette,35,105,185);point=TacticsColour(palette,125,225,255);}pal->Release();}
 int bx[180],by[180],count=0,w=TacticsCursorWidth(mode);mx-=TacticsHotspotX(mode);my-=TacticsHotspotY(mode);for(int y=0;y<TacticsCursorHeight();++y)for(int x=0;x<w;++x)if(TacticsShape(mode,x,y)&&(!TacticsShape(mode,x-1,y)||!TacticsShape(mode,x+1,y)||!TacticsShape(mode,x,y-1)||!TacticsShape(mode,x,y+1))){if(count<180){bx[count]=x;by[count++]=y;}}
 // Trace boundaries geometrically so the contrasting head travels along the border.
 for(int i=1;i<count;++i){int pick=i,best=0x7fffffff;for(int j=i;j<count;++j){int dx=bx[j]-bx[i-1],dy=by[j]-by[i-1],d=dx*dx+dy*dy;if(d<best){best=d;pick=j;}}int x=bx[i],y=by[i];bx[i]=bx[pick];by[i]=by[pick];bx[pick]=x;by[pick]=y;}
 int phase=count?(GetTickCount()/35)%count:0;BYTE*bits=(BYTE*)desc.lpSurface;for(int y=0;y<TacticsCursorHeight();++y)for(int x=0;x<w;++x)if(TacticsShape(mode,x,y)){int sx=mx+x,sy=my+y;if(sx>=0&&sy>=0&&sx<(int)desc.dwWidth&&sy<(int)desc.dwHeight)bits[sy*desc.lPitch+sx]=fill;}
 for(int i=0;i<count;++i){int sx=mx+bx[i],sy=my+by[i];if(sx>=0&&sy>=0&&sx<(int)desc.dwWidth&&sy<(int)desc.dwHeight)bits[sy*desc.lPitch+sx]=((i-phase+count)%count<4)?point:edge;}
 back->Unlock(nullptr);return true;
}
__declspec(naked) void TacticsCursorThunk(){__asm{
 pushfd
 pushad
 push eax
 call TacticsCursorDraw
 add esp,4
 test al,al
 jz nativeTacticsCursor
 popad
 popfd
 ret
 nativeTacticsCursor:
 popad
 popfd
 jmp dword ptr [tacticsCursorOriginal]
}}
}  // namespace

void CursorRectInstall()
{
    if (!HookVerify(kOutlineCall, kOutlineCallOrig, sizeof(kOutlineCallOrig), "cursor rect"))
        return;
    HookCall(kOutlineCall, OutlineThunk);
    const BYTE cursorPrologue[]={0x53,0x51,0x56,0x89,0xc3};
    tacticsCursorOriginal=HookDetour(0x413e30,cursorPrologue,5,TacticsCursorThunk,"Guard/Patrol cursor");
    Log("cursor rect: drag box and placement footprint drawn at present rate");
}

void CursorRectFrameStart()
{
    g_rect.valid = false;
}

void CursorRectDraw(BYTE* bits, int pitch, int shownX, int shownY)
{
    if (!g_rect.valid)
        return;
    int mx, my;
    CanvasScreenMouse(&mx, &my);
    bool onMap = mx >= 0 && mx < kScreenViewW && my >= 0 && my < kScreenViewH;
    int left = g_rect.left - shownX, top = g_rect.top - shownY;
    int right = g_rect.right - shownX, bottom = g_rect.bottom - shownY;
    if (g_rect.placement)
    {
        if (!*game::cursorHidden)
            return;
        if (onMap)
        {
            int dx = TileFloor(mx + shownX) - TileFloor(g_rect.mouseX);
            int dy = TileFloor(my + shownY) - TileFloor(g_rect.mouseY);
            left += dx;
            right += dx;
            top += dy;
            bottom += dy;
        }
    }
    else
    {
        if (!InputBoxSelecting())
            return;
        left = *game::dragAnchorX - shownX;
        top = *game::dragAnchorY - shownY;
        right = WinMin(WinMax(mx, 0), kScreenViewW - 1);
        bottom = WinMin(WinMax(my, 0), kScreenViewH - 1);
    }
    if (left == right || top == bottom)
        return;
    int x0 = WinMin(left, right), x1 = WinMax(left, right);
    int y0 = WinMin(top, bottom), y1 = WinMax(top, bottom);
    Span(bits, pitch, y0, x0, x1, g_rect.color);
    Span(bits, pitch, y1, x0, x1, g_rect.color);
    Column(bits, pitch, x0, y0, y1, g_rect.color);
    Column(bits, pitch, x1, y0, y1, g_rect.color);
}
