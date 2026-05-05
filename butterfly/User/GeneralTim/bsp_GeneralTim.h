#ifndef __BSP_GENERALTIME_H
#define __BSP_GENERALTIME_H

#include "stm32f10x.h"   

// TB6612FNG 接线说明：
// PWMB = PA0 (TIM2_CH1)
// PWMA = PA1 (TIM2_CH2)

#define GENERAL_TIM                   TIM2
#define GENERAL_TIM_APBxClock_FUN     RCC_APB1PeriphClockCmd 
#define GENERAL_TIM_CLK               RCC_APB1Periph_TIM2

// PWM 频率配置 (72MHz / (PSC+1) / (ARR+1)) 
#define GENERAL_TIM_Period            99        // ARR
#define GENERAL_TIM_Prescaler         71        // PSC 

// PWMB 引脚宏定义 (PA0 -> TIM2_CH1)
#define GENERAL_TIM_CH1_GPIO_CLK      RCC_APB2Periph_GPIOA
#define GENERAL_TIM_CH1_PORT          GPIOA
#define GENERAL_TIM_CH1_PIN           GPIO_Pin_0

// PWMA 引脚宏定义 (PA1 -> TIM2_CH2)
#define GENERAL_TIM_CH2_GPIO_CLK      RCC_APB2Periph_GPIOA
#define GENERAL_TIM_CH2_PORT          GPIOA
#define GENERAL_TIM_CH2_PIN           GPIO_Pin_1

// 4. 函数声明
void GENERAL_TIM_Init(void);
void MotorA_GPIO_Init(void);
void MotorB_GPIO_Init(void); 
void GENERAL_TIM_SetCompare(uint8_t ch, uint16_t compare);
void GENERAL_TIM_SetDutyPercent(uint8_t ch, float percent);

#endif