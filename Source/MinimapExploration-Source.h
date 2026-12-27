// Guard the building minimap call, preserving the display add-on's native wrapper.
static int MinimapBuildingExplored(U8*t){
 if(t<Thing(1)||t>=Thing(2048)||(U32)(t-Thing(0))%124||t[1]!=1||t[0]>=24)return 1;
 int player=*(U8*)0x4b342c,owner=t[24];if(player<1||player>8)return 1;
 if(owner==player)return 1;
 if(owner>=1&&owner<=8&&(*(U32*)(0x544198+(player-1)*257)&(1u<<(owner-1)))&&(*(U32*)(0x544198+(owner-1)*257)&(1u<<(player-1))))return 1;
 Point p=*(Point*)(t+4);int w=*(U8*)(0x4b5e53+t[0]*24),h=*(U8*)(0x4b5e54+t[0]*24);
 if(w<1||w>16||h<1||h>16)return 0;
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){int tx=p.x+x,ty=p.y+y;if((unsigned)tx<192&&(unsigned)ty<192&&Native(0x42aa9c,player-1,1,tx/2,ty/2))return 1;}
 return 0;
}
extern "C" __declspec(naked) void MinimapBuildingEntry(){__asm{
 pushfd
 pushad
 push eax
 call MinimapBuildingExplored
 add esp,4
 test eax,eax
 jz hidden
 popad
 popfd
 push 0x4214c0
 ret
hidden:
 popad
 popfd
 ret
}}
