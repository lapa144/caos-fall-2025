.intel_syntax noprefix
.section .note.GNU-stack

.text

.global my.args.forward
my.args.forward:
.extern process

    push rbp
    mov  rbp, rsp

    push rsi
    mov  rax, rdi
    mov  rdi, rdx
    mov  rsi, rax

    sub  rsp, 8
    mov  rdx, [rsp+8]
    call process

    add  rsp, 16
    neg  rax

    mov  rsp, rbp
    pop  rbp
    ret
