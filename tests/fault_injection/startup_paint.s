.syntax unified
.cpu cortex-m3
.thumb
.global Reset_Handler
.global Default_Handler
.section .isr_vector,"a",%progbits
.align 2
.word _estack
.word Reset_Handler
.rept 14
.word Default_Handler
.endr
.section .text.Reset_Handler
.thumb_func
Reset_Handler:
    @ paint 0x20000100 .. (SP-64) with 0xA5A5A5A5 (stack-painting for high-water measurement)
    ldr r0, =0x20000100
    mov r1, sp
    subs r1, r1, #64
    ldr r2, =0xA5A5A5A5
1:  str r2, [r0], #4
    cmp r0, r1
    blo 1b
    bl main
stop:
    b stop
.thumb_func
Default_Handler:
    b Default_Handler
