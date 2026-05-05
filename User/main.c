#include "stm32f10x.h"
#include "adc.h"
#include "Delay/delay.h"
#include "bsp_GeneralTim.h"
#include "IBUS.h"
#include "math.h"

#define CH_FORWARD     6  // CH7
#define CH_REVERSE     7  // CH8
#define CH_THROTTLE    2  // CH3 

#define REVERSE_SPEED 10.0f

void MotorA_Set(float duty)
{
    float pwm = fabs(duty);  // PWM 一律取正值

    if (duty >= 0)
    {
        // 正转方向
        GPIO_SetBits(GPIOA, GPIO_Pin_10);      // AIN1 = 1
        GPIO_ResetBits(GPIOA, GPIO_Pin_11);    // AIN2 = 0
    }
    else
    {
        // 反转方向
        GPIO_ResetBits(GPIOA, GPIO_Pin_10);    // AIN1 = 0
        GPIO_SetBits(GPIOA, GPIO_Pin_11);      // AIN2 = 1
    }

    // PWMA 为 PA1，对应定时器通道 2
    GENERAL_TIM_SetDutyPercent(2, pwm);
}

void MotorB_Set(float duty)
{
float pwm = fabs(duty);

    if(duty >= 0)
    {
        // 正转
        GPIO_SetBits(GPIOA, GPIO_Pin_9);      // BIN1 (PA9) = 1
        GPIO_ResetBits(GPIOA, GPIO_Pin_7);    // BIN2 (PA7) = 0
    }
    else
    {
        // 反转
        GPIO_ResetBits(GPIOA, GPIO_Pin_9);    // BIN1 (PA9) = 0
        GPIO_SetBits(GPIOA, GPIO_Pin_7);      // BIN2 (PA7) = 1
    }
    
    // PWMB 为 PA0，对应定时器通道 1 
    GENERAL_TIM_SetDutyPercent(1, pwm);
}

float debug_kp = 1.0f;
float target_duty = 0.0f;
uint32_t disconnect_cnt = 0; // 新增：断连计数器

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
   
		SystemInit();
    delay_init();
    GENERAL_TIM_Init();
		MotorA_GPIO_Init();
		MotorB_GPIO_Init();
//		ADC1_Init();
//		ADC2_Init();
		IBUS_Init();

		while(1)
    {
			// ================= 断连保护检测 =================
			if (ibus_update_flag) 
			{
					ibus_update_flag = 0;   // 收到新数据，清空标志位
					disconnect_cnt = 0;     // 重置超时计数器（喂狗）
			} 
			else 
			{
					disconnect_cnt++;       // 没收到数据，计数器累加
			}

			if (disconnect_cnt > 20000) 
			{
					MotorA_Set(0.0f);
					MotorB_Set(0.0f);
					continue; // 跳过下方所有的控制逻辑，强制保持停飞状态
			}
			
			uint16_t speed_cmd = ibus_channel[CH_THROTTLE];
			uint16_t fw_cmd    = ibus_channel[CH_FORWARD];
      uint16_t rev_cmd   = ibus_channel[CH_REVERSE];


			if (fw_cmd > 1800 && rev_cmd < 1200) 
			{
						target_duty = (speed_cmd - 1000) / 10.0f;
						
						if (target_duty < 0.0f) target_duty = 0.0f;
						if (target_duty > 100.0f) target_duty = 100.0f;

            MotorA_Set(-target_duty);
            MotorB_Set(target_duty);
			}
			else if (rev_cmd > 1800 && fw_cmd < 1200) 
			{

					MotorA_Set(REVERSE_SPEED);
					MotorB_Set(-REVERSE_SPEED);
			}
			else 
			{
					MotorA_Set(0.0f);
					MotorB_Set(0.0f);
			}

    }   
}

