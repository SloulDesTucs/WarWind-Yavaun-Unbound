#include "compat.h"
#include "convoyhud.h"
#include "convoyhud-protocol.h"
#include "game.h"
#include "saveload.h"
#include "hudart.h"
#include "fx.h"
#include "layout.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>
namespace {
bool Readable(const void* p,size_t n){MEMORY_BASIC_INFORMATION m;return p&&VirtualQuery(p,&m,sizeof(m))&&m.State==MEM_COMMIT&&!(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))&&(uintptr_t)p>=(uintptr_t)m.BaseAddress&&(uintptr_t)p-(uintptr_t)m.BaseAddress<=m.RegionSize&&n<=m.RegionSize-((uintptr_t)p-(uintptr_t)m.BaseAddress);}
constexpr int kGap=18,kHeight=11,kX=10;
const char glyphs[]="Kil Count:0123456789";
const BYTE rows[][7]={
 {17,18,20,24,20,18,17}, {4,0,12,4,4,4,14}, {12,4,4,4,4,4,14},
 {0,0,0,0,0,0,0}, {14,17,16,16,16,17,14}, {0,0,14,17,17,17,14},
 {0,0,17,17,17,19,13}, {0,0,30,17,17,17,17}, {4,4,14,4,4,5,2},
 {0,4,4,0,4,4,0},
 {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}
};
static_assert(sizeof(rows)/sizeof(rows[0])==sizeof(glyphs)-1,"convoy font count");
bool HasRoom(int portraitTop){return portraitTop>=40&&portraitTop<=layout::kScreenViewH;}
}
bool ConvoyHudValues(int* lost){
 if(*game::currentScreenHandler!=game::fnInGameScreenHandler||*game::modalDialog||*game::endScreen||SaveLoadActive()||*(DWORD*)0x4b66ec!=1||*(DWORD*)0x612550!=1)return false;
 if(!Readable((void*)0x65203c,sizeof(void*)))return false;
 auto p=*(ConvoyHudState**)0x65203c;
 if(!Readable(p,sizeof(*p))||p->magic!=0x48435657||p->version!=1||!Readable(p->enabled,sizeof(bool))||!Readable(p->mode,sizeof(int))||!Readable(p->lost,sizeof(int))||!*p->enabled||*p->mode!=1)return false;
 int value=*p->lost;if(value<0||value>500)return false;*lost=value;return true;
}
int ConvoyHudChatTop(int portraitTop){int lost;return (std::max)(0,portraitTop-22-(HasRoom(portraitTop)&&ConvoyHudValues(&lost)?kGap:0));}
void ConvoyHudDraw(BYTE* pixels,int pitch,int portraitTop){
 int lost;if(!HasRoom(portraitTop)||!ConvoyHudValues(&lost))return;
 char text[32];snprintf(text,sizeof(text),"Kill Count: %d",lost);
 const int width=(int)strlen(text)*6+3,y=portraitTop-kGap;
 if(!pixels||pitch<layout::kScreenW||y<0||y+kHeight>layout::kScreenViewH||kX+width>layout::kScreenW)return;
 BYTE color=HudColor(HudTone::Pale),back=HudColor(HudTone::Well);
 for(int row=0;row<kHeight;++row)memset(pixels+(y+row)*pitch+kX,back,width);
 for(int n=0;text[n];++n){const char*g=strchr(glyphs,text[n]);if(!g)continue;for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(rows[g-glyphs][row]&(16>>col))pixels[(y+row+2)*pitch+kX+n*6+2+col]=color;}
 WideFxMarkScreenUi(kX,y,width,kHeight);
}
