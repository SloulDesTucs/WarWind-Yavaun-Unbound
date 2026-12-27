// Included inside hud.cpp's private namespace, after its drawing helpers.
int acPopupSpell=-1,acPopupSlot=-1;WORD acPopupActor;bool acLeft,acRight;int acHoverMode=-1;
AutocastState* AutocastShared(){
 MEMORY_BASIC_INFORMATION m={};if(!VirtualQuery((void*)0x652060,&m,sizeof(m))||m.State!=MEM_COMMIT||m.AllocationBase!=(void*)0x650000)return nullptr;
 auto*p=*(AutocastState**)0x652060;if(!p||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||m.Protect&(PAGE_NOACCESS|PAGE_GUARD)||p->magic!=0x41435757)return nullptr;
 p->enabled=1;return p;
}
bool AcKnown(WORD id,int spell){
 if(!id||id>=2048||spell<0||spell>=20)return false;const auto&t=game::things[id];
 if(!(*(const DWORD*)((const BYTE*)&t+16)&0x80)||t.category!=2||t.ext<1||t.ext>=255||t.owner!=*game::playerClan)return false;
 const BYTE*u=(BYTE*)(0x4ea7a0+t.ext*120);if(*(WORD*)u!=id||!*(WORD*)(u+16)||u[21]==2||u[21]==3)return false;
 int race=WatcomCall(0x42b3c0,id),first=AutocastFirst(race),bit=spell-first;
 return first>=0&&bit>=0&&bit<AutocastCount(race)&&(u[39]&(1u<<bit));
}
AutocastUnit* AcUnit(AutocastState*p,WORD id){
 const auto&t=game::things[id];auto&u=p->units[t.ext];
 if(u.actor!=id||u.type!=t.type||u.owner!=t.owner){u=AutocastUnit{};u.actor=id;u.type=t.type;u.owner=t.owner;}
 return &u;
}
int AcSpell(const Commands&c,int slot){int bit=BitOfSlot(c.mask,slot);return c.page==2&&bit>=0&&AutocastModes(bit)?bit:-1;}
unsigned AcSelectedModes(int spell){auto*p=AutocastShared();if(!p)return 0;unsigned modes=0;int guard=0;
 for(WORD id=SelectionFirst();id&&guard++<2048;id=SelectionNext(id))if(AcKnown(id,spell))modes|=AcUnit(p,id)->modes[spell];return modes;
}
void AcToggle(int spell,unsigned bit){auto*p=AutocastShared();if(!p||!(AutocastModes(spell)&bit))return;bool on=(AcSelectedModes(spell)&bit)==0;int guard=0;
 for(WORD id=SelectionFirst();id&&guard++<2048;id=SelectionNext(id))if(AcKnown(id,spell)){auto*u=AcUnit(p,id);if(on)u->modes[spell]|=bit;else u->modes[spell]&=~bit;}
}
void AcOutline(int x,int y,int size,bool active){
 int color=active?0x0a:0x08;FillRect(x,y,size,1,color);FillRect(x,y+size-1,size,1,color);FillRect(x,y,1,size,color);FillRect(x+size-1,y,1,size,color);
 if(!active)return;
 // A segmented geometric border and contrasting moving point.
 int period=4*(size-1),phase=(GetTickCount()/35)%period;
 for(int n=0;n<period;n+=1){int edge=n/(size-1),v=n%(size-1),px=edge==0?v:edge==1?size-1:edge==2?size-1-v:0,py=edge==0?0:edge==1?v:edge==2?size-1:size-1-v;
  if((n/4)&1)FillRect(x+px,y+py,1,1,0x0e);
  int distance=(n-phase+period)%period;if(distance<4)FillRect(x+px,y+py,1,1,0x0f);
 }
}
void AutocastBorder(int slot,const Commands&c,int x,int y){int spell=AcSpell(c,slot);if(spell>=0&&AcSelectedModes(spell))AcOutline(x+1,y+1,kSlot-2,true);}
void AcClose(){if(acPopupSpell>=0){acPopupSpell=acPopupSlot=-1;acHoverMode=-1;}}
int AcPopupX(){int x=SlotX(acPopupSlot)-38;return x<0?0:x>kScreenW-110?kScreenW-110:x;}
int AcPopupY(){return kHudTop-38;}
bool AcPopupValid(){if(acPopupSpell<0)return false;Commands c;if(acPopupActor!=SelectionFirst()||!CurrentCommands(&c)||AcSpell(c,acPopupSlot)!=acPopupSpell||!AcKnown(acPopupActor,acPopupSpell)){AcClose();return false;}return true;}
const char* AutocastHoverText(){
 if(!AcPopupValid()||acHoverMode<0||acHoverMode>=3)return nullptr;
 static const char* labels[]={"Auto-cast on self.","Auto-cast on military units.","Auto-cast on worker units."};return labels[acHoverMode];
}
void AutocastPopupDraw(){
 AutocastShared();if(!AcPopupValid())return;
 int old[4];memcpy(old,game::clipRect,sizeof(old));int clip[]={0,kCanvasW-1,0,kCanvasH-1};memcpy(game::clipRect,clip,sizeof(clip));
 int x=kScreenW+8,y=kHudY+8;unsigned modes=AcSelectedModes(acPopupSpell);const int icons[]={61,67,74};
 for(int i=0;i<3;++i){bool allowed=AutocastModes(acPopupSpell)&(1u<<i);FillRect(x+i*38,y,34,34,allowed?0x08:0x00);DrawIcon(2*icons[i],x+i*38+5,y+5);AcOutline(x+i*38,y,34,modes&(1u<<i));if(!allowed)FillRect(x+i*38+5,y+29,24,2,0x04);}
 memcpy(game::clipRect,old,sizeof(old));
 // Compose this offscreen scratch well above the spell grid. Never paint
 // into the map cache: closing or scrolling leaves no trails.
 if(g_blockCount<8)g_blocks[g_blockCount++]={AcPopupX(),AcPopupY(),110,34,x,y};
}
bool AutocastMouse(UINT msg,int x,int y){
 if(msg==WM_LBUTTONUP&&acLeft){acLeft=false;return true;}if(msg==WM_RBUTTONUP&&acRight){acRight=false;return true;}
 if(msg==WM_KILLFOCUS){AcClose();acLeft=acRight=false;return false;}
 if(!AutocastShared())return false;
 if(AcPopupValid()){
  int dx=x-AcPopupX(),dy=y-AcPopupY();bool inside=dx>=0&&dx<110&&dy>=0&&dy<34;
  if(msg==WM_MOUSEMOVE)acHoverMode=inside&&dx%38<34?dx/38:-1;
  if(inside){if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK){int mode=dx/38;if(dx%38<34&&mode<3)AcToggle(acPopupSpell,1u<<mode);acLeft=true;AcClose();}return msg!=WM_MOUSEMOVE;}
  if(msg==WM_LBUTTONDOWN||msg==WM_RBUTTONDOWN)AcClose();
 }
 int slot;Commands c;if((msg==WM_RBUTTONDOWN||msg==WM_RBUTTONDBLCLK)&&SlotAt(x,y,&slot)&&CurrentCommands(&c)){
  int spell=AcSpell(c,slot);WORD id=SelectionFirst();if(spell<0||!AcKnown(id,spell))return false;
  acRight=true;if(AutocastHostile(spell))AcToggle(spell,2);else if(spell==17)AcToggle(spell,1);else{acPopupSpell=spell;acPopupSlot=slot;acPopupActor=id;acHoverMode=-1;}return true;
 }
 return false;
}
