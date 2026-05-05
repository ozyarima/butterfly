#include "stm32f10x.h"
#include "adc.h"
#include "Delay/delay.h"
#include "bsp_GeneralTim.h"
#include "IBUS.h"
#include "math.h"

#define CH_FORWARD     6  // CH7
#define CH_REVERSE     7  // CH8
#define CH_THROTTLE    2  // CH3

#define REVERSE_SPEED 20.0f

// 堵转检测参数
#define STALL_THRESHOLD 3.0f    // ADC值变化小于此值视为"没动"
#define STALL_CYCLES    200     // 连续N个周期"没动"判定为堵转
// 极限位置的adc值
float ADC_A_MIN_raw = 1300.0f;
float ADC_A_MAX_raw = 2700.0f;
float ADC_B_MIN_raw = 1200.0f;
float ADC_B_MAX_raw = 2400.0f;
float ADC_A_CLOSE_raw = 3580.0f;
float ADC_B_CLOSE_raw = 730.0f;

float safezone = 200.0f;

void MotorA_Set(float duty)
{
    float pwm = fabs(duty);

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

uint16_t adc1_raw = 0;
uint16_t adc2_raw = 0;
float target_duty = 0.0f;
int dirA = -1;
int dirB = 1;
int global_dir = 1;
uint32_t disconnect_cnt = 0;

uint16_t last_adcA = 0;
uint16_t last_adcB = 0;
uint32_t stall_cntA = 0;
uint32_t stall_cntB = 0;

// 堵转检测：PWM>0 但ADC在N个周期内几乎不动，判定堵转
uint8_t check_stall(uint16_t current_adc, uint16_t last_adc, uint32_t *stall_cnt, float current_pwm)
{
    if (current_pwm < 1.0f)
    {
        *stall_cnt = 0;
        return 0;
    }

    if (fabs((float)current_adc - (float)last_adc) < STALL_THRESHOLD)
    {
        (*stall_cnt)++;
        if (*stall_cnt > STALL_CYCLES)
            return 1;
    }
    else
    {
        *stall_cnt = 0;
    }
    return 0;
}

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

	SystemInit();
    delay_init();
    GENERAL_TIM_Init();
	MotorA_GPIO_Init();
	MotorB_GPIO_Init();
	ADC1_Init();
	ADC2_Init();
	IBUS_Init();

    while(1)
    {
		// ================= 遥控器断连保护 =================
		if (ibus_update_flag)
		{
			ibus_update_flag = 0;
			disconnect_cnt = 0;
		}
		else
		{
			disconnect_cnt++;
		}

		if (disconnect_cnt > 20000)
		{
			MotorA_Set(0.0f);
			MotorB_Set(0.0f);
			stall_cntA = 0;
			stall_cntB = 0;
			continue;
		}

		uint16_t speed_cmd = ibus_channel[CH_THROTTLE];
		uint16_t fw_cmd    = ibus_channel[CH_FORWARD];
		uint16_t rev_cmd   = ibus_channel[CH_REVERSE];
		adc2_raw = ADC2_GetValue();
		adc1_raw = ADC1_GetValue();

		if (fw_cmd > 1800 && rev_cmd < 1200)
		{
			target_duty = (speed_cmd - 1000) / 10.0f;

			if (target_duty < 0.0f) target_duty = 0.0f;
			if (target_duty > 100.0f) target_duty = 100.0f;

			float pwmA = 0.0f;
			float pwmB = 0.0f;

			if (global_dir == 1)
			{
				uint8_t a_arrived = (adc2_raw >= ADC_A_MAX_raw - safezone);
				uint8_t b_arrived = (adc1_raw <= ADC_B_MIN_raw + safezone);

				if (!a_arrived) pwmA = -target_duty;
				if (!b_arrived) pwmB = target_duty;

				if (a_arrived && b_arrived)
				{
					global_dir = -1;
				}
			}

			else if (global_dir == -1)
			{
				uint8_t a_arrived = (adc2_raw <= ADC_A_MIN_raw + safezone);
				uint8_t b_arrived = (adc1_raw >= ADC_B_MAX_raw - safezone);

				if (!a_arrived) pwmA = target_duty;
				if (!b_arrived) pwmB = -target_duty;

				if (a_arrived && b_arrived)
				{
					global_dir = 1;
				}
			}
			// 堵转检测
			if (check_stall(adc2_raw, last_adcA, &stall_cntA, fabs(pwmA))) pwmA = 0.0f;
			if (check_stall(adc1_raw, last_adcB, &stall_cntB, fabs(pwmB))) pwmB = 0.0f;

			MotorA_Set(pwmA);
			MotorB_Set(pwmB);
		}

		else if (rev_cmd > 1800 && fw_cmd < 1200)
		{
			if (adc2_raw >= ADC_A_CLOSE_raw) {
                MotorA_Set(-REVERSE_SPEED);
            } else {
                MotorA_Set(0.0f);
            }

            if (adc1_raw <= ADC_B_CLOSE_raw) {
                MotorB_Set(REVERSE_SPEED);
            } else {
                MotorB_Set(0.0f);
            }
		}

		else
		{
			MotorA_Set(0.0f);
			MotorB_Set(0.0f);
			stall_cntA = 0;
			stall_cntB = 0;
		}
		// 保存本周期ADC值供下周期堵转检测
		last_adcA = adc2_raw;
		last_adcB = adc1_raw;
    }
}
