// Trucks retain the original four passenger words and use the reserved word
// at +0x1A for a fifth. Native 40-byte vehicle save records already retain it.
// State, health, paths and the size of the native record remain unchanged.
static bool IsTruck(int id){return id>0&&id<2048&&Thing(id)[1]==3&&Thing(id)[0]==0&&Word(Thing(id),2)<100&&Word(Truck(id),0)==id;}
static bool IsCruiser(int id){return id>0&&id<2048&&Thing(id)[1]==3&&Thing(id)[0]==2&&Word(Thing(id),2)<100&&Word(Truck(id),0)==id;}
// Keep all four native words enumerable for safe unloading of older saves.
static int CargoCapacity(int id){return IsTruck(id)?5:4;}
static U16& CargoSlot(int id,int index){return Word(Truck(id),index==4?26:12+index*2);}
static int FifthPassenger(int id){return IsTruck(id)?CargoSlot(id,4):0;}
extern "C" void OriginalBoard();
extern "C" void OriginalUnload();
extern "C" void OriginalPassengerCleanup();
extern "C" void OriginalContainingVehicle();

extern "C" int __cdecl TruckBoard(int vehicle,int passenger){
 if(LastStandRunning()&&lastStandMode==1&&convoyFerryEnabled&&vehicle==convoyFerryId){if(convoyFerryLeaving||!Worker(passenger)||Thing(passenger)[24]!=4||convoyTracked[Word(Thing(passenger),2)]!=passenger||ConvoyOnFerry(passenger))return 0;}
 if(!Eligible())return Native((U32)OriginalBoard,vehicle,passenger);
 if(IsCruiser(vehicle)){
  int occupants=0;for(int i=0;i<4;++i){int id=CargoSlot(vehicle,i);if(id==passenger&&id)return 0;occupants+=id!=0;}
  if(occupants>=3)return 0;
  return Native((U32)OriginalBoard,vehicle,passenger);
 }
 if(!IsTruck(vehicle))return Native((U32)OriginalBoard,vehicle,passenger);
 if(Flags(Thing(vehicle))&2)return 0;
 for(int i=0;i<5;++i)if(CargoSlot(vehicle,i)==passenger)return 0;
 for(int i=0;i<4;++i)if(!CargoSlot(vehicle,i))return Native((U32)OriginalBoard,vehicle,passenger);
 if(CargoSlot(vehicle,4)||passenger<=0||passenger>=2048||Thing(passenger)[1]!=2||Word(Thing(passenger),2)>=255||Word(Unit(passenger),0)!=passenger||!Word(Unit(passenger),16))return 0;
 CargoSlot(vehicle,4)=(U16)passenger;Native(0x43a678,passenger);Thing(vehicle)[8]=1;*(U8*)0x4b264c|=5;return 1;
}
extern "C" int __cdecl TruckUnload(int vehicle,int first,int x,int y){
 if(!Eligible()||!IsTruck(vehicle)||first>4)return Native((U32)OriginalUnload,vehicle,first,x,y);
 // Let the original placement, blocked-exit, ownership and passenger-state
 // logic handle the fifth passenger in the last native slot. The two words
 // are swapped back even when no exit is available.
 int result=0;
 if(FifthPassenger(vehicle)){
  U16 original=CargoSlot(vehicle,3);CargoSlot(vehicle,3)=CargoSlot(vehicle,4);CargoSlot(vehicle,4)=original;
  result=Native((U32)OriginalUnload,vehicle,3,x,y);
  U16 remaining=CargoSlot(vehicle,3);CargoSlot(vehicle,3)=CargoSlot(vehicle,4);CargoSlot(vehicle,4)=remaining;
 }
 if(first<4)result=Native((U32)OriginalUnload,vehicle,first,x,y);
 *(U8*)0x4b264c|=5;return result;
}
extern "C" void __cdecl TruckPassengerCleanup(int passenger){
 // Keep a fifth-only truck visible to native ownership bookkeeping while
 // removing a passenger (including death and scripted removal).
 U8 moved[100]={};
 if(Eligible())for(int e=0;e<100;++e){U8*v=(U8*)(0x4e9800+e*40);int id=Word(v,0);if(!IsTruck(id))continue;
  if(CargoSlot(id,4)==passenger)CargoSlot(id,4)=0;
  if(FifthPassenger(id)&&!CargoSlot(id,0)&&!CargoSlot(id,1)&&!CargoSlot(id,2)&&!CargoSlot(id,3)){CargoSlot(id,0)=CargoSlot(id,4);CargoSlot(id,4)=0;moved[e]=1;}
 }
 Native((U32)OriginalPassengerCleanup,passenger);
 for(int e=0;e<100;++e)if(moved[e]){U8*v=(U8*)(0x4e9800+e*40);Word(v,26)=Word(v,12);Word(v,12)=0;}
}
extern "C" int __cdecl TruckContainingVehicle(int passenger){
 if(Eligible())for(int e=0;e<100;++e){int id=Word((U8*)(0x4e9800+e*40),0);if(FifthPassenger(id)==passenger&&passenger)return id;}
 return Native((U32)OriginalContainingVehicle,passenger);
}
extern "C" int __cdecl TruckReadSlot(U32 address){
 if(address<0x4e980c||address>=0x4e9800+4000)return 0;
 int offset=(address-0x4e9800)%40;
 if(offset==20){int id=Word((U8*)(address-offset),0);return Eligible()?FifthPassenger(id):0;}
 return *(U16*)address;
}
extern "C" int __cdecl TruckHasFifth(int vehicle){return Eligible()&&FifthPassenger(vehicle)!=0;}

extern "C" __declspec(naked) void OriginalBoard(){__asm{push ebx
 push ecx
 push esi
 mov ecx,eax
 push 0x43c00d
 ret
}}
extern "C" __declspec(naked) void OriginalUnload(){__asm{push esi
 push edi
 push ebp
 sub esp,0x14
 push 0x43d23a
 ret
}}
extern "C" __declspec(naked) void OriginalPassengerCleanup(){__asm{push ebx
 push ecx
 push edx
 push esi
 push edi
 push 0x43bec1
 ret
}}
extern "C" __declspec(naked) void OriginalContainingVehicle(){__asm{push ebx
 push ecx
 push edx
 mov edx,eax
 push 0x43c5f9
 ret
}}
extern "C" __declspec(naked) void BoardEntry(){__asm{pushfd
 pushad
 push edx
 push eax
 call TruckBoard
 add esp,8
 mov [esp+28],eax
 popad
 popfd
 ret
}}
extern "C" __declspec(naked) void UnloadEntry(){__asm{pushfd
 pushad
 push ecx
 push ebx
 push edx
 push eax
 call TruckUnload
 add esp,16
 mov [esp+28],eax
 popad
 popfd
 ret
}}
extern "C" __declspec(naked) void PassengerCleanupEntry(){__asm{pushfd
 pushad
 push eax
 call TruckPassengerCleanup
 add esp,4
 popad
 popfd
 ret
}}
extern "C" __declspec(naked) void ContainingVehicleEntry(){__asm{pushfd
 pushad
 push eax
 call TruckContainingVehicle
 add esp,4
 mov [esp+28],eax
 popad
 popfd
 ret
}}
// Before native unload relinquishes an apparently empty truck, check the
// fifth word too. EBP = vehicle, EDX = Thing offset at this native site.
extern "C" __declspec(naked) void UnloadPresenceEntry(){__asm{pushfd
 pushad
 push ebp
 call TruckHasFifth
 add esp,4
 test eax,eax
 jnz occupied
 popad
 popfd
 mov ebx,[esp]
 xor ah,ah
 push 0x43d3e7
 ret
 occupied:
 popad
 popfd
 push 0x43d3b8
 ret
}}
