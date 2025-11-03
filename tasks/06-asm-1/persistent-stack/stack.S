.intel_syntax noprefix
.section .note.GNU-stack

.section .text

.global IncRef
IncRef:
    test rdi, rdi
    jz .ret
    inc  qword ptr [rdi + 8]
.ret:
    ret

.global DecRef
DecRef:
    test rdi, rdi
    jz .ret_dec

    push rbx

.loop:
    dec  qword ptr [rdi + 8]
    jnz  .pop_and_ret

    mov  rbx, [rdi]      
    call free           
    mov  rdi, rbx
    test rdi, rdi
    jnz  .loop

.pop_and_ret:
    pop  rbx
.ret_dec:
    ret

.global Push
Push:
    push r12
    push r13

    mov  r12, rdi       
    mov  r13, rsi       

    sub  rsp, 8          
    mov  rdi, 24
    call malloc
    add  rsp, 8

    mov  qword ptr [rax],  r12
    mov  qword ptr [rax + 8],  1
    mov  qword ptr [rax + 16], r13

    test r12, r12
    jz   .skip_incref
    sub  rsp, 8         
    mov  rdi, r12
    call IncRef
    add  rsp, 8
.skip_incref:
    pop  r13
    pop  r12
    ret

