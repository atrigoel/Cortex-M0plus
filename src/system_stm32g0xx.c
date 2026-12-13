#include "stm32g0xx.h"
#include <clock.h>
//#include <system/stm32g030_config.h>


/*  Uncomment to relocate vector Table in Internal SRAM. */
/* #define VECT_TAB_SRAM */
#define VECT_TAB_OFFSET  0x0U /* Vector Table offset must be a multiple of 0x100. */

#ifdef DEBUG_CLOCK
void test_setup_clock(void)
{
  RCC->IOPENR |= RCC_IOPENR_GPIOAEN;                          /*Enable clock for GPIOA, Needed to change GPIO registers*/
  GPIOA->MODER &= ~(GPIO_MODER_MODE8);                        /*Clearing PIN8 pon GPIOA*/
  GPIOA->MODER |= (0x02U << GPIO_MODER_MODE8_Pos);            /*Select Alternate function*/
  GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED8;                     /*Set Pin speed to very high*/       

  GPIOA->AFR[1] &= ~(GPIO_AFRH_AFSEL8); //AF0 on PA8

  RCC->CR |= RCC_CR_HSION;
  while (! (RCC->CR & RCC_CR_HSIRDY)){}

  RCC->CFGR &= ~(RCC_CFGR_MCOPRE | RCC_CFGR_MCOSEL);
  RCC->CFGR |= 4U << RCC_CFGR_MCOPRE_Pos; //divide by 16
  RCC->CFGR |= (0x01U << RCC_CFGR_MCOSEL_Pos); //SYSCLK Selected
}
#endif

void SystemInit(void)
{
#ifdef VECT_TAB_SRAM
  SCB->VTOR = SRAM_BASE | VECT_TAB_OFFSET; /* Vector Table Relocation in Internal SRAM */
#else
  SCB->VTOR = FLASH_BASE | VECT_TAB_OFFSET; /* Vector Table Relocation in Internal FLASH */
#endif
setup_system_clock(SYSCLK_PLLRCLK, PLL_HSI16);


#ifdef DEBUG_CLOCK
test_setup_clock(); //outpus clock signal to MCO for debug
#endif
}



