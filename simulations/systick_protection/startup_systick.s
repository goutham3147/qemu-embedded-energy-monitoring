.syntax unified
.cpu cortex-m3
.thumb

.global Reset_Handler
.global Default_Handler
.global SysTick_Handler

.section .isr_vector,"a",%progbits
.align 2

.word _estack
.word Reset_Handler

/* Cortex-M3 exception vectors 2 through 14 */
.rept 13
.word Default_Handler
.endr

/* Exception vector 15: SysTick */
.word SysTick_Handler

.section .text.Reset_Handler
.thumb_func

Reset_Handler:
    bl main

stop:
    b stop

.thumb_func
Default_Handler:
    b Default_Handler
