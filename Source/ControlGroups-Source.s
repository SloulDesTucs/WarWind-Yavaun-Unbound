# CmdPause group controls, adapted from Artificial Remaster controls.cpp.
# Copyright (c) 2026 Jean-Laurent Rouzies, MIT; see bundled licence.
# Fixed .text VA 0x658000. Enter from the game's digit case with DL = '0'..'9'.
# The dispatcher's handled exit restores its saved registers and stack.
.intel_syntax noprefix
.text
.global _ControlGroupsEntry
_ControlGroupsEntry:
 cmp byte ptr [0x4b276d], 0 # logical Alt state, updated through CmdPause mapping
 jne done
 movzx eax, dl
 sub eax, 0x30
 cmp eax, 9
 ja done
 cmp dword ptr [0x652044],0
 je legacy_group
 pushad
 push eax
 call dword ptr [0x652044]
 add esp,4
 popad
 jmp done
legacy_group:
 cmp byte ptr [0x4b276c], 0 # logical Ctrl state
 je recall
 test eax, eax
 jz done                   # keep Ctrl+0 unchanged
 .byte 0xe8
 .long 0x47adac - (0x658000 + . - _ControlGroupsEntry + 4)
 jmp done
recall:
 .byte 0xe8
 .long 0x47ae00 - (0x658000 + . - _ControlGroupsEntry + 4)
done:
 .byte 0xe9
 .long 0x47b50c - (0x658000 + . - _ControlGroupsEntry + 4)
