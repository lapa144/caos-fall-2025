.intel_syntax noprefix

.section .note.GNU-stack

.text

.global AtomicStore
AtomicStore:
     mov     qword ptr [rdi], rsi
     ret

.global AtomicLoad
AtomicLoad:
    mov     rax, qword ptr [rdi]
    ret

.global AtomicFetchAdd
AtomicFetchAdd:
    lock xadd qword ptr [rdi], rsi
    mov     rax, rsi
    ret

.global AtomicExchange
AtomicExchange:
    mov     rax, rsi
    xchg    qword ptr [rdi], rax
    ret

