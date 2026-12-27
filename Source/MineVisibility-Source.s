# Paused mine visibility, fixed .text VA 0x65e000.
# Reproduce the native type-5 draw gates at WW.EXE 0x4297b8..0x429821.
# Do not execute the native mine animation/timer updates while paused.
.intel_syntax noprefix
.text
.global _MineVisibility
_MineVisibility:
 pushad
 cmp byte ptr [esi],0
 jne visible
 mov al,byte ptr [0x4b342c]
 cmp al,byte ptr [esi+0x18]
 je visible
 cmp byte ptr [esi+8],0
 jne visible
 # Native signed coordinate conversion: mine position / 2 toward zero.
 movsx eax,word ptr [esi+6]
 cdq
 sub eax,edx
 sar eax,1
 movzx ecx,ax
 movsx eax,word ptr [esi+4]
 cdq
 sub eax,edx
 sar eax,1
 movzx ebx,ax
 movzx eax,byte ptr [0x4b342c]
 dec eax
 cwde
 mov edx,5
 .byte 0xe8
 .long 0x42aa9c - (0x65e000 + . - _MineVisibility + 4)
 test eax,eax
 jz hidden
visible:
 popad
 .byte 0xe9
 .long 0x650161 - (0x65e000 + . - _MineVisibility + 4)
hidden:
 popad
 .byte 0xe9
 .long 0x650180 - (0x65e000 + . - _MineVisibility + 4)
