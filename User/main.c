#include "stm32f10x.h"
#include "Spi/bsp_Spi.h"
#include "Delay/delay.h"
#include "bsp_GeneralTim.h"
#include "math.h"

#define A_MIN   20.0f
#define A_MAX   110.0f
#define B_MIN   20.0f
#define B_MAX   110.0f

float flap_freq = 8.0f; // 8hz

float Kp = 4.0f;
float deadband = 1.0f;

float gen_target(float t, float minv, float maxv)
{
    float center = (minv + maxv) * 0.5f;
    float amp    = (maxv - minv) * 0.5f;
    return center + amp * sinf(2.0f * 3.1415926f * flap_freq * t);
}

void MotorA_Set(float duty)
{
    if(duty >= 0)
    {
        GENERAL_TIM_SetDutyPercent(1, duty);
        GENERAL_TIM_SetDutyPercent(2, 0);
    }
    else
    {
        GENERAL_TIM_SetDutyPercent(1, 0);
        GENERAL_TIM_SetDutyPercent(2, -duty);
    }
}

void MotorB_Set(float duty)
{
    if(duty >= 0)
    {
        GENERAL_TIM_SetDutyPercent(3, 0);
        GENERAL_TIM_SetDutyPercent(4, duty);
    }
    else
    {
        GENERAL_TIM_SetDutyPercent(3, -duty);
        GENERAL_TIM_SetDutyPercent(4, 0);
    }
}
float angleA  = 0;
float angleB  = 0;
int main(void)
{
    SystemInit();
    delay_init();
    GENERAL_TIM_Init();
    SPI5012B_Init();

    float t = 0;
    float dt = 0.001f;

    while(1)
    {
        angleA = TLE5012B_ReadAngle_A();    // 越大越上扬
        float targetA = gen_target(t, A_MIN, A_MAX);

        float errA = targetA - angleA;
        if(fabs(errA) < deadband) errA = 0;

        float pwmA = Kp * errA;
        if(pwmA > 100) pwmA = 100;
        if(pwmA < -100) pwmA = -100;
        MotorA_Set(pwmA);

        float angleB_raw = TLE5012B_ReadAngle_B();
        float angleB = (B_MIN + B_MAX) - angleB_raw;  // 转到A的观察角度

        float targetB = gen_target(t, B_MIN, B_MAX);

        float errB = targetB - angleB;
        if(fabs(errB) < deadband) errB = 0;

        float pwmB = Kp * errB;
        if(pwmB > 100) pwmB = 100;
        if(pwmB < -100) pwmB = -100;
        MotorB_Set(pwmB);

        delay_us(1000);
        t += dt;
    }
}
