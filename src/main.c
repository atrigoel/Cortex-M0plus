/**
 * Blinks an LED connected from PA4 to ground through a current-limiting resistor.
 */

#include "stm32g0xx.h"

#define LED_PIN 4U

static void delay_approximately(void)
{
    for (volatile uint32_t i = 0U; i < 40000U; ++i)
    {
    }
}

int main(void)
{
    /* Enable the GPIOA peripheral clock. */
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN;
    (void)RCC->IOPENR;

    /* Configure PA4 as a general-purpose output. */
    GPIOA->MODER &= ~(3UL << (LED_PIN * 2U));
    GPIOA->MODER |= (1UL << (LED_PIN * 2U));
    GPIOA->OTYPER &= ~(1UL << LED_PIN);
    GPIOA->PUPDR &= ~(3UL << (LED_PIN * 2U));

    for (;;)
    {
        GPIOA->BSRR = (1UL << LED_PIN);
        delay_approximately();

        GPIOA->BSRR = (1UL << (LED_PIN + 16U));
        delay_approximately();
    }
}