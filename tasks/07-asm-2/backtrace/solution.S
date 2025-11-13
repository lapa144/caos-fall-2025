.intel_syntax noprefix
.section .note.GNU-stack

.section .rodata
str_print_tb:
    .asciz "print_tb"
str_foo:
    .asciz "foo"
str_bar:
    .asciz "bar"
str_main:
    .asciz "main"

.section .text

.global print_tb
.extern puts
.extern foo
.extern bar
.extern main

print_tb:
    push rbp
    mov  rbp, rsp

    push rbx

    lea  rdi, [rip + str_print_tb]
    call puts

    mov  rbx, rbp

.loop:
    mov  rdx, [rbx + 8]
    mov  rbx, [rbx]
    test rbx, rbx
    jz   .done

    lea  r8,  [rip + foo]
    lea  r9,  [rip + bar]
    lea  r10, [rip + main]

    xor  rax, rax
    xor  rcx, rcx

    cmp  rdx, r8
    jb   .check_bar
    mov  rax, r8
    lea  rcx, [rip + str_foo]

.check_bar:
    cmp  rdx, r9
    jb   .check_main
    cmp  rax, r9
    jae  .check_main
    mov  rax, r9
    lea  rcx, [rip + str_bar]

.check_main:
    cmp  rdx, r10
    jb   .print_candidate
    cmp  rax, r10
    jae  .print_candidate

    lea  rdi, [rip + str_main]
    call puts
    jmp  .done

.print_candidate:
    test rcx, rcx
    jz   .loop

    mov  rdi, rcx
    call puts
    jmp  .loop

.done:
    pop  rbx
    leave
    ret

