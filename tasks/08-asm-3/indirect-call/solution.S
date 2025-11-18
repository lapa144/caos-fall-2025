.intel_syntax noprefix
.section .note.GNU-stack

.text
.global Indirect.Call
Indirect.Call:
    push rbp
    mov rbp, rsp

    push rbx
    push rcx
    push r12
    push r13
    push r14
    push r15
    push rdi
    push rsi
    push rdx
    push r8
    push r9
    push r10
    push r11

    push rax
    sub rsp, 16

    mov rax, [rbp - 8]
    call rax

    mov [rbp - 128], rax

    mov rax, [rbp - 16]
    call rax

    mov rsi, rax
    mov rdi, [rbp - 128]

    mov rax, [rbp - 112]
    call rax

    add rsp, 16
    add rsp, 8

    pop r11
    pop r10
    pop r9
    pop r8
    pop rdx
    pop rsi
    pop rdi
    pop r15
    pop r14
    pop r13
    pop r12
    pop rcx
    pop rbx

    pop rbp
    ret
