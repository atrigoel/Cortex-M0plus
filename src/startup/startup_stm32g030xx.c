/* =============================================================================
 *  Minimal startup for STM32F0x1 (Cortex-M0) -- pure C version.
 *    - Defines the interrupt vector table (.isr_vector).
 *    - Reset_Handler: copies .data, zeroes .bss, runs SystemInit, 
 *      then calls main().
 *    - Provides weak default handlers for every exception/IRQ.
 *
 *  NOTE: On Cortex-M the hardware loads the initial stack pointer from the
 *  first vector-table entry at reset, so no assembly is needed to set SP.
 * ===========================================================================*/

#include <stdint.h>


/* ------------------------------------------------------------------------------
*   Symbols provided by the linker script
*  --------------------------------------------------------------------------- */
extern uint32_t _sidata;    /* pointer to .data values in FLASH */
extern uint32_t _sdata;     /* .data start in RAM               */
extern uint32_t _edata;     /* .data end in RAM                 */
extern uint32_t _sbss;      /* .bss start in RAM                */
extern uint32_t _ebss;      /* .bss end in RAM                  */
extern uint32_t _estack;    /* bottom of stack (end of RAM)     */


/* ------------------------------------------------------------------------------
*   External routines called during startup
*  --------------------------------------------------------------------------- */
extern void SystemInit(void);       /* early hw init (clocks, VTOR)     */
extern int main(void);              /* application entry point          */
/* extern void __libc_init_array(void); */ /* newlib: C++ ctors, constructor attrs */


/* ------------------------------------------------------------------------------
*   External routines called during startup
*  --------------------------------------------------------------------------- */
__attribute__((naked, noreturn))
void Reset_Handler(void)
{
    __asm volatile (
        "ldr r0, =_estack \n"
        "mov sp, r0       \n"   /* M0+: can't LDR directly into SP */
        "b   Reset_Handler_C \n"
    );
}

__attribute__((used, noreturn))
void Reset_Handler_C(void)
{
    /* Copy the .data segment from FLASH to SRAM */
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata)
    {
        *dst++ = *src++;
    }

    /* Zero-fill the .bss segment */
    for(dst = &_sbss; dst < &_ebss; dst++)
    {
        *dst = 0U;
    }

    /* Early hardware init (enables FPU, sets VTOR) */
    SystemInit();

    /* Run static constructors (C++ globals, __attribute__((constructor)),
     * newlib init hooks). Uncomment together with the extern declaration
     * above when using newlib features that need it. */
    /* __libc_init_array(); */

    /* Jump to application */
    main();

    /* If main returns, spin forever */
    for (;;) {
    }
}

/* Call static constructors manually if not using newlib */
void init_array(void)
{
    extern void (*__preinit_array_start[])(void);
    extern void (*__preinit_array_end[])(void);
    extern void (*__init_array_start[])(void);
    extern void (*__init_array_end[])(void);

    for (void (**p)(void) = __preinit_array_start; p < __preinit_array_end; p++) {
        (*p)();
    }
    for (void (**p)(void) = __init_array_start; p < __init_array_end; p++) {
        (*p)();
    }
}

/* --------------------------------------------------------------------------
 *  Default_Handler -- traps any unhandled interrupt
 * ------------------------------------------------------------------------ */
void Default_Handler(void)
{
    for (;;) 
    {
    }
}


/* --------------------------------------------------------------------------
 *  Weak aliases: every handler defaults to Default_Handler until overridden.
 *  Define a function with the same name in code to take over a handler.
 * ------------------------------------------------------------------------ */
 #define DEFAULT_HANDLER(name) \
    void name(void) __attribute__((weak, alias("Default_Handler")))

/* Cortex-M0 core exceptions */
DEFAULT_HANDLER(NMI_Handler);
DEFAULT_HANDLER(HardFault_Handler);
DEFAULT_HANDLER(SVC_Handler);
DEFAULT_HANDLER(PendSV_Handler);
DEFAULT_HANDLER(SysTick_Handler);

/* STM32F0x1 external interrupts */
DEFAULT_HANDLER(WWDG_IRQHandler);
DEFAULT_HANDLER(RTC_TAMP_IRQHandler);
DEFAULT_HANDLER(FLASH_IRQHandler);
DEFAULT_HANDLER(RCC_IRQHandler);
DEFAULT_HANDLER(EXTI0_1_IRQHandler);
DEFAULT_HANDLER(EXTI2_3_IRQHandler);
DEFAULT_HANDLER(EXTI4_15_IRQHandler);
DEFAULT_HANDLER(DMA1_Channel1_IRQHandler);
DEFAULT_HANDLER(DMA1_Channel2_3_IRQHandler);
DEFAULT_HANDLER(DMA1_Ch4_7_DMAMUX1_OVR_IRQHandler);
DEFAULT_HANDLER(ADC1_IRQHandler);
DEFAULT_HANDLER(TIM1_BRK_UP_TRG_COM_IRQHandler);
DEFAULT_HANDLER(TIM1_CC_IRQHandler);
DEFAULT_HANDLER(TIM3_IRQHandler);
DEFAULT_HANDLER(TIM6_IRQHandler);
DEFAULT_HANDLER(TIM7_IRQHandler);
DEFAULT_HANDLER(TIM14_IRQHandler);
DEFAULT_HANDLER(TIM15_IRQHandler);
DEFAULT_HANDLER(TIM16_IRQHandler);
DEFAULT_HANDLER(TIM17_IRQHandler);
DEFAULT_HANDLER(I2C1_IRQHandler);
DEFAULT_HANDLER(I2C2_IRQHandler);
DEFAULT_HANDLER(SPI1_IRQHandler);
DEFAULT_HANDLER(SPI2_IRQHandler);
DEFAULT_HANDLER(USART1_IRQHandler);
DEFAULT_HANDLER(USART2_IRQHandler);
DEFAULT_HANDLER(USART3_4_IRQHandler);


/* --------------------------------------------------------------------------
 *  Interrupt vector table for STM32F0x1
 *
 *  Placed at the very start of FLASH by the linker (.isr_vector section).
 *  Entry 0 is the initial stack pointer; the CPU loads it into SP at reset.
 *  Reserved slots are 0 (no handler).
 * ------------------------------------------------------------------------ */
typedef void (*vector_t)(void);

__attribute__((section(".isr_vector"), used))
const vector_t g_pfnVectors[] = {
                                            /* Address, Pos , Description           */
    (vector_t)(&_estack),                   /*  0x0000,     , Inital Stack pointer  */
    Reset_Handler,                          /*  0x0004,     , Reset                 */
    NMI_Handler,                            /*  0x0008, -14 , NMI                   */
    HardFault_Handler,                      /*  0x000C, -13 , Hard Fault            */
    0,                                      /*  0x0010, -12 , Reserved              */
    0,                                      /*  0x0014, -11 , Reserved              */
    0,                                      /*  0x0018, -10 , Reserved              */
    0,                                      /*  0x001C, -9  , Reserved              */
    0,                                      /*  0x0020, -8  , Reserved              */
    0,                                      /*  0x0024, -7  , Reserved              */
    0,                                      /*  0x0028, -6  , Reserved              */
    SVC_Handler,                            /*  0x002C, -5  , SVCall                */
    0,                                      /*  0x0030, -4  , Reserved              */
    0,                                      /*  0x0034, -3  , Reserved              */
    PendSV_Handler,                         /*  0x0038, -2  , PendSV                */
    SysTick_Handler,                        /*  0x003C, -1  , SysTick               */

    /* External Interrupts (STM32G0x0)    */
    WWDG_IRQHandler,                        /*  0x0040, 0   , Window WatchDog                               */
    0,                                      /*  0x0044, 1   , reserved                                      */
    RTC_TAMP_IRQHandler,                    /*  0x0048, 2   , RTC and TAMP interrupts                       */
    FLASH_IRQHandler,                       /*  0x004C, 3   , FLASH                                         */
    RCC_IRQHandler,                         /*  0x0050, 4   , RCC                                           */
    EXTI0_1_IRQHandler,                     /*  0x0054, 5   , EXTI Line 0 and 1                             */
    EXTI2_3_IRQHandler,                     /*  0x0058, 6   , EXTI Line 2 and 3                             */
    EXTI4_15_IRQHandler,                    /*  0x005C, 7   , EXTI Line 4 to 15                             */
    0,                                      /*  0x0060, 8   , Reserved                                      */
    DMA1_Channel1_IRQHandler,               /*  0x0064, 9   , DMA channel 1                                 */
    DMA1_Channel2_3_IRQHandler,             /*  0x0068, 10  , DMA1 Channel 2 and Channel 3                  */
    DMA1_Ch4_7_DMAMUX1_OVR_IRQHandler,      /*  0x006C, 11  , DMA1 Channel 4 to 7                           */
    ADC1_IRQHandler,                        /*  0x0070, 12  , ADC1                                          */
    TIM1_BRK_UP_TRG_COM_IRQHandler,         /*  0x0074, 13  , TTIM1 Break, Update, Trigger and Commutation  */
    TIM1_CC_IRQHandler,                     /*  0x0078, 14  , TIM1 Capture Compare                          */
    0,                                      /*  0x007C, 15  , reserved                                      */
    TIM3_IRQHandler,                        /*  0x0080, 16  , TIM3                                          */
    TIM6_IRQHandler,                        /*  0x0084, 17  , TIM6                                          */
    TIM7_IRQHandler,                        /*  0x0088, 18  , TIM7                                          */
    TIM14_IRQHandler,                       /*  0x008C, 19  , TIM14                                         */
    TIM15_IRQHandler,                       /*  0x0090, 20  , TIM15                                         */
    TIM16_IRQHandler,                       /*  0x0094, 21  , TIM16                                         */
    TIM17_IRQHandler,                       /*  0x0098, 22  , TIM17                                         */
    I2C1_IRQHandler,                        /*  0x009C, 23  , I2C1                                          */
    I2C2_IRQHandler,                        /*  0x00A0, 24  , I2C2                                          */
    SPI1_IRQHandler,                        /*  0x00A4, 25  , SPI1                                          */
    SPI2_IRQHandler,                        /*  0x00A8, 26  , SPI2                                          */
    USART1_IRQHandler,                      /*  0x00AC, 27  , USART1                                        */
    USART2_IRQHandler,                      /*  0x00B0, 28  , USART2                                        */
    USART3_4_IRQHandler,                    /*  0x00B4, 29  , USART3 and USART4                             */
    0,                                      /*  0x00B8, 30  , Reserved                                      */
    0,                                      /*  0x00BC, 31  , Reserved                                      */
};      