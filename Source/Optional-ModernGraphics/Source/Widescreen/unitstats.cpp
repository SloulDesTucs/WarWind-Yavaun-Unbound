#include "compat.h"
#include "unitstats.h"
#include "game.h"
#include "gametext.h"
#include "hudart.h"
#include "../hook.h"
#include <stdio.h>
namespace {
using U8=BYTE;
static WORD Word(const U8* p,int offset){return *(const WORD*)(p+offset);}
static U8* Thing(int id){return (U8*)(0x5044a0+id*124);}
static U8* Unit(int id){return (U8*)(0x4ea7a0+Word(Thing(id),2)*120);}
static U8* Truck(int id){return (U8*)(0x4e9800+Word(Thing(id),2)*40);}
#include "../../../PreciseStatValues.h"
constexpr int x=530,y=10,w=292,h=108,col=146,line=12;
void Value(int id,int kind,char* out){
 if(*(DWORD*)0x65205c && PreciseStatValue(id,kind,out))return;
 DWORD resource;
 if(kind<2){int level=WatcomCall(0x42b0d4,kind,id);resource=0x800003c1+level;}
 else if(kind==2){int level=WatcomCall(0x42b02c,id);resource=0x800003b7+level;}
 else resource=0x800003bc+(Unit(id)[30]>4?4:Unit(id)[30]);
 CopyPlain(GameText(resource),out,48);
}
void Pair(int left,int top,const char* label,const char* value){
 PrintClipped(left,top,label,col-12);
 PrintClipped(left,top+line,value,col-12);
}
int ManaMaximum(int id){
 int type=Thing(id)[0],owner=Thing(id)[24];
 int maximum=*(U8*)(0x4b3c38+type*32+18);
 // Yavaun Unbound grants 20 base mana to formerly zero-mana Shama'Li
 // combatants. The native type table still contains zero for these types.
 if(!maximum&&owner>=1&&owner<=8&&*(U8*)(0x544122+(owner-1)*257)==3&&
    (type==45||type==46||type==48||type==49||type==60||type==70))maximum=20;
 return maximum;
}
}
bool UnitStatsVisible(){
 int id=*game::curSelected;
 return id>0&&id<2048&&Thing(id)[1]==2&&Thing(id)[0]<=70&&Word(Thing(id),2)<255&&Word(Unit(id),0)==id;
}
void UnitStatsPrepare(){
 // Called before native column drawing: keep portrait and body upgrades, even
 // after a legacy portrait right-click or a previous vehicle statistics view.
 if(UnitStatsVisible())*(BYTE*)0x4b2658=0;
}
void UnitStatsPaint(const Pixels& p,int top){if(UnitStatsVisible())HudArtWell(p,x,top+y,w,h);}
void UnitStatsDraw(int top){
 if(!UnitStatsVisible())return;
 const int id=*game::curSelected;char value[48],row[96];
 for(int kind=0;kind<2;++kind){
  Value(id,kind,value);
  snprintf(row,sizeof(row),"%s %s",GameText(0x8000040f+kind),value);
  PrintClipped(x+6,top+y+5+kind*12,row,col-12);
 }
 U8* definition=(U8*)(0x4b3c38+Thing(id)[0]*32);
 snprintf(row,sizeof(row),"Accuracy: %+d%%",(signed char)definition[11]);
 PrintClipped(x+6,top+y+29,row,col-12);
 snprintf(row,sizeof(row),"Evasion: %+d%%",(signed char)definition[12]);
 PrintClipped(x+6,top+y+41,row,col-12);
 Value(id,2,value);snprintf(row,sizeof(row),"%s %s",GameText(0x80000411),value);
 PrintClipped(x+6,top+y+73,row,col-12);
 snprintf(row,sizeof(row),"Movement speed: %u",Unit(id)[29]);PrintClipped(x+6,top+y+87,row,col-12);
 const int right=x+col+6;
 int healthRegenHundredths=0,owner=Thing(id)[24];
 if(owner>=1&&owner<=8){int race=*(U8*)(0x544122+(owner-1)*257);healthRegenHundredths=race==1?150:(race==0||race==2||race==3?15:0);}
 if(Thing(id)[27]==5)healthRegenHundredths+=300; // Regenerative Touch adds three native HP per normal interval.
 char regenText[16];if(healthRegenHundredths%100)snprintf(regenText,sizeof(regenText),"%d.%02d",healthRegenHundredths/100,healthRegenHundredths%100);else snprintf(regenText,sizeof(regenText),"%d",healthRegenHundredths/100);
 snprintf(value,sizeof(value),"Health: %u/%u (%s)",Word(Unit(id),16),Word(definition,1),regenText);
 PrintClipped(right,top+y+5,value,col-12);
 snprintf(value,sizeof(value),"Mana: %u/%u",Unit(id)[18],ManaMaximum(id));
 PrintClipped(right,top+y+17,value,col-12);
 Value(id,3,value);Pair(right,top+y+39,GameText(0x80000413),value);
 Pair(right,top+y+79,GameText(0x80000412),GameText(0x800003c9+*(BYTE*)(0x4b4798+Thing(id)[0])));

}

