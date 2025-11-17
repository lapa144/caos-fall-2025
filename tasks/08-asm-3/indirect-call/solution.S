.intel_syntax noprefix
.section .note.GNU-stack

.text
# uint64_t Indirect.Call(
#     uint64_t (*rax)(uint64_t, uint64_t),
#     uint64_t (*rbx)(),
#     uint64_t (*rcx)()
# );
.global Indirect.Call
Indirect.Call:
        sub rsp, 8

        push rbx
        push rcx
        push rdx
        push rsi
        push rdi
        push rbp
        push r8
        push r9
        push r10
        push r11
        push r12
        push r13
        push r14
        push r15

        mov r12, rax

        call rbx
        mov r13, rax

        call rcx
        mov r14, rax

        mov rdi, r13
        mov rsi, r14

        mov rax, r12
        call rax

        pop r15
        pop r14
        pop r13
        pop r12
        pop r11
        pop r10
        pop r9
        pop r8
        pop rbp
        pop rdi
        pop rsi
        pop rdx
        pop rcx
        pop rbx

        add rsp, 8

        ret
