#include <sys/syscall.h>

.intel_syntax noprefix
.section .note.GNU-stack

.section .rodata
newline:
    .ascii "\n"

.section .text
.global _start
_start:
    mov     r12, [rsp]
    lea     r13, [rsp+8]
    mov     r14, r12
    inc     r14
    shl     r14, 3
    add     r14, r13

    xor     rbx, rbx
argv_loop:
    cmp     rbx, r12
    jge     argv_done
    mov     rdi, [r13 + rbx*8]
    call    print_cstring_nl
    inc     rbx
    jmp     argv_loop

argv_done:
    mov     rax, SYS_write
    mov     rdi, 1
    lea     rsi, [rip + newline]
    mov     rdx, 1
    syscall

env_loop:
    mov     rdi, [r14]
    test    rdi, rdi
    je      all_done
    call    print_cstring_nl
    add     r14, 8
    jmp     env_loop

all_done:
    mov     rax, SYS_exit
    xor     rdi, rdi
    syscall

print_cstring_nl:
    mov     rsi, rdi
len_loop:
    cmp     byte ptr [rsi], 0
    je      len_done
    inc     rsi
    jmp     len_loop

len_done:
    mov     rdx, rsi
    sub     rdx, rdi

    mov     rax, SYS_write
    mov     rsi, rdi
    mov     rdi, 1
    syscall

    mov     rax, SYS_write
    mov     rdi, 1
    lea     rsi, [rip + newline]
    mov     rdx, 1
    syscall

    ret

