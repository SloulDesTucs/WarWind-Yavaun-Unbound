#pragma once
#include <windows.h>
// Recognise the legacy launcher window hook and its published Replay Stop wrapper.
// An unrelated executable's window procedure must never enable launcher patches.
static bool LauncherPresent(){
 MEMORY_BASIC_INFORMATION m={};
 if(!VirtualQuery((void*)0x650000,&m,sizeof(m))||m.State!=MEM_COMMIT||m.AllocationBase!=(void*)0x650000||m.RegionSize<0x206c||m.Protect&(PAGE_NOACCESS|PAGE_GUARD))return false;
 if(((BYTE*)0x414eec)[0]!=0xe9)return false;
 DWORD target=0x414ef1+*(LONG*)0x414eed;
 if(target==0x656000)return true;
 DWORD replay=*(DWORD*)0x652068;
 if(!replay||target!=replay||!VirtualQuery((void*)replay,&m,sizeof(m))||m.State!=MEM_COMMIT||m.Protect&(PAGE_NOACCESS|PAGE_GUARD))return false;
 DWORD protection=m.Protect&0xff;
 return protection==PAGE_EXECUTE||protection==PAGE_EXECUTE_READ||protection==PAGE_EXECUTE_READWRITE||protection==PAGE_EXECUTE_WRITECOPY;
}
