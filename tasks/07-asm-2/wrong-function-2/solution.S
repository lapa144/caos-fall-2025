.intel_syntax noprefix
.section .note.GNU-stack

.text
.global Solve
.extern Process
Solve:
    jmp Process + 4 
