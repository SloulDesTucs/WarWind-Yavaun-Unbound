// Native passenger enumerations, including the truck-only fifth word.
extern "C" void __cdecl DrawTruckCargoList(){
 int vehicle=*(U16*)0x4b274c;if(vehicle<=0||vehicle>=2048||Thing(vehicle)[1]!=3)return;
 char text[512];int used=0;
 for(int i=0;i<CargoCapacity(vehicle);++i){int id=CargoSlot(vehicle,i);if(id<=0||id>=2048)continue;
  const char* name=0;
  if(Thing(id)[1]==6&&Thing(id)[0]<=2)name=Thing(id)[0]==1?"Wood":Thing(id)[0]==2?"Crystal Shards":"Resources";
  else if(Thing(id)[1]==2&&Word(Thing(id),2)<255&&Unit(id)[43])name=(const char*)(Unit(id)+43);
  else name=(const char*)Native(0x41094c,0x8000015a+Thing(id)[0]);
  // The native formatter uses byte 1 as its line break. ASCII LF is a glyph
  // request, not a separator, and can overrun its glyph/word-wrapping path.
  if(name){for(int n=0;name[n]&&used<509&&n<80;++n)text[used++]=name[n];text[used++]=1;}
 }
 text[used]=0;Native6(0x4403a4,0,0x216,0x190,12,90,(int)text);
}
extern "C" __declspec(naked) void CargoListEntry(){__asm{pushfd
 pushad
 call DrawTruckCargoList
 popad
 popfd
 push 0x418006
 ret
}}
extern "C" __declspec(naked) void ScenarioCountEntry(){__asm{pushfd
 pushad
 lea eax,[edx+0x4e980c]
 push eax
 call TruckReadSlot
 add esp,4
 mov word ptr [esp+16],ax
 popad
 popfd
 
 push 0x458e36
 ret
}}
extern "C" __declspec(naked) void ScenarioLoadAEntry(){__asm{pushfd
 pushad
 lea eax,[edx+0x4e980c]
 push eax
 call TruckReadSlot
 add esp,4
 mov word ptr [esp+16],ax
 popad
 popfd
 
 push 0x458f19
 ret
}}
extern "C" __declspec(naked) void ScenarioLoadBEntry(){__asm{pushfd
 pushad
 lea eax,[edx+0x4e980c]
 push eax
 call TruckReadSlot
 add esp,4
 mov word ptr [esp+16],ax
 popad
 popfd
 
 push 0x458f51
 ret
}}
extern "C" __declspec(naked) void ScriptPassengerEntry(){__asm{pushfd
 pushad
 lea eax,[ebx+ebp+0x4e980c]
 push eax
 call TruckReadSlot
 add esp,4
 mov word ptr [esp+0],ax
 popad
 popfd
 
 push 0x494d82
 ret
}}
extern "C" __declspec(naked) void PassengerExistsEntry(){__asm{pushfd
 pushad
 lea eax,[eax+12]
 push eax
 call TruckReadSlot
 add esp,4
 mov word ptr [esp+4],ax
 popad
 popfd
 test si,si
 push 0x458774
 ret
}}
extern "C" __declspec(naked) void DeathPassengerEntry(){__asm{pushfd
 pushad
 lea eax,[ebx+12]
 push eax
 call TruckReadSlot
 add esp,4
 mov word ptr [esp+28],ax
 popad
 popfd
 imul eax,eax,0x7c
 push 0x45a8db
 ret
}}
extern "C" __declspec(naked) void DeathPresenceEntry(){__asm{push eax
 pushad
 lea eax,[ebx+12]
 push eax
 call TruckReadSlot
 add esp,4
 mov [esp+28],eax
 popad
 cmp ax,0
 pop eax
 push 0x45a8d0
 ret
}}
