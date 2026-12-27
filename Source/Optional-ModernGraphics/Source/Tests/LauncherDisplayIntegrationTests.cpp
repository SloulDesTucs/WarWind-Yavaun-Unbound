#include <windows.h>
#include <cstdio>
#include <cstring>
int main(int argc,char**argv){
 if(argc!=5)return 2;
 if(VirtualAlloc((void*)0x400000,0x250000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x400000)return 77;
 if(VirtualAlloc((void*)0x650000,0x10000,0x3000,PAGE_EXECUTE_READWRITE)!=(void*)0x650000)return 77;
 FILE*f=fopen(argv[1],"rb");if(!f)return 3;fseek(f,0,SEEK_END);long size=ftell(f);rewind(f);BYTE*raw=new BYTE[size];fread(raw,1,size,f);fclose(f);
 auto*nt=(IMAGE_NT_HEADERS32*)(raw+*(DWORD*)(raw+60));auto*sections=IMAGE_FIRST_SECTION(nt);
 memcpy((void*)0x400000,raw,nt->OptionalHeader.SizeOfHeaders);
 for(int i=0;i<nt->FileHeader.NumberOfSections;i++)if(sections[i].PointerToRawData&&sections[i].SizeOfRawData){if(sections[i].VirtualAddress+sections[i].SizeOfRawData>0x250000)return 4;memcpy((void*)(0x400000+sections[i].VirtualAddress),raw+sections[i].PointerToRawData,sections[i].SizeOfRawData);}
 delete[]raw;
 void* replay=VirtualAlloc(0,4096,0x3000,PAGE_EXECUTE_READWRITE);if(!replay)return 5;
 *(DWORD*)0x652068=(DWORD)replay;*(BYTE*)0x414eec=0xe9;*(LONG*)0x414eed=(DWORD)replay-0x414ef1;
 HMODULE module=LoadLibraryA(argv[2]);if(!module){printf("DLL load failed %lu\n",GetLastError());return 6;}
 auto install=(int(__cdecl*)(const char*,const char*))GetProcAddress(module,"CmdPauseTestInstall");auto log=(void(__cdecl*)(const char*))GetProcAddress(module,"CmdPauseTestSetLog");if(!install||!log)return 7;
 char path[MAX_PATH];GetFullPathNameA("work/display-launcher-compat/integration.log",MAX_PATH,path,0);DeleteFileA(path);log(path);
 int result=install(argv[3],argv[4]);printf("Install=%d WIDE=%08lx\n",result,*(DWORD*)0x65c000);
 if(!result||*(DWORD*)0x65c000!=0x57494445)return 8;
 f=fopen(path,"rb");if(!f)return 9;char text[16000]={};fread(text,1,sizeof(text)-1,f);fclose(f);
 if(!strstr(text,"camera: smooth scrolling")||!strstr(text,"1280x720 in-game mode enabled")||!strstr(text,"hud: ")){puts(text);return 10;}
 puts("PASS full display initialization with relocated Replay Stop hook: hires, smooth camera, HUD");return 0;
}

