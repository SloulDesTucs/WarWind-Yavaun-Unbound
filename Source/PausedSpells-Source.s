# Paused spell orders: fixed .text VA 0x65e100, second entry 0x65e200.
# Keep the native spell validation and native deferred-order path.
# Only while paused, bypass both immediate callback routes and treat the
# range result as "not yet ready". Native code then stores the spell and
# target in the caster's ordinary command fields, which resume normally.
.intel_syntax noprefix
.text
.global _PausedSpells
_PausedSpells:
 cmp byte ptr [0x650000],0
 je instant_original
 # Native JE at 0x4551df selects normal validation instead of instant callback.
 cmp eax,eax
 jmp instant_resume
instant_original:
 cmp byte ptr [eax+0x4b63ed],0
instant_resume:
 .byte 0xe9
 .long 0x4551df - (0x65e100 + . - _PausedSpells + 4)
.org 0x100,0x90
range_entry:
 cmp byte ptr [0x650000],0
 jne defer
 test eax,eax
 jz defer
 .byte 0xe9
 .long 0x455403 - (0x65e100 + . - _PausedSpells + 4)
defer:
 .byte 0xe9
 .long 0x45553b - (0x65e100 + . - _PausedSpells + 4)
