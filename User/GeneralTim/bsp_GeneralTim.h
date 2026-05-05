#ifndef __BSP_GENERALTIME_H
#define __BSP_GENERALTIME_H

#include "stm32f10x.h"   
// PA8 TIM1_1 PA9 TIM1_2  AOUT         PA10 TIM1_3  PA11 TIM1_4 BOUT

#define GENERAL_TIM                   TIM1
#define GENERAL_TIM_APBxClock_FUN     RCC_APB2PeriphClockCmd
#define GENERAL_TIM_CLK               RCC_APB2Periph_TIM1
#define GENERAL_TIM_Period            9        // ARR
#define GENERAL_TIM_Prescaler         71       // PSC ¡ú 100kHz PWM

#define GENERAL_TIM_CH1_GPIO_CLK      RCC_APB2Periph_GPIOA
#define GENERAL_TIM_CH1_PORT          GPIOA
#define GENERAL_TIM_CH1_PIN           GPIO_Pin_8

#define GENERAL_TIM_CH2_GPIO_CLK      RCC_APB2Periph_GPIOA
#define GENERAL_TIM_CH2_PORT          GPIOA
#define GENERAL_TIM_CH2_PIN           GPIO_Pin_9

#define GENERAL_TIM_CH3_GPIO_CLK      RCC_APB2Periph_GPIOA
#define GENERAL_TIM_CH3_PORT          GPIOA
#define GENERAL_TIM_CH3_PIN           GPIO_Pin_10

#define GENERAL_TIM_CH4_GPIO_CLK      RCC_APB2Periph_GPIOA
#define GENERAL_TIM_CH4_PORT          GPIOA
#define GENERAL_TIM_CH4_PIN           GPIO_Pin_11

void GENERAL_TIM_Init(void);
void GENERAL_TIM_SetCompare(uint8_t ch, uint16_t compare);
void GENERAL_TIM_SetDutyPercent(uint8_t ch, float percent);


#endif	


