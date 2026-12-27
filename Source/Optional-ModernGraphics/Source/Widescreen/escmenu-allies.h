// Included inside escmenu's namespace: uses its existing canvas and fonts.
#include "allyrequests-protocol.h"
constexpr int kTacticalMapSide=244,kTacticalWellH=kTacticalMapSide+10,kTacticalMapX=kGoalX+5,kTacticalMapY=kTop+5;
constexpr int kAllyX=kTacticalMapX+kTacticalMapSide+10,kAllyW=40;
BYTE g_tacticalMap[96*96];bool g_tacticalMapReady;
int g_allySelected,g_requestKind,g_allyTop;bool g_allyPopup,g_allyConsumeRelease;int g_targetX=-1,g_targetY=-1;
AllyRequestControl* AllyControl(){
 MEMORY_BASIC_INFORMATION m;if(!VirtualQuery((void*)0x652038,&m,sizeof(m))||m.State!=MEM_COMMIT||m.Protect&(PAGE_NOACCESS|PAGE_GUARD))return nullptr;
 auto p=*(AllyRequestControl**)0x652038;if(!p||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||m.Protect&(PAGE_NOACCESS|PAGE_GUARD)||(uintptr_t)p+sizeof(*p)>(uintptr_t)m.BaseAddress+m.RegionSize)return nullptr;
 return p->magic==0x41525757&&p->version==1&&p->enabled?p:nullptr;
}
// Community menus gain nine tile rows, centred vertically; campaign layout stays unchanged.
int AllyPanelExtra(){return AllyControl()?144:0;}
int AllyPanelYShift(){return -AllyPanelExtra()/2;}
int AllyChoices(int*choices){auto p=AllyControl();int n=0;if(p)for(int i=1;i<=8;++i)if(p->allies&(1u<<(i-1)))choices[n++]=i;return n;}
void AllySelection(){int choices[8],n=AllyChoices(choices);bool found=false;for(int i=0;i<n;++i)if(choices[i]==g_allySelected)found=true;if(!found)g_allySelected=n?choices[0]:0;if(!n)g_allyPopup=false;}
void AllyFlag(const Pixels&p,int x,int y,int player,const PlateTones&t){
 if(player<1||player>8)return;BYTE colour=*((BYTE*)0x4b3407+player-1);HudArtFill(p,x,y,kAllyW-26,11,colour);
}
constexpr int kRequestIconW=40,kRequestIconH=34,kRequestIconY=kTop+42;
int AllyIconX(int){return kAllyX;}
int AllyIconY(int i){return kRequestIconY+i*(kRequestIconH+8);}
bool AllyCanCancel(){auto p=AllyControl();return p&&(p->status==1||p->status==2)&&p->kind!=4;}
void AllyCancelLatest(){
 auto p=AllyControl();if(!AllyCanCancel())return;
 if(p->serial!=p->consumed){p->consumed=p->serial;p->status=8;p->assigned=0;}
 else{p->x=p->serial;p->kind=4;p->status=1;MemoryBarrier();++p->serial;}
 g_targetX=g_targetY=-1;g_allyPopup=false;
}
void PaintAllyPlates(int ox,int oy){
 if(!AllyControl())return;AllySelection();Pixels p;if(!LockCanvas(&p))return;auto t=HudPlateTones();
 PlateSunken(p,ox+kGoalX,oy+kTop,kGoalW,kTacticalWellH,t,t.well);
 if(g_tacticalMapReady)for(int y=0;y<kTacticalMapSide;++y)for(int x=0;x<kTacticalMapSide;++x)
  p.bits[(oy+kTacticalMapY+y)*p.pitch+ox+kTacticalMapX+x]=g_tacticalMap[(y*96/kTacticalMapSide)*96+x*96/kTacticalMapSide];
 if(g_targetX>=0){int x=ox+kTacticalMapX+g_targetX*kTacticalMapSide/192,y=oy+kTacticalMapY+g_targetY*kTacticalMapSide/192;HudArtFill(p,x-2,y,5,1,t.pale);HudArtFill(p,x,y-2,1,5,t.pale);}
 PlateRaised(p,ox+kAllyX,oy+kTop+5,kAllyW,22,t,t.mid,g_allyPopup);AllyFlag(p,ox+kAllyX+8,oy+kTop+10,g_allySelected,t);
 // A small drawn arrow, separate from the rectangular player-colour flag.
 for(int row=0;row<3;++row)HudArtFill(p,ox+kAllyX+kAllyW-14+row,oy+kTop+14+row,5-2*row,1,t.pale);
 for(int i=0;i<3;++i){bool selected=i<2&&g_requestKind==(i?2:0);PlateRaised(p,ox+AllyIconX(i),oy+AllyIconY(i),kRequestIconW,kRequestIconH,t,selected?t.dark:t.mid,selected);}
 UnlockCanvas();
}
const char* AllyStatus(){auto p=AllyControl();if(!p)return "";if(!p->allies)return "No allied players";
 switch(p->status){case 8:return "Latest request cancelled";case 1:return p->kind==4?"Cancellation queued until play resumes":"Queued - evaluated when play resumes";case 2:return "Ally accepted the request";case 3:return "That player is no longer allied";case 4:return "Requests currently support AI allies";case 5:return "Ally declined: too few available troops";case 6:return "Choose a point inside the map";case 7:return "Requests unavailable in this mode";}return "Choose a flag and icon, then click the map";
}
void PaintAllyText(int ox,int oy){
 if(!AllyControl())return;
 DrawAllyRequestIcon(68,g_requestKind==0,ox+AllyIconX(0)+8,oy+AllyIconY(0)+5);
 DrawAllyRequestIcon(67,g_requestKind==2,ox+AllyIconX(1)+8,oy+AllyIconY(1)+5);
 DrawAllyRequestIcon(2,AllyCanCancel(),ox+AllyIconX(2)+8,oy+AllyIconY(2)+5);
 PrintWrapped(ox+kGoalX,oy+kTop+kTacticalWellH+4,kGoalW,10,2,AllyStatus());
 if(g_allyPopup){int choices[8],count=AllyChoices(choices);if(g_allyTop>count-1)g_allyTop=0;int n=(std::min)(4,count-g_allyTop);Pixels p;if(LockCanvas(&p)){auto t=HudPlateTones();for(int i=0;i<n;++i){PlateRaised(p,ox+kAllyX,oy+kTop+27+i*18,kAllyW,18,t,t.mid,false);AllyFlag(p,ox+kAllyX+8,oy+kTop+30+i*18,choices[g_allyTop+i],t);}if(count>4){HudArtFill(p,ox+kAllyX+kAllyW-3,oy+kTop+27,2,n*18,t.dark);HudArtFill(p,ox+kAllyX+kAllyW-3,oy+kTop+27+g_allyTop*n*18/count,2,(std::max)(4,n*n*18/count),t.pale);}UnlockCanvas();}
 }
}
bool AllyMenuInput(UINT message,int x,int y){
 if(!Shown()||!AllyControl()){g_allyPopup=false;g_allyConsumeRelease=false;return false;}
 // Commit dropdown choices on press, then swallow their matching release.
 // Closing a popup must not expose the same gesture to the buttons underneath.
 if(message==WM_LBUTTONUP&&g_allyConsumeRelease){g_allyConsumeRelease=false;return true;}
 AllySelection();bool click=message==WM_LBUTTONUP;bool press=message==WM_LBUTTONDOWN;
 bool buttonEvent=message==WM_LBUTTONDOWN||message==WM_LBUTTONUP||message==WM_LBUTTONDBLCLK||message==WM_RBUTTONDOWN||message==WM_RBUTTONUP;
 int choices[8],count=AllyChoices(choices),n=(std::min)(4,(std::max)(0,count-g_allyTop));
 if(g_allyPopup&&x>=kAllyX&&x<kAllyX+kAllyW&&y>=kTop+27&&y<kTop+27+n*18){if(press||click){g_allySelected=choices[g_allyTop+(y-kTop-27)/18];g_allyPopup=false;g_allyConsumeRelease=press;*game::menuRedraw=1;}
  // Native mouse movement must run so its cursor erase/draw loop follows
  // CanvasSetScreenMouse. Only button events belong to the dropdown.
  return buttonEvent;}
 bool inside=x>=kGoalX&&x<kGoalX+kGoalW&&y>=kTop&&y<kTop+kTacticalWellH;
 if(!inside){if(click&&g_allyPopup){g_allyPopup=false;*game::menuRedraw=1;}return false;}
 if((press||click)&&x>=kAllyX&&y>=kTop+5&&y<kTop+27){g_allyPopup=count?!g_allyPopup:false;g_allyConsumeRelease=press;*game::menuRedraw=1;return true;}
 if(click){
  int icon=-1;for(int i=0;i<3;++i)if(x>=AllyIconX(i)&&x<AllyIconX(i)+kRequestIconW&&y>=AllyIconY(i)&&y<AllyIconY(i)+kRequestIconH)icon=i;
  if(icon>=0){if(icon==2)AllyCancelLatest();else g_requestKind=icon?2:0;g_allyPopup=false;}
  else if(x>=kTacticalMapX&&x<kTacticalMapX+kTacticalMapSide&&y>=kTacticalMapY&&y<kTacticalMapY+kTacticalMapSide&&g_tacticalMapReady&&g_allySelected){
   auto p=AllyControl();if(p&&p->serial==p->consumed){g_targetX=(x-kTacticalMapX)*192/kTacticalMapSide;g_targetY=(y-kTacticalMapY)*192/kTacticalMapSide;p->ally=g_allySelected;p->kind=g_requestKind;p->x=g_targetX;p->y=g_targetY;p->status=1;p->assigned=0;MemoryBarrier();p->serial=p->serial+1;}g_allyPopup=false;
  }*game::menuRedraw=1;
 }return message==WM_LBUTTONDOWN||message==WM_LBUTTONUP||message==WM_LBUTTONDBLCLK||message==WM_RBUTTONDOWN||message==WM_RBUTTONUP;
}

bool AllyMenuWheel(int delta){if(!Shown()||!AllyControl()||!g_allyPopup)return false;int choices[8],n=AllyChoices(choices);g_allyTop=(std::max)(0,(std::min)((std::max)(0,n-4),g_allyTop+(delta<0?1:-1)));*game::menuRedraw=1;return true;}
