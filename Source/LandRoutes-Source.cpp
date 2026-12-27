// War Wind 1.13: complete unit and vehicle routes, including collision recalculation.
// Campaign/offline only. Native collision handling, commands and path-node ownership
// remain in the game. Both route entry points share this solver and scratch space.
// Build as a freestanding PE, then relocate its HIGHLOW entries in the launcher.
// No external runtime library is loaded into the game.
// Uses native footprint-specific bitmaps; the game still handles local movement and collisions.
typedef unsigned char U8;typedef unsigned short U16;typedef unsigned U32;
struct Point{short x,y;};
#include "Forcefield-Policy.h"
static U16 parents[36864],frontier[36864];
static U8 terrain[4608];
static bool Pass(const U8* bits,int x,int y){return (unsigned)x<192&&(unsigned)y<192&&(bits[(y*192+x)>>3]&(128>>((y*192+x)&7)));}
static int Route(const U8* bits,int sx,int sy,int tx,int ty,U16* parent,U16* queue){
 if(!Pass(bits,sx,sy))return 0;
 bool nearby=!Pass(bits,tx,ty);int best=-1,bestDistance=999999;
 for(int i=0;i<36864;++i)parent[i]=65535;
 int first=0,last=0,source=sy*192+sx,target=ty*192+tx;queue[last++]=(U16)source;parent[source]=(U16)source;
 const int dx[8]={0,-1,1,0,-1,1,-1,1},dy[8]={-1,0,0,1,-1,-1,1,1};
 while(first<last){int at=queue[first++];if(at==target)return at+1;int x=at%192,y=at/192;
  if(nearby){int ax=x-tx,ay=y-ty;if(ax<0)ax=-ax;if(ay<0)ay=-ay;if(ax<=2&&ay<=2){int d=ax*ax+ay*ay;if(d<bestDistance){best=at;bestDistance=d;}}}
  for(int n=0;n<8;++n){int nx=x+dx[n],ny=y+dy[n];if(!Pass(bits,nx,ny))continue;
   if(dx[n]&&dy[n]&&(!Pass(bits,nx,y)||!Pass(bits,x,ny)))continue;
   int next=ny*192+nx;if(parent[next]!=65535)continue;parent[next]=(U16)at;queue[last++]=(U16)next;
  }
 }return best>=0?best+1:0;
}
#ifndef ROUTE_TEST
static U32 NativeAlloc(){U32 out;__asm{push ebx
 push ecx
 push edx
 mov eax,12
 mov edx,0x41056c
 call edx
 mov out,eax
 pop edx
 pop ecx
 pop ebx
 }return out;}
static void FreeNodes(U32 head){while(head){U32 next=*(U32*)(head+8);__asm{pushad
 mov eax,head
 mov edx,0x4105a8
 call edx
 popad
 }head=next;}}
static void Attach(U32 id,U32 head,U32 callback){__asm{push ebx
 push esi
 push edi
 push ebp
 mov eax,id
 mov edx,head
 mov ecx,callback
 call ecx
 pop ebp
 pop edi
 pop esi
 pop ebx
 }}
// Query the native two-by-two footprint, excluding this vehicle itself.
static bool VehiclePass(U32 id,int x,int y){U32 result;__asm{push ebx
 push esi
 push edi
 push ebp
 mov eax,id
 mov edx,x
 mov ebx,y
 mov ecx,1
 mov esi,0x43cae4
 call esi
 mov result,eax
 pop ebp
 pop edi
 pop esi
 pop ebx
 }return (result&255)!=0;}
// Use the native amphibious movement class (-3). Passing the Rover's unit ID
// here selects ordinary land passability, which incorrectly marks water blocked.
// The route planner still uses the Rover ID for collision handling elsewhere.
static bool RoverPass(U32 id,int x,int y){(void)id;Point point={(short)x,(short)y};U32 result;__asm{push ebx
 push esi
 push edi
 push ebp
 mov eax,-3
 lea edx,point
 xor ebx,ebx
 mov esi,0x425568
 call esi
 mov result,eax
 pop ebp
 pop edi
 pop esi
 pop ebx
 }return result!=0;}
extern "C" int __cdecl Plan(U32 id,U32 from,U32 to,U32 callback){

 bool vehicle=callback==0x43c6a4||callback==0x43c740||callback==0x43c838;
 if((!vehicle&&callback!=0x42da38&&callback!=0x42dacc&&callback!=0x42df78)||!id||id>=2048)return 0;
 U8* unit=(U8*)(0x5044a0+id*124);
 // Rover is a one-tile unit (kind 2) even if the native order dispatcher
 // reaches this planner through a vehicle-style callback. Keep its own
 // movement bitmap and table layout; only actual vehicles use 2x2 handling.
 bool rover=unit[0]==15&&unit[1]==2;
 bool largeVehicle=vehicle&&!rover;
 bool fieldRules=false;for(int n=1;n<2048&&!fieldRules;++n)fieldRules=ForcefieldEnemy(unit[24],(U8*)(0x5044a0+n*124));
 if(unit[1]!=(largeVehicle?3:2)||(!unit[24]&&!fieldRules)||(!largeVehicle&&!rover&&((unit[0]<12&&!fieldRules)||unit[0]>70))||(*(U16*)(unit+16)&0x20)||(*(U16*)(unit+18)&0x20))return 0;
 U32 ext=*(U16*)(unit+2);
 if(largeVehicle){if(ext>=100||(unit[0]!=0&&unit[0]!=1&&unit[0]!=2&&unit[0]!=4)||!*(U8*)(0x4e9800+ext*40+21))return 0;}
 else if(ext>=255||!*(U16*)(0x4ea7a0+ext*120+16))return 0;
 Point a=*(Point*)&from,b=*(Point*)&to;

 if((unsigned)a.x>=192||(unsigned)a.y>=192||(unsigned)b.x>=192||(unsigned)b.y>=192)return 0;
 U32 map=largeVehicle?(unit[0]==1?0x57df90:unit[0]==2?0x57bb90:0x57a990):0x57cd90;
 U8* bits=terrain;for(int i=0;i<4608;++i)bits[i]=((U8*)map)[i];
 if(rover)for(int y=0;y<192;++y)for(int x=0;x<192;++x){int at=y*192+x;U8 mask=(U8)(128>>(at&7));if(RoverPass(id,x,y))bits[at>>3]|=mask;else bits[at>>3]&=(U8)~mask;}
 bool forcefields=ForcefieldRouteOverlay(bits,unit[24],largeVehicle);
 if(unit[24]!=*(U8*)0x4b342c&&!forcefields&&!rover)return 0;
 if(largeVehicle){
  // Cached maps include our own occupied footprint. Refresh only overlapping
  // anchors in private scratch memory, preserving terrain and other occupants.
  for(int y=a.y-1;y<=a.y+1;++y)for(int x=a.x-1;x<=a.x+1;++x){
   if((unsigned)x>=191||(unsigned)y>=191)continue;int at=y*192+x;U8 mask=(U8)(128>>(at&7));
   if(VehiclePass(id,x,y))bits[at>>3]|=mask;else bits[at>>3]&=(U8)~mask;
  }
  for(int n=0;n<192;++n){int at=n*192+191;bits[at>>3]&=(U8)~(128>>(at&7));}
  for(int n=4584;n<4608;++n)bits[n]=0;
 }else{int sourceIndex=a.y*192+a.x;bits[sourceIndex>>3]|=(U8)(128>>(sourceIndex&7));}
 // Refreshing source occupancy must not reopen an enemy barrier.
 ForcefieldRouteOverlay(bits,unit[24],largeVehicle);
 // Keep the native fast route for unobstructed straight lines, except for
 // Rover: the native unit route still uses the land-only cached bitmap.
 int x=a.x,y=a.y;bool blocked=false;
 while(x!=b.x||y!=b.y){int dx=(b.x>x)-(b.x<x),dy=(b.y>y)-(b.y<y);if(!Pass(bits,x+dx,y+dy)||(dx&&dy&&(!Pass(bits,x+dx,y)||!Pass(bits,x,y+dy)))){blocked=true;break;}x+=dx;y+=dy;}
 if(!blocked&&!rover)return 0;
 U16* parent=parents;U16* queue=frontier;
 int reached=Route(bits,a.x,a.y,b.x,b.y,parent,queue);
 if(!reached&&!largeVehicle){
 // The native bitmap also marks standing units. They are temporary traffic,
 // not permanent terrain barriers; native local movement still handles collisions.
 for(int n=1;n<2048;++n){U8* t=(U8*)(0x5044a0+n*124);if(t[1]!=2||t[24]!=unit[24]||t[0]<12||t[0]>70||(*(U16*)(t+16)&0x20)||(*(U16*)(t+18)&0x20))continue;
  int x=*(short*)(t+4),y=*(short*)(t+6);if((unsigned)x<192&&(unsigned)y<192){int pos=y*192+x;bits[pos>>3]|=(U8)(128>>(pos&7));}}


  ForcefieldRouteOverlay(bits,unit[24],largeVehicle);
  reached=Route(bits,a.x,a.y,b.x,b.y,parent,queue);if(!reached)return 0;
 }
 if(!reached)return 0;
 b.x=(short)((reached-1)%192);b.y=(short)((reached-1)/192);
 int at=b.y*192+b.x,source=a.y*192+a.x;U32 head=0;
 while(at!=source){int before=parent[at];int dx=at%192-before%192,dy=at/192-before/192;U32 node=NativeAlloc();if(!node){FreeNodes(head);return 0;}*(U16*)node=(U16)(at%192);*(U16*)(node+2)=(U16)(at/192);*(U32*)(node+4)=0;*(U32*)(node+8)=head;head=node;at=before;
  while(at!=source){int p=parent[at];if(at%192-p%192!=dx||at/192-p/192!=dy)break;at=p;}
 }
 Attach(id,head,callback);*(U32*)(unit+16)&=~0x80000u;if(!largeVehicle)*(U32*)(0x4ea7a0+ext*120+35)&=~0x200000u;return 1;
}
extern "C" __declspec(naked) void Entry(){__asm{
 pushad
 mov eax,0x65c100
 call eax
 jne fallback
 push dword ptr [esp+24]
 push dword ptr [esp+20]
 push dword ptr [esp+28]
 push dword ptr [esp+40]
 call Plan
 add esp,16
 test eax,eax
 jz fallback
 mov dword ptr [esp+28],1
 popad
 ret
 fallback:
 popad
 push esi
 push edi
 sub esp,0x28
 push 0x443b7d
 ret
 }}

extern "C" __declspec(naked) void CoreEntry(){__asm{
 pushad
 mov eax,0x65c100
 call eax
 jne fallback
 push dword ptr [esp+24]
 push dword ptr [esp+20]
 push dword ptr [esp+28]
 push dword ptr [esp+40]
 call Plan
 add esp,16
 test eax,eax
 jz fallback
 mov dword ptr [esp+28],1
 popad
 ret
 fallback:
 popad
 push esi
 push edi
 push ebp
 sub esp,0x2c
 push 0x4433b2
 ret
 }}

#endif
