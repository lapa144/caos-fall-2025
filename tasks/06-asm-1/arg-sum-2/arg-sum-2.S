.intel_syntax noprefix
.section .note.GNU-stack

.section .text

.global ArgSumShort
ArgSumShort:
    mov rax, rdi
    add rax, [rsi]
    mov rdx, [rdx]
    add rax, [rdx]
    ret

.global ArgSumLong
ArgSumLong:
    mov rax, r9
    mov r10, [rsp + 8]
    add rax, [r10]
    mov r11, [rsp + 16]
    mov r11, [r11]
    add rax, [r11]
    ret
