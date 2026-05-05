#ifndef __BSP_TLE5012B_H
#define __BSP_TLE5012B_H

#include "stm32f10x.h"

/******************* 编码器 A （SPI1） *******************/
// SPI1: SCK-PA5  MISO-PA6  MOSI-PA7
// CS:   PA4
#define A_CS_PORT   GPIOA
#define A_CS_PIN    GPIO_Pin_4
#define A_CS_L()    GPIO_ResetBits(A_CS_PORT, A_CS_PIN)
#define A_CS_H()    GPIO_SetBits(A_CS_PORT, A_CS_PIN)

/******************* 编码器 B （SPI2） *******************/
// SPI2: SCK-PB13 MISO-PB14 MOSI-PB15
// CS:   PB12
#define B_CS_PORT   GPIOB
#define B_CS_PIN    GPIO_Pin_12
#define B_CS_L()    GPIO_ResetBits(B_CS_PORT, B_CS_PIN)
#define B_CS_H()    GPIO_SetBits(B_CS_PORT, B_CS_PIN)

/*********** TLE5012B 寄存器命令***********/
#define READ_ANGLE_VALUE   0x8021
#define READ_SPEED_VALUE   0x8025

/*********** 初始化与读写接口 ***********/
void SPI5012B_Init(void);

/* A 通道（SPI1） */
uint16_t TLE5012B_ReadRaw_A(void);     // 原始角度 0~65535
float    TLE5012B_ReadAngle_A(void);   // 角度 0~360 度
uint16_t TLE5012B_ReadSpeed_A(void);   // 角速度原始值

/* B 通道（SPI2） */
uint16_t TLE5012B_ReadRaw_B(void);
float    TLE5012B_ReadAngle_B(void);
uint16_t TLE5012B_ReadSpeed_B(void);

#endif
