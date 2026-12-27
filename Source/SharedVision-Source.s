# Shared allied sight. Original CmdPause contribution, v1.13.
# Payload fixed VA 0x65F000. No saved-game or executable-file edits.
# Clan alliance masks are at clan+0xA0 (same masks used by native combat
# and team victory checks). Require a mutual alliance; never chain alliances.
.intel_syntax noprefix
.text
.global _SharedVision
.macro nativecall target
 .byte 0xe8
 .long \target - (0x65f000 + . - _SharedVision + 4)
.endm
.macro nativejump target
 .byte 0xe9
 .long \target - (0x65f000 + . - _SharedVision + 4)
.endm
_SharedVision:
 # Native ordinary-unit sight source: preserve BL's original assignment.
 mov bl,byte ptr [0x4b342c]
 pushad
 movzx edx,byte ptr [eax+0x18]
 movzx eax,bl
 call shared
 popad
 nativejump 0x4294c9
.org 0x80,0x90
 # Other ordinary sight source; native owner is DL.
 pushad
 movzx eax,byte ptr [0x4b342c]
 movzx edx,dl
 call shared
 popad
 nativejump 0x429549
.org 0x100,0x90
 # Buildings. Preserve their original AI knowledge update as well as revealing
 # the local terrain, instead of diverting allied AI away from its own update.
 mov bl,al
 pushad
 mov eax,ebx
 call shared
 popad
 jne building_other
 cmp ebx,edx
 je building_local
 pushad
 mov ecx,ebx
 dec ebx
 imul ebx,ebx,257
 test byte ptr [ebx+0x544194],8
 je building_ai_done
 lea eax,[esp+36]
 lea edx,[esp+32]
 lea ebx,[esi+0x5044a4]
 nativecall 0x429c4c
building_ai_done:
 popad
building_local:
 nativejump 0x44b238
building_other:
 nativejump 0x44b1fa
.org 0x200,0x90
 # Vehicles use another native rectangle revealer.
 pushad
 call shared
 popad
 jne vehicle_other
 cmp eax,edx
 je vehicle_local
 pushad
 mov ecx,edx
 dec edx
 imul edx,edx,257
 test byte ptr [edx+0x544194],8
 je vehicle_ai_done
 mov eax,ebp
 mov edx,edi
 mov ebx,dword ptr [esp+60]
 nativecall 0x429c4c
vehicle_ai_done:
 popad
vehicle_local:
 nativejump 0x43f266
vehicle_other:
 test dx,dx
 nativejump 0x43f236
.org 0x300,0x90
 # Temporary vision spells, upper/lower rectangle edges.
 mov dl,byte ptr [0x4b342c]
 pushad
 movzx edx,byte ptr [edi+0x18]
 movzx eax,byte ptr [0x4b342c]
 call shared
 popad
 nativejump 0x455cab
.org 0x380,0x90
 mov al,byte ptr [edi+0x18]
 pushad
 movzx edx,al
 movzx eax,byte ptr [0x4b342c]
 call shared
 popad
 nativejump 0x455cee
.org 0x400,0x90
 # Query native concealment for self and each direct teammate. Keep all five
 # native detection levels intact: shared terrain is not universal detection.
 pushad
 mov esi,eax
 xor edi,edi
 mov dword ptr [esp+28],0
 cmp esi,0
 jl query_original
 cmp esi,7
 jg query_original
query_loop:
 lea eax,[esi+1]
 lea edx,[edi+1]
 call shared
 jne query_next
 mov eax,edi
 mov edx,dword ptr [esp+20]
 mov ebx,dword ptr [esp+16]
 mov ecx,dword ptr [esp+24]
 call original_query
 or dword ptr [esp+28],eax
query_next:
 inc edi
 cmp edi,8
 jl query_loop
 popad
 ret
query_original:
 mov eax,esi
 call original_query
 mov dword ptr [esp+28],eax
 popad
 ret
.org 0x500,0x90
original_query:
 push esi
 push edi
 push ebp
 sub esp,4
 nativejump 0x42aaa2
.org 0x600,0x90
# EAX, EDX = 1-based clan numbers. Preserves registers, ZF=1 for shared sight.
shared:
 pushad
 cmp eax,edx
 je shared_yes
 cmp dword ptr [0x4b66ec],0
 je offline
 cmp dword ptr [0x4b66ec],1
 jne shared_no
 cmp dword ptr [0x612550],1
 jne shared_no
offline:
 dec eax
 cmp eax,7
 ja shared_no
 dec edx
 cmp edx,7
 ja shared_no
 mov ecx,eax
 mov esi,edx
 imul eax,eax,257
 imul edx,edx,257
 test byte ptr [eax+0x544194],0x10
 jne shared_no
 test byte ptr [edx+0x544194],0x10
 jne shared_no
 movzx ebx,byte ptr [edx+0x544198]
 bt ebx,ecx
 jnc shared_no
 movzx ebx,byte ptr [eax+0x544198]
 bt ebx,esi
 jnc shared_no
shared_yes:
 popad
 cmp esp,esp
 ret
shared_no:
 popad
 push eax
 xor eax,eax
 cmp eax,1
 pop eax
 ret


.org 0x700,0x90
# Temporary spell reveal knowledge: apply the same native rectangle to each
# direct mutual ally. Entered in place of the native call; two stack arguments.
 pushad
 mov ebp,esp
 xor edi,edi
spell_ally_loop:
 mov eax,dword ptr [ebp+28]
 inc eax
 lea edx,[edi+1]
 call shared
 jne spell_ally_next
 push dword ptr [ebp+36]
 push dword ptr [ebp+32]
 mov eax,edi
 mov edx,dword ptr [ebp+20]
 mov ebx,dword ptr [ebp+16]
 mov ecx,dword ptr [ebp+24]
 nativecall 0x42ad50
spell_ally_next:
 inc edi
 cmp edi,8
 jl spell_ally_loop
 popad
 add esp,8
 nativejump 0x455d30
