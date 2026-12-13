#include "stm32g0xx.h"

void delay_ms(uint32_t ms)
{
    for (uint32_t i = 0; i < ms; i++)
    {
        for (volatile uint32_t j = 0; j < 2500; j++) {} 
    }
}

int main(void)
{
    while(1){
        // RCC->CFGR &= ~(RCC_CFGR_SW);
        // RCC->CFGR |= (0x02U << RCC_CFGR_SW_Pos);
        // while (!(RCC->CFGR & RCC_CFGR_SWS)) {};
        // delay_ms(4000);
        // RCC->CFGR &= ~(RCC_CFGR_SW);
        // while (RCC->CFGR & RCC_CFGR_SWS) {};
        // delay_ms(1000);
    }
}