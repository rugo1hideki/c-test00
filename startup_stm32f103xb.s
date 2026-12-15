.syntax unified
.cpu cortex-m3
.fpu softvfp
.thumb

.global g_pfnVectors
.global Default_Handler

.extern _estack
.extern _sidata
.extern _sdata
.extern _edata
.extern _sbss
.extern _ebss
.extern main

/* ============================================================================
 * Vector Table (must reside at 0x08000000)
 * ============================================================================ */
.section .isr_vector,"a",%progbits
.type g_pfnVectors, %object
g_pfnVectors:
    .word _estack               /* 0: Initial Stack Pointer */
    .word Reset_Handler         /* 1: Reset */
    .word NMI_Handler           /* 2: NMI */
    .word HardFault_Handler     /* 3: Hard Fault */
    .word MemManage_Handler     /* 4: MPU Fault */
    .word BusFault_Handler      /* 5: Bus Fault */
    .word UsageFault_Handler    /* 6: Usage Fault */
    .word 0                     /* 7: Reserved */
    .word 0                     /* 8: Reserved */
    .word 0                     /* 9: Reserved */
    .word 0                     /* 10: Reserved */
    .word SVC_Handler           /* 11: SVCall */
    .word DebugMon_Handler      /* 12: Debug Monitor */
    .word 0                     /* 13: Reserved */
    .word PendSV_Handler        /* 14: PendSV */
    .word SysTick_Handler       /* 15: SysTick */

    /* External Interrupts (STM32F103xB) */
    .word WWDG_IRQHandler       /* IRQ 0 */
    .word PVD_IRQHandler        /* IRQ 1 */
    .word TAMPER_IRQHandler     /* IRQ 2 */
    .word RTC_IRQHandler        /* IRQ 3 */
    .word FLASH_IRQHandler      /* IRQ 4 */
    .word RCC_IRQHandler        /* IRQ 5 */
    .word EXTI0_IRQHandler      /* IRQ 6: PA0 External Interrupt */

.size g_pfnVectors, .-g_pfnVectors

/* ============================================================================
 * Reset Handler: runs before main()
 * ============================================================================ */
.section .text.Reset_Handler
.weak Reset_Handler
.type Reset_Handler, %function
.thumb_func
Reset_Handler:
    /* 1. Copy .data initial values from Flash (_sidata) to SRAM (_sdata.._edata) */
    ldr r0, =_sdata
    ldr r1, =_edata
    ldr r2, =_sidata
    movs r3, #0
    b LoopCopyDataInit

CopyDataInit:
    ldr r4, [r2, r3]
    str r4, [r0, r3]
    adds r3, r3, #4

LoopCopyDataInit:
    adds r4, r0, r3
    cmp r4, r1
    bcc CopyDataInit

    /* 2. Zero-fill .bss in SRAM (_sbss.._ebss) */
    ldr r2, =_sbss
    ldr r4, =_ebss
    movs r3, #0
    b LoopFillZerobss

FillZerobss:
    str r3, [r2]
    adds r2, r2, #4

LoopFillZerobss:
    cmp r2, r4
    bcc FillZerobss

    /* 3. Jump to C main() */
    bl main

LoopForever:
    b LoopForever
.size Reset_Handler, .-Reset_Handler

/* ============================================================================
 * Default Handler & Weak Aliases
 * ============================================================================ */
.section .text.Default_Handler,"ax",%progbits
.thumb_func
Default_Handler:
Infinite_Loop:
    b Infinite_Loop
.size Default_Handler, .-Default_Handler

.weak NMI_Handler
.thumb_set NMI_Handler, Default_Handler

.weak HardFault_Handler
.thumb_set HardFault_Handler, Default_Handler

.weak MemManage_Handler
.thumb_set MemManage_Handler, Default_Handler

.weak BusFault_Handler
.thumb_set BusFault_Handler, Default_Handler

.weak UsageFault_Handler
.thumb_set UsageFault_Handler, Default_Handler

.weak SVC_Handler
.thumb_set SVC_Handler, Default_Handler

.weak DebugMon_Handler
.thumb_set DebugMon_Handler, Default_Handler

.weak PendSV_Handler
.thumb_set PendSV_Handler, Default_Handler

.weak SysTick_Handler
.thumb_set SysTick_Handler, Default_Handler

.weak WWDG_IRQHandler
.thumb_set WWDG_IRQHandler, Default_Handler

.weak PVD_IRQHandler
.thumb_set PVD_IRQHandler, Default_Handler

.weak TAMPER_IRQHandler
.thumb_set TAMPER_IRQHandler, Default_Handler

.weak RTC_IRQHandler
.thumb_set RTC_IRQHandler, Default_Handler

.weak FLASH_IRQHandler
.thumb_set FLASH_IRQHandler, Default_Handler

.weak RCC_IRQHandler
.thumb_set RCC_IRQHandler, Default_Handler

.weak EXTI0_IRQHandler
.thumb_set EXTI0_IRQHandler, Default_Handler
