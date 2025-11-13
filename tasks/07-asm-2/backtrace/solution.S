.intel_syntax noprefix
.section .note.GNU-stack


.section .rodata
fmt_addr:
    .asciz "%p\n"
me:
    .asciz "print_tb"

.section .text

.global print_tb
.extern printf
.extern puts

print_tb:
    push rbp
    mov  rbp, rsp

    lea  rdi, [rel me]
    call puts

    mov  rax, [rbp]

.loop:
    test rax, rax
    jz   .done

    mov  rsi, [rax + 8]
    lea  rdi, [rel fmt_addr]
    xor  eax, eax
    call printf

    mov  rax, [rax]
    jmp  .loop

.done:
    mov  rsp, rbp
    pop  rbp
    ret