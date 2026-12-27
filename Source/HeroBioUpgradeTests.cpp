#include <windows.h>
#include <stdio.h>
#include <string.h>
static unsigned fn=0x450ea4;
static unsigned Probe(int role,unsigned char*clan){unsigned result;__asm{pushad
 mov eax,role
 mov edx,clan
 call dword ptr [fn]
 mov result,eax
 popad}return result;}
int main(){if(VirtualAlloc((void*)0x400000,0x270000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;FILE*f=fopen("work/shared-native-image.bin","rb");if(!f)return 2;fread((void*)0x400000,1,0x260000,f);fclose(f);unsigned char clan[257]={};unsigned before[4][14];clan[63]=clan[64]=clan[97]=1;memset(clan+144,255,4);for(int race=0;race<4;race++){clan[42]=race;for(int role=1;role<=13;role++)before[race][role]=Probe(role,clan);}unsigned char code[]={0x66,0x83,0xfb,0x0a,0x7e,0x0c,0x66,0x83,0xfb,0x0c,0x75,0x0c,0x80,0x7a,0x2a,0x03,0x74,0x06,0x68,0xbf,0x0e,0x45,0,0xc3,0x68,0x32,0x0f,0x45,0,0xc3};memcpy((void*)0x65b8c0,code,sizeof(code));*(unsigned char*)0x450eb9=0xe9;*(unsigned*)0x450eba=0x65b8c0-0x450ebe;*(unsigned char*)0x450ebe=0x90;int checks=0;for(int race=0;race<4;race++){clan[42]=race;for(int role=1;role<=13;role++){unsigned got=Probe(role,clan),want=role==12&&race!=3?before[race][7]:before[race][role];if(got!=want||(role==12&&race!=3&&!got)){printf("FAIL race %d role %d got %x want %x\n",race,role,got,want);return 1;}checks++;}clan[64]=0;if(Probe(12,clan))return 3;checks++;clan[64]=1;}printf("PASS %d native Bio-Upgrade eligibility cases\n",checks);}
