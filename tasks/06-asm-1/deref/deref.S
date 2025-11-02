.intel_syntax noprefix
.section .note.GNU-stack

.section .text

.global Deref
Deref:
    mov rax, rdi
    cmp rsi, 0
    je .final
.L1:
    mov rax, [rax]
    add rsi, -1
    jnz .L1
.final:

    ret
