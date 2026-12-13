#include<clock.h>

/************************************************
Setup flash latency
To be used internally by clock
Configuring correct flash latency is must for
correct execution of code 
************************************************/
static void clock_setup_flash_latency(void) 
{
#ifdef SYSCLK_VALUE
    #if (SYSCLK_VALUE >= 48000000U)
      /*Flash needs 2 wait states*/
      FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | (0x04U << FLASH_ACR_LATENCY_Pos);
      while ((FLASH->ACR & FLASH_ACR_LATENCY) != (0x04U << FLASH_ACR_LATENCY_Pos)) {};
    #elif (SYSCLK >= 24000000U)
      /*Flash needs 1 wait states*/
      FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY) | (0x01U << FLASH_ACR_LATENCY_Pos);
      while ((FLASH->ACR & FLASH_ACR_LATENCY) != (0x01U << FLASH_ACR_LATENCY_Pos)) {};
    #else
      /*Flash needs 0 wait states*/
      FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY);
      while ((FLASH->ACR & FLASH_ACR_LATENCY)) {};
    #endif
#else
#error "SYSCLK_VALUE not configured in config.h\n"
#endif
}

/************************************************
Setup pll
When SYSCLK source is PLL, set PLL
IMPORTANT: only setups PLLRCLK
************************************************/
static void setup_pllrclk(pll_source pll_src){

    RCC->CR &= ~RCC_CR_PLLON;               // Turn PLL off before making changes
    while ((RCC->CR & RCC_CR_PLLRDY)){}     // Wait till pll is off
   
    /*Return if PLL Source is not selected*/
    if(PLL_NONE == pll_src){
        return;     
    }

    uint32_t temp = RCC->PLLCFGR;
    temp &= ~(  RCC_PLLCFGR_PLLSRC |        /*Clear pll source bits*/
                    RCC_PLLCFGR_PLLM |      /*Clear PLL M Divider*/
                    RCC_PLLCFGR_PLLN |      /*Clear PLL N Multiplier*/
                    RCC_PLLCFGR_PLLREN |    /*Clear PLL R Enable bit*/
                    RCC_PLLCFGR_PLLR        /*Clear PLL R Divider*/
                );
    if(PLL_HSI16 == pll_src){
        RCC->CR |= RCC_CR_HSION;
        while(!(RCC->CR & RCC_CR_HSIRDY)){}
        temp |= (0x02U << RCC_PLLCFGR_PLLSRC_Pos);  /*Select HSI16 as PLL Source*/
    }
    if(PLL_HSE == pll_src){
        RCC->CR |= RCC_CR_HSEON;
        while(!(RCC->CR & RCC_CR_HSERDY)){}
        temp |= (0x03U << RCC_PLLCFGR_PLLSRC_Pos);  /*Select HSE as PLL Source*/
    }

    /* Divide PLL source by M*/
    #if (PLLM_DIVIDER >= 1) && (PLLM_DIVIDER <= 8)
        temp |= ((PLLM_DIVIDER - 1) << RCC_PLLCFGR_PLLM_Pos);
    #else
        #error "Invalid value of PLLM_DIVIDER in config.h"
    #endif

    /*Multiply PLL (Fvco) by N*/
    #if (PLLN_MULTIPLIER >= 8) && (PLLN_MULTIPLIER <= 86)
        temp |= (PLLN_MULTIPLIER << RCC_PLLCFGR_PLLN_Pos);
    #else
        #error "Invalid value of PLLN_MULTIPLIER in config.h"
    #endif

    /*Divide Fvco by R*/
    #if (PLLR_DIVIDER >= 2) && (PLLR_DIVIDER <= 8)
        temp |= ((PLLR_DIVIDER - 1 ) << RCC_PLLCFGR_PLLR_Pos);
    #else
        #error "Invalid value of PLLR_DIVIDER in config.h"
    #endif 

    RCC->PLLCFGR = temp | RCC_PLLCFGR_PLLREN; /*Set PLL and enable PLLR*/

    RCC->CR |= RCC_CR_PLLON;                /* PLL ON */
    while (!(RCC->CR & RCC_CR_PLLRDY)){}    /*Wait till PLL is ready*/
}


/************************************************
Setup system clock SYSCLK
Takes input clock to be set as SYSCLK
Also configures PLL when PLL is used a s SYSCLK 
source
************************************************/
void setup_system_clock(sysclk_source clk_src, pll_source pll_src){
    uint32_t temp = 0;
    /*Setup flash latency first*/
    #if (SYSCLK_VALUE > 0) && (SYSCLK_VALUE <= 64000000U)
        clock_setup_flash_latency();
    #else
        #error "Invalid value of SYSCLK_VALUE in config.h"
    #endif

    // /*Set System clock source*/
    RCC->CR |= RCC_CR_HSION;                /* make sure HSI is on, Clearing RCC_CFGR_SW will switch to HSI*/
    while (! (RCC->CR & RCC_CR_HSIRDY)){}
    RCC->CFGR &= ~(RCC_CFGR_SW);
    while ((RCC->CFGR & RCC_CFGR_SWS) != 0x00U){}

    if(SYSCLK_HSISYS == clk_src){
        temp = 0x00U;
    }
    if(SYSCLK_HSE == clk_src){
        RCC->CR |= RCC_CR_HSEON;
        while(!(RCC->CR & RCC_CR_HSERDY)){}
        temp = 0x01U;
    }
    if(SYSCLK_PLLRCLK == clk_src){
         setup_pllrclk(pll_src);         /*when PLL is selected as sysclk source setup PLLRCLK*/
         temp = 0x02U;
    }
    /*uncomment when you have to use LSE/LSI for pll*/
    /*if(SYSCLK_LSI == clk_src){
        RCC->CSR |= RCC_CSR_LSION;
        while(!(RCC->CSR & RCC_CSR_LSIRDY)) {}
        temp = 0x03U;
    }
    if(SYSCLK_LSE == clk_src){
        RCC->APBENR1 |= RCC_APBENR1_PWREN;
        PWR->CR1 |= PWR_CR1_DBP;
        RCC->BDCR |= RCC_BDCR_LSEON;
        while(!(RCC->BDCR & RCC_BDCR_LSERDY)){}
        temp = 0x04U;
    }*/
    
    RCC->CFGR |= temp << RCC_CFGR_SW_Pos;
    while((RCC->CFGR & RCC_CFGR_SWS) != (temp << RCC_CFGR_SWS_Pos)){};
}
