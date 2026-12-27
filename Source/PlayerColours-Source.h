// Cosmetic player colours; ownership, alliances and race artwork remain native.
static const int defaultPlayerColours[8]={2,5,3,7,4,0,1,6};
static int playerColours[8]={2,5,3,7,4,0,1,6},matchColours[8]={0,1,2,3,4,5,6,7};
static bool coloursEnabled;
static const char* colourNames[8]={"Red","Purple","Blue","Green","Yellow","Cyan","Magenta","Teal"};
static const U32 colourRGB[8]={0xff0000,0x805098,0x0074d8,0x189400,0xf0c000,0x00d8cc,0xb448c8,0x48b870};
static const U8 colourIndices[8]={10,68,92,76,30,245,85,53};
static const U8 originalMini[8]={10,94,11,15,86,247,78,62};
static void ColourReset(){for(int i=0;i<8;++i)playerColours[i]=defaultPlayerColours[i];}
static void ColourSelect(int slot,int colour){if(slot<0||slot>=8||colour<0||colour>=8)return;int old=playerColours[slot];for(int i=0;i<8;++i)if(i!=slot&&playerColours[i]==colour)playerColours[i]=old;playerColours[slot]=colour;}
static void ColourCommit(){coloursEnabled=*(U32*)0x612550==1;for(int i=0;i<8;++i)matchColours[i]=playerColours[i];}
static bool ColourRunning(){return coloursEnabled&&*(U32*)0x4b66ec==1&&*(U32*)0x612550==1;}
static void ColourTick(){for(int i=0;i<8;++i)*(U8*)(0x4b3407+i)=ColourRunning()?colourIndices[matchColours[i]]:originalMini[i];}
extern "C" int __cdecl ColourFrame(U32 resource,int frame){return ColourRunning()&&(resource==0x800100adu||resource==0x800100aeu)&&frame>=0&&frame<8?matchColours[frame]:frame;}
extern "C" __declspec(naked) void ColourSpriteEntry(){__asm{pushfd
 pushad
 push edx
 push eax
 call ColourFrame
 add esp,8
 mov [esp+20],eax
 popad
 popfd
 push esi
 push edi
 mov edi,eax
 mov esi,edx
 push 0x44447e
 ret
}}
static void ColourSave();static void ColourRestore();
