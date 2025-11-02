.intel_syntax noprefix
.section .note.GNU-stack

.section .text

.global TreeSum
TreeSum:
    push rbx
    push r12
    sub rsp, 8

    mov r12, rdi


    mov rbx, 0
    test r12, r12
    jz .ret0

    mov rax, [r12]
    add rbx, rax

    mov rdi, [r12 + 8]
    test rdi, rdi
    jz .after_left
    call TreeSum
    add rbx, rax

.after_left:
    mov rdi, [r12 + 16]
    test rdi, rdi
    jz .ret0
    call TreeSum
    add rbx, rax    
.ret0:
    add rsp, 8
    mov rax, rbx
    pop r12
    pop rbx
    ret
