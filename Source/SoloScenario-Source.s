# CmdPause single-player custom scenario compatibility.
# Fixed .text VA 0x65b000. Called from 0x487805 with EAX = slot * 42.
# Original scenario data is untouched on disk. Multiplayer provider flag = 0.
# Scenario type flags: 0 closed, 1 human, 2 computer, 3 either.
# Assigned player IDs: 0xFF closed, 0xFE open, 0xFD computer; other IDs human.
.intel_syntax noprefix
.text
.global _SoloScenarioEntry
_SoloScenarioEntry:
 pushad
 cmp dword ptr [0x612550], 0
 je done
 cmp byte ptr [eax+0x6127c5], 1
 jne eligible
 mov byte ptr [eax+0x6127c5], 3
eligible:
 test byte ptr [eax+0x6127c5], 2
 jz done
 # Convert scenario record offset (42 bytes) to setup packet offset (14).
 mov ecx, 3
 xor edx, edx
 div ecx
 cmp dword ptr [eax+0x61a15a], 0xfe
 jne done
 mov dword ptr [eax+0x61a15a], 0xfd
done:
 popad
 cmp byte ptr [eax+0x6127c5], 0
 .byte 0xe9
 .long 0x48780c - (0x65b000 + . - _SoloScenarioEntry + 4)

# Play validator: match slots to the wizard's actual profile list.
# Player ID 0 is valid in single-player mode. Network local ID is not used.
.org 0x100
require_human:
 push ebx
 push ecx
 push edx
 push esi
 mov esi, eax
 pushad
 cmp dword ptr [0x612550], 0
 je allow_start
 xor ecx, ecx
 xor edx, edx
human_slot:
 test byte ptr [edx+0x6127c5], 1
 jz next_human_slot
 mov ebx, [ecx+0x61a15a]
 cmp ebx, 0xfd
 je next_human_slot
 cmp ebx, 0xfe
 je next_human_slot
 cmp ebx, 0xff
 je next_human_slot
 movzx eax, byte ptr [0x612564]
 cmp eax, 8
 jbe profile_count
 mov eax, 8
profile_count:
 xor edi, edi
 xor esi, esi
profile:
 cmp esi, eax
 jae next_human_slot
 cmp [edi+0x612565], ebx
 je allow_start
 add edi, 60
 inc esi
 jmp profile
next_human_slot:
 add ecx, 14
 add edx, 42
 cmp ecx, 112
 jb human_slot
 popad
 .byte 0xe9
 .long 0x486b19 - (0x65b000 + . - _SoloScenarioEntry + 4)
allow_start:
 popad
 .byte 0xe9
 .long 0x486aa2 - (0x65b000 + . - _SoloScenarioEntry + 4)
