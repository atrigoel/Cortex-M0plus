#ifndef __CLOCK_SETUP_H__
#define __CLOCK_SETUP_H__

#include <stm32g0xx.h>
#include <system/config.h>

typedef enum{
    SYSCLK_HSISYS,
    SYSCLK_PLLRCLK,
    SYSCLK_HSE,
    SYSCLK_LSI,
    SYSCLK_LSE
}sysclk_source;

typedef enum{
    PLL_HSI16,
    PLL_HSE,
    PLL_NONE
}pll_source;

void setup_system_clock(sysclk_source clk_src, pll_source pll_src);

#endif /*__CLOCK_SETUP_H__*/