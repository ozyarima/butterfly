#include "delay.h"

static uint8_t fac_us = 0;

void delay_init(void)
{
    // SystemCoreClock = 72 MHz
    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL  = 0;

    fac_us = SystemCoreClock / 1000000;  // = 72 
}

void delay_us(uint32_t us)
{
    uint32_t ticks = us * fac_us;
    SysTick->LOAD = ticks;
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk;

    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0);

    SysTick->CTRL = 0;
}

void delay_ms(uint32_t ms)
{
    while(ms--)
        delay_us(1000);
}
