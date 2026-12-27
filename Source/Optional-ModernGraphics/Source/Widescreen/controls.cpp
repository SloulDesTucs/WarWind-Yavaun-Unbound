#include "compat.h"
#include "controls.h"
#include <stdio.h>
#include <string>
namespace { bool gridEnabled; char gridKeys[15]; char settingsPath[MAX_PATH];DWORD revision; }
static void ReadBindings(const char* iniPath){
    gridEnabled=GetPrivateProfileIntA("Controls","Grid",0,iniPath)!=0;
    const char* defaults="QWERTASDFGZXCVB";
    for(int i=0;i<15;++i){int key=GetPrivateProfileIntA("Controls",("Slot"+std::to_string(i)).c_str(),defaults[i],iniPath);gridKeys[i]=(key>='A'&&key<='Z')?(char)key:0;}
}
void ControlsInstall(const char* iniPath){strncpy_s(settingsPath,sizeof(settingsPath),iniPath,_TRUNCATE);ReadBindings(settingsPath);}
static void RefreshBindings(){MEMORY_BASIC_INFORMATION m={};if(VirtualQuery((void*)0x652048,&m,sizeof(m)) && m.State==MEM_COMMIT && !(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)) && *(volatile DWORD*)0x652048==0x4b485757){DWORD next=*(volatile DWORD*)0x652050;if(next!=revision){revision=next;ReadBindings(settingsPath);}}}
char ControlsGridKey(int slot){RefreshBindings();return gridEnabled&&slot>=0&&slot<15?gridKeys[slot]:0;}
int ControlsCommandKey(int page,int bit,DWORD mask){
    RefreshBindings();
    if(page<0 || page>=7 || bit<0 || bit>=30 || !(mask&(1u<<bit)))return 0;
    if(gridEnabled){int slot=0;for(int i=0;i<bit;++i)if(mask&(1u<<i))++slot;return ControlsGridKey(slot);}
    const BYTE* keys=(const BYTE*)(0x4B9B48+page*30);
    int original=keys[bit];if(!original)return 0;
    // Native dispatch chooses the first enabled command with this key.
    for(int i=0;i<bit;++i)if((mask&(1u<<i)) && keys[i]==original)return 0;
    MEMORY_BASIC_INFORMATION memory={};
    if(VirtualQuery((void*)0x650200,&memory,sizeof(memory)) && memory.State==MEM_COMMIT &&
       !(memory.Protect&(PAGE_NOACCESS|PAGE_GUARD)) && memory.Protect){
        const BYTE* forward=(const BYTE*)0x650200;
        for(int physical=1;physical<256;++physical)if(forward[physical]==original)return physical;
        return 0; // The launcher explicitly left this action unassigned.
    }
    return original;
}
void ControlsKeyName(int key,char* text,int size){
    if(size<=0)return;text[0]=0;
    if(key<=0 || key>255)return;
    if((key>='A'&&key<='Z') || (key>='0'&&key<='9')){_snprintf_s(text,size,_TRUNCATE,"%c",key);return;}
    if(key>=VK_F1&&key<=VK_F24){_snprintf_s(text,size,_TRUNCATE,"F%d",key-VK_F1+1);return;}
    const char* name=nullptr;
    switch(key){case VK_SPACE:name="Space";break;case VK_SHIFT:name="Shift";break;case VK_CONTROL:name="Ctrl";break;case VK_MENU:name="Alt";break;case VK_ESCAPE:name="Esc";break;case VK_RETURN:name="Enter";break;case VK_TAB:name="Tab";break;case VK_BACK:name="Backspace";break;case VK_DELETE:name="Delete";break;}
    if(name){_snprintf_s(text,size,_TRUNCATE,"%s",name);return;}
    UINT scan=MapVirtualKeyA(key,MAPVK_VK_TO_VSC);
    if(key==VK_LEFT||key==VK_RIGHT||key==VK_UP||key==VK_DOWN||key==VK_HOME||key==VK_END||key==VK_PRIOR||key==VK_NEXT||key==VK_INSERT)scan|=0x100;
    if(!GetKeyNameTextA((LONG)(scan<<16),text,size))_snprintf_s(text,size,_TRUNCATE,"Key %d",key);
}
