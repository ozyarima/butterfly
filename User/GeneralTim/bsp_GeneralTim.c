#include "bsp_GeneralTim.h"
// ARR ：自动重装载寄存器的值
// CLK_cnt：计数器的时  72M/(psc+1) = 1MHZ
// PWM 信号的周期 T = ARR * (1/CLK_cnt) = ARR*(PSC+1) / 72M =
// 占空比P=CCR/(ARR+1)
void GENERAL_TIM_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(GENERAL_TIM_CH1_GPIO_CLK, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = GENERAL_TIM_CH1_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP; // 复用
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GENERAL_TIM_CH1_PORT, &GPIO_InitStructure);

    RCC_APB2PeriphClockCmd(GENERAL_TIM_CH2_GPIO_CLK, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = GENERAL_TIM_CH2_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GENERAL_TIM_CH2_PORT, &GPIO_InitStructure);

    RCC_APB2PeriphClockCmd(GENERAL_TIM_CH3_GPIO_CLK, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = GENERAL_TIM_CH3_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GENERAL_TIM_CH3_PORT, &GPIO_InitStructure);

    RCC_APB2PeriphClockCmd(GENERAL_TIM_CH4_GPIO_CLK, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = GENERAL_TIM_CH4_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GENERAL_TIM_CH4_PORT, &GPIO_InitStructure);

    GENERAL_TIM_APBxClock_FUN(GENERAL_TIM_CLK, ENABLE);

    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_TimeBaseStructure.TIM_Period            = GENERAL_TIM_Period;    // ARR
    TIM_TimeBaseStructure.TIM_Prescaler         = GENERAL_TIM_Prescaler; // PSC
    TIM_TimeBaseStructure.TIM_ClockDivision     = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode       = TIM_CounterMode_Up; // 向上计数
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(GENERAL_TIM, &TIM_TimeBaseStructure);

    // 占空比配置
    uint16_t CCR1_Val = 5;
    uint16_t CCR2_Val = 4;
    uint16_t CCR3_Val = 3;
    uint16_t CCR4_Val = 2;

    TIM_OCInitTypeDef TIM_OCInitStructure;
    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity  = TIM_OCPolarity_High;

    TIM_OCInitStructure.TIM_Pulse = CCR1_Val;
    TIM_OC1Init(GENERAL_TIM, &TIM_OCInitStructure);
    TIM_OC1PreloadConfig(GENERAL_TIM, TIM_OCPreload_Enable);

    TIM_OCInitStructure.TIM_Pulse = CCR2_Val;
    TIM_OC2Init(GENERAL_TIM, &TIM_OCInitStructure);
    TIM_OC2PreloadConfig(GENERAL_TIM, TIM_OCPreload_Enable);

    TIM_OCInitStructure.TIM_Pulse = CCR3_Val;
    TIM_OC3Init(GENERAL_TIM, &TIM_OCInitStructure);
    TIM_OC3PreloadConfig(GENERAL_TIM, TIM_OCPreload_Enable);

    TIM_OCInitStructure.TIM_Pulse = CCR4_Val;
    TIM_OC4Init(GENERAL_TIM, &TIM_OCInitStructure);
    TIM_OC4PreloadConfig(GENERAL_TIM, TIM_OCPreload_Enable);

    TIM_CtrlPWMOutputs(GENERAL_TIM, ENABLE);
    TIM_Cmd(GENERAL_TIM, ENABLE);
}


void GENERAL_TIM_SetCompare(uint8_t ch, uint16_t compare)
{
    uint16_t max = GENERAL_TIM_Period; // ARR 值
    if (compare > max) compare = max;

    switch (ch)
    {
        case 1: TIM_SetCompare1(GENERAL_TIM, compare); break;
        case 2: TIM_SetCompare2(GENERAL_TIM, compare); break;
        case 3: TIM_SetCompare3(GENERAL_TIM, compare); break;
        case 4: TIM_SetCompare4(GENERAL_TIM, compare); break;
        default: break;
    }
}

// 按百分比设置占空比 (0.0 ~ 100.0)
void GENERAL_TIM_SetDutyPercent(uint8_t ch, float percent)
{
    if (percent < 0.0f) percent = 0.0f;
    if (percent > 100.0f) percent = 100.0f;

    // CCR = percent/100 * (ARR + 1)
    uint16_t arr_plus1 = (uint16_t)(GENERAL_TIM_Period + 1);
    uint16_t ccr = (uint16_t)((percent / 100.0f) * arr_plus1);
    if (ccr > GENERAL_TIM_Period) ccr = GENERAL_TIM_Period;

    GENERAL_TIM_SetCompare(ch, ccr);
}
