// Racial construction access is based on the actor's current owning clan.
static int ConstructionRace(int owner){return owner>=1&&owner<=8?*(U8*)(0x544122+(owner-1)*257):-1;}
static bool ConstructionAllowed(int owner,int action){
 int race=ConstructionRace(owner);
 // Landmines are Obblinox-only; construction action is additionally limited
 // to their specialist Engineer by ConstructionActorAllowed below.
 switch(action){case 0x1004:case 74:return race==1;
 case 0x4b:case 0x49:case 0x4d:case 0x4e:return race==1||race==2;
 case 0x46:case 0x47:return race==1;
 case 0x48:return race==0;
 default:return true;}
}
static bool ConstructionActorAllowed(int id,int action){
 if(id<1||id>=2048||Thing(id)[1]!=2)return true;
 // Paved Roads are Eaggra-only and require an ordinary Worker or Artisan.
 if(action==0x4d)return Thing(id)[24]>=1&&Thing(id)[24]<=8&&ConstructionRace(Thing(id)[24])==2&&(Thing(id)[0]==33||Thing(id)[0]==34);
 if(action==0x1004||action==74)return Thing(id)[24]>=1&&Thing(id)[24]<=8&&ConstructionRace(Thing(id)[24])==1&&Thing(id)[0]==24;
 if(action==70)return Thing(id)[24]>=1&&Thing(id)[24]<=8&&ConstructionRace(Thing(id)[24])==1&&Thing(id)[0]==24;
 if(action==72)return Thing(id)[24]>=1&&Thing(id)[24]<=8&&ConstructionRace(Thing(id)[24])==0&&Thing(id)[0]==14;
 return ConstructionAllowed(Thing(id)[24],action);
}
static int constructionFacilityRole,constructionFacilityOwner;
static int ConstructionFacilityAvailability(int owner,int role){constructionFacilityOwner=(U16)owner;constructionFacilityRole=(U16)role;if((U16)role==4&&ConstructionRace((U16)owner)==3)return 2;return (U16)role==3||((U16)role==5&&ConstructionRace((U16)owner)==1)?1:0;}
static int ConstructionFacilityPost(int status){if(constructionFacilityRole==3)return status&~0x106;// Obblinox Cathedral: keep native Engineer (0x10000), Tech Facility (0x100)
 // and affordability bits; remove Courthouse (0x2) and research (0x800000).
 if(constructionFacilityRole==5&&ConstructionRace(constructionFacilityOwner)==1)return status&~0x800002;return status;}
static int ConstructionRejectTask(int id){
 id=(U16)id;if(!Eligible()||id<1||id>=2048||Thing(id)[1]!=2)return 0;
 int e=Word(Thing(id),2);if(e<1||e>=255||Word(Unit(id),0)!=id)return 0;
 int task=Unit(id)[21];
 // Task 15 is Tech Facility (the Shama'Li restriction), not the mine action.
 bool denied=task==15?ConstructionRace(Thing(id)[24])==3:!ConstructionActorAllowed(id,task);
 if(!denied)return 0;
 Native(0x42b344,id,0);Word(Unit(id),2)=0;return 1;
}
extern "C" __declspec(naked) void ConstructionFacilityEntry(){__asm{
 pushfd
 pushad
 push edx
 push eax
 call ConstructionFacilityAvailability
 add esp,8
 cmp eax,2
 je restrictedFacility
 popad
 popfd
 // Recreate the overwritten native prologue before continuing its body.
 push ecx
 push esi
 push edi
 push ebp
 mov ecx,edx
 push 0x44aad2
 ret
 restrictedFacility:
 mov dword ptr [esp+28],0x10000
 popad
 popfd
 ret
}}
extern "C" __declspec(naked) void ConstructionFacilityPostEntry(){__asm{
 // Native epilogue was detoured; restore the saved registers before filtering.
 pop ebp
 pop edi
 pop esi
 pop ecx
 pushfd
 pushad
 push eax
 call ConstructionFacilityPost
 add esp,4
 mov dword ptr [esp+28],eax
 popad
 popfd
 ret
}}
extern "C" __declspec(naked) void ConstructionTaskEntry(){__asm{
 pushfd
 pushad
 push edx
 call ConstructionRejectTask
 add esp,4
 test eax,eax
 jz originalTask
 mov dword ptr [esp+28],1
 popad
 popfd
 ret
 originalTask:
 popad
 popfd
 push esi
 push edi
 push ebp
 sub esp,0x0c
 push 0x436d52
 ret
}}

