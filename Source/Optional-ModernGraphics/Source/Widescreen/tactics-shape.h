#pragma once
bool TacticsOriginalShape(int mode,int x,int y){
 if(mode==1)return y>=0&&y<25&&x>=y/2&&x<=24-y/2;
 bool left=(y<7&&x>=7-y&&x<=7+y)||(y>=7&&y<25&&x>=4&&x<=10);
 int v=24-y;bool right=(v<7&&x>=24-v&&x<=24+v)||(v>=7&&v<25&&x>=21&&x<=27);return y>=0&&y<25&&(left||right);
}

inline int TacticsCursorWidth(int mode){return mode==1?17:22;}
inline int TacticsCursorHeight(){return 17;}
inline int TacticsHotspotX(int mode){return mode==1?8:0;}
inline int TacticsHotspotY(int mode){return mode==1?8:0;}
bool TacticsShape(int mode,int x,int y){int w=TacticsCursorWidth(mode);if(x<0||x>=w||y<0||y>=17)return false;if(mode==1)return TacticsOriginalShape(mode,x*24/(w-1),y*24/16);
 // Build both arrows from the same pixel shape, rotated exactly 180 degrees.
 if(x>=13){x=21-x;y=16-y;}
 return x<=8&&((y<5&&x>=4-y&&x<=4+y)||(y>=5&&x>=3&&x<=5));}
