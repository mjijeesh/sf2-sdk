    .syntax unified
    .cpu cortex-m3
    .thumb

    .global g_pfnVectors
    .global Reset_Handler

    .section .isr_vector,"a",%progbits
g_pfnVectors:
    .word _estack
    .word Reset_Handler

    .section .text.Reset_Handler
    .weak Reset_Handler
    .type Reset_Handler, %function
Reset_Handler:
    bl SystemInit
    bl main
LoopForever:
    b LoopForever
