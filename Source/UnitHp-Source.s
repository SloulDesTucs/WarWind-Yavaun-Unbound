# CmdPause damaged-unit bars, fixed .text VA 0x65a000.
# Reuses the game's visible-unit queue and native bordered box primitive.
# State byte 0x659000: 1=show, 0=hide. Buildings never enter these hooks.
.intel_syntax noprefix
.text
.global _UnitHpEntry
_UnitHpEntry:
 cmp byte ptr [esi+1], 2
 jne native_bar
 pushad
 call damaged_bar
 call progress_bar
 popad
 .byte 0xe9
 .long 0x42095c - (0x65a000 + . - _UnitHpEntry + 4)
native_bar:
 cmp byte ptr [0x4b76b9], 0
 .byte 0xe9
 .long 0x420802 - (0x65a000 + . - _UnitHpEntry + 4)
.org 0x80
vehicle_entry:
 mov [ebp-12], eax
 mov eax, ecx
 shl eax, 5
 pushad
 call damaged_bar
 call progress_bar
 popad
 .byte 0xe9
 .long 0x420b74 - (0x65a000 + . - _UnitHpEntry + 4)
.org 0x100
damaged_bar:
 cmp byte ptr [0x659000], 0
 je done
 cmp dword ptr [0x4b25a4], 0x41fd58
 jne done
 cmp word ptr [0x4b2648], 0
 jne done
 cmp word ptr [0x4b26ca], 0
 jne done
 cmp dword ptr [0x652000], 0
 jne done
 test word ptr [esi+16], 0x20
 jnz done
 # Only fully visible enemies: no concealed-unit health information.
 mov al, [0x4b342c]
 cmp [esi+24], al
 je health
 mov eax, esi
 mov edx, 1
 .byte 0xe8
 .long 0x423830 - (0x65a000 + . - _UnitHpEntry + 4)
 test eax, eax
 jnz done
health:
 movzx eax, word ptr [esi+2]
 movzx edx, byte ptr [esi]
 cmp byte ptr [esi+1], 2
 jne vehicle_health
 imul eax, eax, 120
 movzx eax, word ptr [eax+0x4ea7b0]
 shl edx, 5
 movzx ebx, word ptr [edx+0x4b3c39]
 jmp scale
vehicle_health:
 cmp byte ptr [esi+1], 3
 jne done
 imul eax, eax, 40
 movzx eax, byte ptr [eax+0x4e9815]
 imul edx, edx, 28
 movzx ebx, word ptr [edx+0x4b4804]
scale:
 test eax, eax
 jz done
 test ebx, ebx
 jz done
 cmp eax, ebx
 jae done
 imul eax, eax, 24
 xor edx, edx
 div ebx
 test eax, eax
 jnz width_ok
 inc eax
width_ok:
 mov ecx, eax
 mov eax, [ebp-12]
 add eax, 152
 mov edx, [ebp-20]
 add edx, 72
 # A full border must fit in the map viewport; never paint over the HUD.
 cmp eax, 1
 jl done
 cmp eax, 493
 jg done
 cmp edx, 1
 jl done
 cmp edx, 449
 jg done
 push 0x5425a0
 push 6
 push 1
 push 24
 call friendly_owner
 jnc hostile
 push 0x4d
 jmp paint
hostile:
 push 0x0a
paint:
 mov ebx, 2
 .byte 0xe8
 .long 0x4444d8 - (0x65a000 + . - _UnitHpEntry + 4)
done:
 ret

.org 0x280
# Cdecl read-only progress callback; ESI is the queued visible unit, EBP its draw frame.
progress_bar:
 mov eax, dword ptr [0x652040]
 test eax,eax
 jz progress_done
 mov ecx,[ebp-12]
 add ecx,152
 mov edx,[ebp-20]
 add edx,72
 push edx
 push ecx
 push esi
 call eax
 add esp,12
progress_done:
 ret

# Return carry for your own or mutually allied player; preserve draw registers.
friendly_owner:
 pushad
 movzx eax, byte ptr [0x4b342c]
 movzx edx, byte ptr [esi+24]
 cmp eax, 1
 jb not_friendly
 cmp eax, 8
 ja not_friendly
 cmp edx, 1
 jb not_friendly
 cmp edx, 8
 ja not_friendly
 cmp eax, edx
 je is_friendly
 dec eax
 dec edx
 imul edi, eax, 257
 movzx ebx, byte ptr [edi+0x544198]
 bt ebx, edx
 jnc not_friendly
 imul edi, edx, 257
 movzx ebx, byte ptr [edi+0x544198]
 bt ebx, eax
 jnc not_friendly
is_friendly:
 popad
 stc
 ret
not_friendly:
 popad
 clc
 ret
