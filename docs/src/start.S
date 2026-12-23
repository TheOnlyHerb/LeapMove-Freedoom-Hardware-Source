.syntax unified
.cpu cortex-a7
.arm

.global _start
.type _start, %function

.extern __bss_start
.extern __bss_end
.extern __init_array_start
.extern __init_array_end
.extern test_main

.section .text.start, "ax", %progbits
_start:
    ldr sp, =__stack_top

    ldr r0, =__bss_start
    ldr r1, =__bss_end
    mov r2, #0

clear_bss:
    cmp r0, r1
    strlo r2, [r0], #4
    blo clear_bss

    ldr r4, =__init_array_start
    ldr r5, =__init_array_end

run_constructors:
    cmp r4, r5
    bhs constructors_done
    ldr r3, [r4], #4
    blx r3
    b run_constructors

constructors_done:
    bl test_main

halt:
    b halt

.size _start, .-_start
