.intel_syntax noprefix
.section .note.GNU-stack

.text
.global Partition

Partition:
    push rbp
    mov  rbp, rsp

    push rbx

    xor eax, eax
    xor rdx, rdx

.loop:
    cmp eax, esi
    jge .done_loop

    movsx r9d, word ptr [rbx + rax*2]

    cmp  r9d, edi
    jg   .no_swap

    cmp eax, edx
    je  .only_inc_mid

    mov   r10w, word ptr [rbx + rdx*2]
    mov   word ptr [rbx + rax*2], r10w
    mov   word ptr [rbx + rdx*2], r9w

.only_inc_mid:
    inc  rdx

.no_swap:
    inc  eax
    jmp  .loop

.done_loop:
    pop  rbx
    leave
    ret

