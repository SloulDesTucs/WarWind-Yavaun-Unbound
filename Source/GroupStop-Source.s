# Keep native Stop available for a mixed busy/idle group.
# All other commands retain the native intersection of available commands.
# Stop remains native command bit 2 and uses its existing selected-unit loop,
# order queue, tactical-pause behavior, keyboard binding, and action icon.
# Payload VA 0x65F800; native intersection site 0x44E897.
.intel_syntax noprefix
.text
.global _GroupStop
.macro nativecall target
 .byte 0xe8
 .long \target - (0x65f800 + . - _GroupStop + 4)
.endm
.macro nativejump target
 .byte 0xe9
 .long \target - (0x65f800 + . - _GroupStop + 4)
.endm
_GroupStop:
 push eax
 mov eax,esi
 # First member starts from native all-ones sentinel, not a real Stop vote.
 cmp di,word ptr [0x4b2640]
 je original
 nativecall 0x65c100
 jne original
 or eax,dword ptr [ebx+0x4b60f6]
 and eax,4
 and esi,dword ptr [ebx+0x4b60f6]
 or esi,eax
 pop eax
 nativejump 0x44e89d
original:
 and esi,dword ptr [ebx+0x4b60f6]
 pop eax
 nativejump 0x44e89d

