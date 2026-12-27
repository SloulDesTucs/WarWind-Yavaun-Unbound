# CmdPause: adapted from Artificial Remaster input.cpp / selection.cpp.
# Copyright (c) 2026 Jean-Laurent Rouzies, MIT; see bundled licence.
# Fixed .text VA 0x656000; state byte 0x657000 (inside launcher allocation).
.intel_syntax noprefix
.text
.global _DoubleClickEntry
.set find_thing, 0x422598
.set deselect_thing, 0x41cb5c
.set select_thing, 0x41c730
.set resume_wndproc, 0x414ef3
_DoubleClickEntry:
 push ebp
 mov ebp, esp
 push ebx
 push esi
 push edi
 sub esp, 48
 mov eax, [ebp+12]
 cmp eax, 0x100
 jne mouse_input
 cmp byte ptr [0x5440da], 0
 jne forward
 cmp dword ptr [0x4b25a4], 0x41fd58
 jne forward
 cmp word ptr [0x4b2648], 0
 jne forward
 cmp word ptr [0x4b26ca], 0
 jne forward
 cmp dword ptr [0x652000], 0
 jne forward
 mov eax, [ebp+16]
 cmp eax, 255
 ja forward
 movzx eax, byte ptr [eax+0x650200]
 cmp eax, 117
 jne forward
 test dword ptr [ebp+20], 0x40000000
 jnz handled
 xor byte ptr [0x659000], 1
 jmp handled
mouse_input:
 cmp eax, 0x8
 je reset_focus
 cmp eax, 0x1c
 jne check_release
 cmp dword ptr [ebp+16], 0
 je reset_focus
check_release:
 cmp eax, 0x202
 jne check_double
 cmp byte ptr [0x657000], 0
 je forward
 mov byte ptr [0x657000], 0
 mov dword ptr [0x4b33c4], 0
 mov dword ptr [0x4b33cc], -1
 jmp handled
reset_focus:
 mov byte ptr [0x657000], 0
 jmp forward
check_double:
 cmp eax, 0x203
 jne forward
 cmp dword ptr [0x4b25a4], 0x41fd58
 jne forward
 cmp word ptr [0x4b2648], 0
 jne forward
 cmp word ptr [0x4b26ca], 0
 jne forward
 cmp byte ptr [0x4b60ee], 1
 ja forward
 cmp dword ptr [0x4b2644], 0
 jne forward
 cmp byte ptr [0x5440e0], 0
 jne forward
 movsx eax, word ptr [0x4c2c25]
 cmp eax, 518
 jae forward
 movsx edx, word ptr [0x4c2c27]
 cmp edx, 453
 jae forward
 xor ebx, ebx
 .byte 0xe8
 .long 0x422598 - (0x656000 + . - _DoubleClickEntry + 4)
 test eax, eax
 jz forward
 cmp eax, 0x800
 jae forward
 imul esi, eax, 124
 add esi, 0x5044a0
 mov al, [esi+1]
 cmp al, 2
 je own_unit
 cmp al, 3
 jne forward
own_unit:
 mov al, [0x4b342c]
 cmp [esi+24], al
 jne forward
 test word ptr [esi+16], 0x20
 jnz forward
 movzx eax, word ptr [esi]
 mov [ebp-16], eax
 mov dword ptr [ebp-44], 2048
clear_selection:
 movzx eax, word ptr [0x4b2640]
 test eax, eax
 jz viewport
 cmp eax, 0x800
 jae update_current
 pushad
 .byte 0xe8
 .long 0x41cb5c - (0x656000 + . - _DoubleClickEntry + 4)
 popad
 dec dword ptr [ebp-44]
 jnz clear_selection
 jmp update_current
viewport:
 movzx eax, byte ptr [0x5440e5]
 mov [ebp-20], eax
 add eax, 22
 cmp eax, 192
 jbe x_end
 mov eax, 192
x_end:
 mov [ebp-24], eax
 movzx eax, byte ptr [0x5440e4]
 mov [ebp-32], eax
 add eax, 20
 cmp eax, 192
 jbe y_end
 mov eax, 192
y_end:
 mov [ebp-28], eax
next_row:
 mov eax, [ebp-32]
 cmp eax, [ebp-28]
 jae update_current
 mov eax, [ebp-20]
 mov [ebp-36], eax
next_tile:
 mov eax, [ebp-36]
 cmp eax, [ebp-24]
 jae end_row
 imul edx, [ebp-32], 192
 add edx, eax
 movzx edi, word ptr [edx*2+0x4f1f28]
 and edi, 0x7ff
 mov dword ptr [ebp-40], 2048
next_unit:
 test edi, edi
 jz end_tile
 imul esi, edi, 124
 add esi, 0x5044a0
 mov ax, [esi]
 cmp ax, [ebp-16]
 jne skip_unit
 mov al, [0x4b342c]
 cmp [esi+24], al
 jne skip_unit
 test word ptr [esi+16], 0x21
 jnz skip_unit
 pushad
 mov eax, edi
 xor edx, edx
 xor ebx, ebx
 mov ecx, 1
 push 0
 movzx esi, byte ptr [0x4b342c]
 push esi
 .byte 0xe8
 .long 0x41c730 - (0x656000 + . - _DoubleClickEntry + 4)
 popad
skip_unit:
 movzx edi, word ptr [esi+14]
 and edi, 0x7ff
 dec dword ptr [ebp-40]
 jnz next_unit
end_tile:
 inc dword ptr [ebp-36]
 jmp next_tile
end_row:
 inc dword ptr [ebp-32]
 jmp next_row
update_current:
 movzx eax, word ptr [0x4b2640]
 test eax, eax
 jz store_current
 cmp eax, 0x800
 jae empty_current
 imul edx, eax, 124
 cmp word ptr [edx+0x5044e5], 0
 je store_current
 mov eax, 0x801
 jmp store_current
empty_current:
 xor eax, eax
store_current:
 mov [0x4b274c], ax
 mov byte ptr [0x657000], 1
handled:
 xor eax, eax
 add esp, 48
 pop edi
 pop esi
 pop ebx
 pop ebp
 ret 16
forward:
 add esp, 48
 pop edi
 pop esi
 pop ebx
 pop ebp
 # Replay exactly the displaced original instructions.
 push ebx
 push esi
 push edi
 push ebp
 sub esp, 0x40
 .byte 0xe9
 .long 0x414ef3 - (0x656000 + . - _DoubleClickEntry + 4)
