.intel_syntax noprefix
.section .note.GNU-stack

.section .rodata
fmt: .asciz "%ld\n"

.text
.global Solve
.extern Process
.extern printf

Solve:
    push rbp
    mov rbp, rsp

    lea rax, [rip + after]
    push rax
    push rbp
    mov rbp, rsp
    jmp Process

after:
    lea rdi, [rip + fmt]
    mov rsi, rax
    xor eax, eax
    call printf

    mov rsp, rbp
    pop rbp
    ret    
