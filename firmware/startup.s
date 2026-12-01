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
    bl main

stop:
    b stop

.thumb_func
Default_Handler:
    b Default_Handler

