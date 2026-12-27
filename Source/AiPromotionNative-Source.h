// Called only at the native elite-caster selection/destination callsites.
// Adapt the removed racial facility; retain native candidate selection,
// assignment and subsequent training costs/prerequisites.
static int AiPromotionFacility(int player,int sourceRole,int facility){
 if(sourceRole==9&&facility==4&&AiPlayer(player)&&*(U8*)(0x544122+(player-1)*257)==3)return 5;
 return facility;
}
extern "C" __declspec(naked) void AiPromotionFacilityEntry(){__asm{
 pushfd
 pushad
 mov eax,[esp+28]
 mov edx,[esp+20]
 mov ecx,[esp+16]
 push ecx
 push edx
 push eax
 call AiPromotionFacility
 add esp,12
 mov [esp+16],eax
 popad
 popfd
 push 0x474888
 ret
}}

// Operation17 repeats its facility lookup to obtain the destination. Keep
// candidate selection and destination lookup on the same racial building.
static int AiPromotionSiteFacility(int player,int facility){return AiPromotionFacility(player,9,facility);}
extern "C" __declspec(naked) void AiPromotionSiteEntry(){__asm{
 pushfd
 pushad
 mov eax,[esp+28]
 mov edx,[esp+20]
 push edx
 push eax
 call AiPromotionSiteFacility
 add esp,8
 mov [esp+20],eax
 popad
 popfd
 push 0x474a58
 ret
}}
