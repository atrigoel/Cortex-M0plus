#ifndef __SYSTEM_CONFIG_H__
#define __SYSTEM_CONFIG_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Clock Values */
#define HSE_VALUE           0U          /*No HSE*/
#define HSI_VALUE           16000000U
#define LSI_VALUE           32000U
#define LSE_VALUE           32768U
#define SYSCLK_VALUE        64000000U

/* PLL Configuration parameters*/
#define PLLM_DIVIDER        4U          /*Divide PLL Source by 4*/
#define PLLN_MULTIPLIER     32U         /*Multiply PLL source by 32*/
/* PLL Calculation
    Fvco = PLL_CLOCK *(N/M); PLLR = Fvc0 / R; Select SYSCLK as PLLR
*/
#define PLLR_DIVIDER        2U          /*Divide Fvco by 2*/

#ifdef __cplusplus
}
#endif

#endif /*__SYSTEM_CONFIG_H__*/