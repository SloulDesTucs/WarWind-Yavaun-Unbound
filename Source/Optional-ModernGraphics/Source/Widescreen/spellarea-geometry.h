#pragma once
// Native small tiles are 24 pixels. Vision spells operate on 2x2 big tiles.
// Tree Growth: 4537E4..45392A. Crumbling: 452E39..45309A.
// Seer/Clairvoyance: 455BE0..455D46, called with radius ten by vision effects.
struct SpellArea {
 int left,top,right,bottom,cellTiles;bool clippedCorners;
 int centerX,centerY;bool meteor;
 bool Contains(int x,int y)const {
  int size=192/cellTiles;
  if(x<0||y<0||x>=size||y>=size||x<left||x>right||y<top||y>bottom)return false;
  if(meteor){
   // 453C3D..453C9D chooses one of six rectangles only when the spell executes.
   // Preview their union: all possible impact tiles, without consuming RNG.
   const int dimensions[6]={2,3,4,5,7,9};
   for(int n=0;n<6;++n){int w=dimensions[n],h=dimensions[5-n];int l=centerX-w/2,t=centerY-h/2;
    if(x>=l&&x<l+w&&y>=t&&y<t+h)return true;}
   return false;
  }
  return !clippedCorners||!((x==left||x==right)&&(y==top||y==bottom));
 }
};
inline bool SpellAreaAt(int command,int x,int y,SpellArea& out){
 if(x<0||y<0||x>=192||y>=192)return false;
 if(command==63){out={x-4,y-4,x+4,y+4,1,false,x,y,true};return true;}
 if(command==55){out={x-3,y-3,x+3,y+3,1,false};return true;}
 if(command==61||command==56){int radius=command==61?2:3;out={x-radius,y-radius,x+radius,y+radius,1,false};return true;}
 if(command==50||command==65){
  int left=(x-10)/2,top=(y-10)/2,right=(x+11)/2,bottom=(y+11)/2;
  if(left<0)left=0;if(top<0)top=0;
  // Match native bounds before clipping drawable cells to the map.
  if(right>96)right=95;if(bottom>96)bottom=95;
  out={left,top,right,bottom,2,true};return true;
 }
 return false;
}

