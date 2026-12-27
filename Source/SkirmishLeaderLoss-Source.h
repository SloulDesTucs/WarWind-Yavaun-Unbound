// The native unit-removal loop sends an immediate local defeat at 0x42c1da.
// Annihilation is evaluated by GoalVictory instead; retain all preceding
// cleanup, including clearing the dead commander's native reference.
static bool GoalIgnoreLeaderLoss(int player){return GoalRunning()&&goalMode==0&&GoalParticipant(player);}
extern "C" __declspec(naked) void GoalLeaderLossEntry(){__asm{
 pushfd
 pushad
 push edx
 call GoalIgnoreLeaderLoss
 add esp,4
 test eax,eax
 jz native_leader_loss
 popad
 popfd
 ret 4
 native_leader_loss:
 popad
 popfd
 push 0x48a684
 ret
}}
