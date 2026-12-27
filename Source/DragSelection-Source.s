# CmdPause drag-selection priority: military > workers/specialists > vehicles.
# Original CmdPause contribution.
# Fixed payload VA 0x65D000, scratch state 0x65D800..0x65D843.
# Uses the game's computed tile rectangle, including widescreen bounds.
.intel_syntax noprefix
.text
.global _DragSelection
.macro nativecall target
 .byte 0xe8
 .long \target - (0x65d000 + . - _DragSelection + 4)
.endm
.macro nativejump target
 .byte 0xe9
 .long \target - (0x65d000 + . - _DragSelection + 4)
.endm
_DragSelection:
 pushad
 mov dword ptr [0x65d800],0
 # Six saved registers and 20 bytes of locals in native DragRectToTiles.
 # Only the mouse-release caller; Select All shares the routine but is unchanged.
 cmp dword ptr [esp+76],0x41dc3d
 jne start_done
 mov dword ptr [0x65d800],1
 movsx eax,cx
 mov dword ptr [0x65d804],eax
 movsx eax,word ptr [esp+40]
 mov dword ptr [0x65d808],eax
 movsx eax,word ptr [esp+48]
 mov dword ptr [0x65d80c],eax
 movsx eax,word ptr [esp+44]
 mov dword ptr [0x65d810],eax
start_done:
 popad
 movsx eax,cx
 mov dword ptr [esp+4],eax
 nativejump 0x41bf9b

.org 0x100,0x90
finish:
 pushad
 cmp dword ptr [0x65d800],1
 jne finish_done
 call filter_unhired
 cmp word ptr [0x4b2640],0
 jne rank_selection
 # Only restore if the native rectangle scan selected nothing at all.
 mov edi,dword ptr [0x65d814]
 cmp edi,18
 ja finish_done
 xor esi,esi
restore_selection:
 cmp esi,edi
 jae restore_refresh
 movzx eax,word ptr [0x65d820+esi*2]
 inc esi
 test eax,eax
 jz restore_selection
 cmp eax,2048
 jae restore_selection
 pushad
 push 0
 movzx edx,byte ptr [0x4b342c]
 push edx
 xor edx,edx
 xor ebx,ebx
 mov ecx,1
 nativecall 0x41c730
 popad
 jmp restore_selection
restore_refresh:
 test edi,edi
 jnz refresh
 jmp finish_done
rank_selection:
 mov ecx,3
 movzx esi,word ptr [0x4b2640]
 mov edi,2048
find_priority:
 test esi,esi
 jz priority_found
 cmp esi,2048
 jae finish_done
 dec edi
 jz finish_done
 imul ebp,esi,124
 add ebp,0x5044a0
 call in_box
 test eax,eax
 jz priority_next
 call selection_rank
 test eax,eax
 js priority_next
 cmp eax,ecx
 jae priority_next
 mov ecx,eax
 test ecx,ecx
 jz remove_lower
priority_next:
 movzx esi,word ptr [ebp+0x45]
 jmp find_priority
priority_found:
 cmp ecx,3
 je finish_done
remove_lower:
 movzx esi,word ptr [0x4b2640]
 mov edi,2048
priority_loop:
 test esi,esi
 jz refresh
 cmp esi,2048
 jae refresh
 dec edi
 jz refresh
 imul ebp,esi,124
 add ebp,0x5044a0
 movzx ebx,word ptr [ebp+0x45]
 call in_box
 test eax,eax
 jz lower_next
 call selection_rank
 cmp eax,ecx
 jle lower_next
 pushad
 mov eax,esi
 nativecall 0x41cb5c
 popad
lower_next:
 mov esi,ebx
 jmp priority_loop
refresh:
 movzx eax,word ptr [0x4b2640]
 test eax,eax
 jz set_current
 cmp eax,2048
 jae finish_done
 imul edx,eax,124
 cmp word ptr [edx+0x5044e5],0
 je set_current
 mov eax,0x801
set_current:
 mov word ptr [0x4b274c],ax
 or byte ptr [0x4b264c],15
finish_done:
 mov dword ptr [0x65d814],0
 popad
 mov edi,-1
 nativejump 0x41c091

in_box:
 xor eax,eax
 mov dl,byte ptr [0x4b342c]
 cmp byte ptr [ebp+0x18],dl
 jne outside
 movsx edx,word ptr [ebp+4]
 cmp edx,dword ptr [0x65d804]
 jl outside
 cmp edx,dword ptr [0x65d808]
 jg outside
 movsx edx,word ptr [ebp+6]
 cmp edx,dword ptr [0x65d80c]
 jl outside
 cmp edx,dword ptr [0x65d810]
 jg outside
 inc eax
outside:
 ret
# -1: other native selection kinds (unchanged), 0: military/hero,
# 1: ordinary/specialist worker, 2: every vehicle, including armed vehicles.
selection_rank:
 mov eax,2
 cmp byte ptr [ebp+1],3
 je rank_done
 mov eax,-1
 cmp byte ptr [ebp+1],2
 jne rank_done
 xor eax,eax
 mov dl,byte ptr [ebp]
 cmp dl,13
 je worker_yes
 cmp dl,23
 je worker_yes
 cmp dl,33
 je worker_yes
 cmp dl,43
 je worker_yes
 cmp dl,14
 je worker_yes
 cmp dl,24
 je worker_yes
 cmp dl,34
 je worker_yes
 cmp dl,44
 jne rank_done
worker_yes:
 inc eax
rank_done:
 ret

.org 0x300,0x90
# Entry just before the native clear-selection loop, with its original frame.
capture_selection:
 pushad
 mov dword ptr [0x65d814],0
 cmp dword ptr [esp+76],0x41dc3d
 jne capture_done
 movzx esi,word ptr [0x4b2640]
 xor edi,edi
capture_loop:
 test esi,esi
 jz capture_store
 cmp esi,2048
 jae capture_store
 cmp edi,18
 jae capture_store
 mov word ptr [0x65d820+edi*2],si
 inc edi
 imul eax,esi,124
 movzx esi,word ptr [eax+0x5044e5]
 jmp capture_loop
capture_store:
 mov dword ptr [0x65d814],edi
capture_done:
 popad
 xor eax,eax
 mov ax,word ptr [0x4b2640]
 nativejump 0x41bf66

.org 0x380,0x90
# Remove unrecruited Inn visitors after the native rectangle scan. The
# existing hired marker is shared by the UI, AI, and autocast eligibility.
filter_unhired:
 movzx esi,word ptr [0x4b2640]
 mov edi,2048
filter_unhired_loop:
 test esi,esi
 jz filter_unhired_done
 cmp esi,2048
 jae filter_unhired_done
 dec edi
 jz filter_unhired_done
 imul ebp,esi,124
 add ebp,0x5044a0
 movzx ebx,word ptr [ebp+0x45]
 cmp byte ptr [ebp+1],2
 jne filter_unhired_next
 test dword ptr [ebp+16],0x80
 jnz filter_unhired_next
 pushad
 mov eax,esi
 nativecall 0x41cb5c
 popad
filter_unhired_next:
 mov esi,ebx
 jmp filter_unhired_loop
filter_unhired_done:
 ret
