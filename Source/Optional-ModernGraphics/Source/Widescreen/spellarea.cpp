#include "compat.h"
#include "spellarea.h"
#include "spellarea-geometry.h"
#include "canvas.h"
#include "fx.h"
#include "game.h"
#include "hudart.h"
#include "layout.h"
#include "saveload.h"
#include <string.h>
using namespace layout;
namespace {
void HLine(BYTE* bits,int pitch,int x,int y,int length,BYTE color){
 int end=WinMin(x+length,kScreenViewW);x=WinMax(x,0);
 if(y<0||y>=kScreenViewH||end<=x)return;
 memset(bits+y*pitch+x,color,end-x);WideFxMarkScreenUi(x,y,end-x,1);
}
void VLine(BYTE* bits,int pitch,int x,int y,int length,BYTE color){
 int end=WinMin(y+length,kScreenViewH);y=WinMax(y,0);
 if(x<0||x>=kScreenViewW||end<=y)return;
 for(int row=y;row<end;++row)bits[row*pitch+x]=color;
 WideFxMarkScreenUi(x,y,1,end-y);
}
}
void SpellAreaDraw(BYTE* bits,int pitch,int shownX,int shownY){
 if(*game::currentScreenHandler!=game::fnInGameScreenHandler||*game::modalDialog||*game::endScreen||SaveLoadActive()||*game::panelMode!=5)return;
 int id=*game::firstSelected;if(id<=0||id>=2048||game::things[id].category!=2||game::things[id].owner!=*game::playerClan)return;
 int mx,my;CanvasScreenMouse(&mx,&my);
 if(mx<0||my<0||mx>=kScreenViewW||my>=kScreenViewH)return;
 int originX=*game::smallStartX*kTile+shownX,originY=*game::smallStartY*kTile+shownY;
 SpellArea area;if(!SpellAreaAt(*game::pendingCmd,(mx+originX)/kTile,(my+originY)/kTile,area))return;
 int cell=area.cellTiles*kTile;BYTE pale=HudColor(HudTone::Pale),dark=HudColor(HudTone::Dark);
 for(int y=area.top;y<=area.bottom;++y)for(int x=area.left;x<=area.right;++x){
  if(!area.Contains(x,y))continue;int sx=x*cell-originX,sy=y*cell-originY;
  if(!area.Contains(x,y-1)){HLine(bits,pitch,sx,sy,cell,dark);HLine(bits,pitch,sx,sy+1,cell,pale);}
  if(!area.Contains(x,y+1)){HLine(bits,pitch,sx,sy+cell-1,cell,dark);HLine(bits,pitch,sx,sy+cell-2,cell,pale);}
  if(!area.Contains(x-1,y)){VLine(bits,pitch,sx,sy,cell,dark);VLine(bits,pitch,sx+1,sy,cell,pale);}
  if(!area.Contains(x+1,y)){VLine(bits,pitch,sx+cell-1,sy,cell,dark);VLine(bits,pitch,sx+cell-2,sy,cell,pale);}
 }
}
