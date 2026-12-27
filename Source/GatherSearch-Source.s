# Worker resource-search fallback, fixed .text VA 0x65E400.
# Native search runs first. Only an owned worker with no cargo and no local
# result tries expanding square rings over the 192x192 map. Resource checks,
# connected-region checks, path setup and gather commands remain native.
# This changes resource retargeting, not the game's movement/path solver.
.intel_syntax noprefix
.text
.global _GatherSearch
.macro nativecall target
 .byte 0xe8
 .long \target - (0x65e400 + . - _GatherSearch + 4)
.endm
.macro nativejump target
 .byte 0xe9
 .long \target - (0x65e400 + . - _GatherSearch + 4)
.endm
_GatherSearch:
 pushad
 call original
 test eax,eax
 jnz finish
 # Campaign/offline scenarios only; do not change multiplayer simulation.
 nativecall 0x65c100
 jne finish
 sub esp,40
 mov ebp,esp
 # Frame locals: thing, ext, centre x/y, mode, probe x/y, resource heading.
 mov edi,[ebp+56]
 test edi,edi
 jz none
 cmp edi,2048
 jae none
 imul ebx,edi,124
 add ebx,0x5044a0
 cmp byte ptr [ebx+1],2
 jne none
 mov al,byte ptr [0x4b342c]
 test al,al
 jz none
 cmp byte ptr [ebx+24],al
 jne none
 movzx eax,byte ptr [ebx]
 cmp eax,13
 je worker
 cmp eax,23
 je worker
 cmp eax,33
 je worker
 cmp eax,43
 jne none
worker:
 test word ptr [ebx+16],0x20
 jnz none
 movzx eax,word ptr [ebx+2]
 cmp eax,255
 jae none
 imul eax,eax,120
 add eax,0x4ea7a0
 cmp word ptr [eax+16],0
 je none
 cmp word ptr [eax+22],0
 jne none
 cmp word ptr [eax+24],0
 jne none
 mov [ebp],ebx
 mov [ebp+4],eax
 movzx edx,byte ptr [eax+20]
 and edx,7
 mov [ebp+28],edx
 mov eax,[ebp+64]
 cmp eax,1
 je mode_ok
 cmp eax,2
 jne none
mode_ok:
 mov [ebp+16],eax
 movsx eax,word ptr [ebx+4]
 movsx edx,word ptr [ebx+6]
 cmp eax,192
 jae none
 cmp edx,192
 jae none
 mov [ebp+8],eax
 mov [ebp+12],edx
 xor edi,edi
ring:
 mov esi,edi
 neg esi
horizontal:
 mov eax,[ebp+8]
 add eax,esi
 mov edx,[ebp+12]
 sub edx,edi
 call probe
 test eax,eax
 jnz found
 mov eax,[ebp+8]
 add eax,esi
 mov edx,[ebp+12]
 add edx,edi
 call probe
 test eax,eax
 jnz found
 inc esi
 cmp esi,edi
 jle horizontal
 mov esi,edi
 neg esi
 inc esi
vertical:
 cmp esi,edi
 jge next_ring
 mov eax,[ebp+8]
 sub eax,edi
 mov edx,[ebp+12]
 add edx,esi
 call probe
 test eax,eax
 jnz found
 mov eax,[ebp+8]
 add eax,edi
 mov edx,[ebp+12]
 add edx,esi
 call probe
 test eax,eax
 jnz found
 inc esi
 jmp vertical
next_ring:
 inc edi
 cmp edi,192
 jl ring
none:
 xor eax,eax
 jmp result
found:
 mov eax,1
result:
 add esp,40
finish:
 mov [esp+28],eax
 popad
 ret

# Probe a resource tile. Preserve loop registers around native Watcom calls.
probe:
 pushad
 cmp eax,192
 jae rejected
 cmp edx,192
 jae rejected
 mov [ebp+20],eax
 mov [ebp+24],edx
 # Native resource predicates: class 0/1 = trees; 6/7 = crystal deposits.
 cmp dword ptr [ebp+16],1
 jne crystal
 nativecall 0x424e4c
 jmp resource_checked
crystal:
 nativecall 0x424f08
resource_checked:
 test eax,eax
 jz rejected
 mov eax,[ebp+8]
 mov edx,[ebp+12]
 mov ebx,[ebp+20]
 mov ecx,[ebp+24]
 nativecall 0x48198c
 test eax,eax
 jz rejected
 push dword ptr [ebp+24]
 push dword ptr [ebp+20]
 mov eax,[ebp+56]
 mov edx,[ebp+28]
 mov ecx,[ebp+16]
 lea ebx,[ecx+6]
 nativecall 0x426044
 test eax,eax
 jz rejected
 # The native selector can return 1 even when its path request failed.
 # Accept only a gather/travel-to-gather command actually registered by it.
 mov ebx,[ebp+4]
 movzx eax,byte ptr [ebx+21]
 mov ecx,[ebp+16]
 add ecx,6
 cmp eax,ecx
 je registered
 add ecx,104
 cmp eax,ecx
 jne rejected
registered:
 # Same remembered resource location and heading as the native finder.
 mov ebx,[ebp+4]
 mov eax,[ebp+20]
 mov [ebx+12],ax
 mov eax,[ebp+24]
 mov [ebx+14],ax
 mov eax,[ebp+28]
 mov [ebx+88],al
 mov dword ptr [esp+28],1
 popad
 ret
rejected:
 mov dword ptr [esp+28],0
 popad
 ret

# Entry trampoline for the six stolen native prologue bytes.
original:
 push esi
 push edi
 push ebp
 sub esp,0x5c
 nativejump 0x42634a
