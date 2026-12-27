// Fixed per-shard courthouse credit, identical for every race.
static int CrystalCredit(U8*){return 450;}
#define CRYSTAL_STACK(name,offset,resume) \
extern "C" __declspec(naked) void name(){__asm{pushfd} __asm{pushad} \
 __asm{push ecx} __asm{call CrystalCredit} __asm{add esp,4} \
 __asm{mov [esp+offset],eax} __asm{popad} __asm{popfd} \
 __asm{xor edx,edx} __asm{mov dx,[ecx]} __asm{push resume} __asm{ret}}
CRYSTAL_STACK(CrystalFirstEntry,44,0x43519b)
CRYSTAL_STACK(CrystalSecondEntry,52,0x435543)
CRYSTAL_STACK(CrystalAltFirstEntry,48,0x435b83)
CRYSTAL_STACK(CrystalAltSecondEntry,8,0x435ef2)
#undef CRYSTAL_STACK
