#ifdef __APPLE__
#define COLUMN _drawColumnAsm
#else
#define COLUMN drawColumnAsm
#endif

.intel_syntax noprefix
.text

.macro column_loop shade
    .p2align 5
1:
    cvttsd2si eax, xmm0
    add rdi, 2560
    addsd xmm0, xmm1
    shl eax, 8
    mov eax, DWORD PTR [rsi+rax]

    .if \shade 
        shr eax, 1
        and eax, 0x007F7F7F
        or eax, 0xFF000000
    .endif

    mov DWORD PTR [rdi - 2560], eax
    dec ecx
    jnz 1b
    ret
.endm

.globl COLUMN

#ifndef __APPLE__
.type COLUMN, @function
#endif 

COLUMN: 
    test ecx, ecx
    jle 3f

    mov edx, edx
    mov r8d, r8d

    lea rdi, [rdi + rdx * 4]
    lea rsi, [rsi + r8 * 4]

    test r9d, r9d
    jnz 2f

    column_loop 0
2: 
    column_loop 1
3: 
    ret

#ifndef __APPLE__
.size COLUMN, .-COLUMN
.section .note.GNU-stack, "", @progbits
#endif