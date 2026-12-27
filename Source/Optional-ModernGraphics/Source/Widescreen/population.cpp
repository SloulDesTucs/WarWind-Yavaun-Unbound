#include "compat.h"
#include "population.h"
#include "game.h"
#include "hudart.h"
#include "fx.h"
#include "layout.h"
#include <stdio.h>
#include <string.h>

bool PopulationValues(int* current,int* capacity) {
    const int clan=*game::playerClan;
    if(clan<1 || clan>8)return false;
    const BYTE* record=(const BYTE*)(0x5440F8+(clan-1)*257);
    const int race=record[0x2A];
    if(race>3)return false;
    // Native 0x42BC5C tests floor(current / capacityPerHouse) >= houses.
    // These are live recruited units, not the cumulative units-created counter
    // at +0x96 or the unhired candidates waiting in Inns.
    *current=*(const WORD*)(record+0x98);
    *capacity=record[0x3E] * *(const WORD*)(0x4B47E4+race*2);
    return true;
}

namespace {
// Small screen-space font: stays sharp at the same scale as the portrait bar.
const char glyphs[]="Population limit: /0123456789";
const BYTE rows[][7]={
 {30,17,17,30,16,16,16}, // P
 {0,0,14,17,17,17,14}, {0,0,30,17,30,16,16},
 {0,0,17,17,17,19,13}, {12,4,4,4,4,4,14},
 {0,0,14,1,15,17,15}, {4,4,14,4,4,5,2},
 {4,0,12,4,4,4,14}, {0,0,14,17,17,17,14},
 {0,0,30,17,17,17,17}, {0,0,0,0,0,0,0},
 {12,4,4,4,4,4,14}, {4,0,12,4,4,4,14},
 {0,0,26,21,21,21,21}, {4,0,12,4,4,4,14},
 {4,4,14,4,4,5,2}, {0,4,4,0,4,4,0},
 {0,0,0,0,0,0,0}, {1,2,2,4,8,8,16},
 {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
 {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
 {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
 {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}
};
static_assert(sizeof(rows)/sizeof(rows[0])==sizeof(glyphs)-1,"font glyph count");
}
void PopulationDraw(BYTE* pixels,int pitch,int x,int y) {
    int current,capacity;
    if(!PopulationValues(&current,&capacity))return;
    char text[64];snprintf(text,sizeof(text),"Population limit: %d/%d",current,capacity);
    const int width=(int)strlen(text)*6+3,height=11;
    if(x<0 || y<0 || x+width>layout::kScreenW || y+height>layout::kScreenH)return;
    // Match the HUD's palette; the FX mask prevents map lighting/fog from
    // changing the text or its opaque backing.
    const BYTE color=HudColor(HudTone::Pale),back=HudColor(HudTone::Well);
    for(int row=0;row<height;++row)memset(pixels+(y+row)*pitch+x,back,width);
    for(int n=0;text[n];++n){
        const char* glyph=strchr(glyphs,text[n]);
        if(!glyph)continue;
        for(int row=0;row<7;++row)for(int col=0;col<5;++col)
            if(rows[glyph-glyphs][row]&(16>>col))pixels[(y+row+2)*pitch+x+n*6+2+col]=color;
    }
    WideFxMarkScreenUi(x,y,width,height);
}
#ifdef CMDPAUSE_TEST
extern "C" __declspec(dllexport) int __cdecl CmdPauseTestPopulation(int* current,int* cap){return PopulationValues(current,cap);}
extern "C" __declspec(dllexport) void __cdecl CmdPauseTestPopulationDraw(BYTE* pixels,int pitch,int x,int y){PopulationDraw(pixels,pitch,x,y);}
#endif
