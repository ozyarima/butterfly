#ifndef __IBUS_H
#define __IBUS_H

#include "stm32f10x.h"

// --- 宏定义 ---
#define IBUS_USER_CHANNELS      10      // 实际使用的通道数 (富斯i6x通常是6-10个)
#define IBUS_MAX_CHANNELS       14      // IBUS协议最大支持14通道
#define USART_DMA_RX_BUFFER_MAX 64      // DMA接收缓冲区大小

#define IBUS_LENGTH             0x20    // 协议固定长度 32字节
#define IBUS_COMMAND            0x40    // 协议固定指令码

// --- 外部变量声明 ---
// 只要在别的文件 #include "ibus.h"，就可以直接读取这个数组获取遥控器摇杆值
extern uint16_t ibus_channel[IBUS_USER_CHANNELS]; 
extern volatile uint8_t ibus_update_flag;

// --- 内部使用的缓冲区声明 (供给中断服务函数使用) ---
extern uint8_t FUSI_rx_buffer[USART_DMA_RX_BUFFER_MAX];
extern uint8_t FUSI_data[USART_DMA_RX_BUFFER_MAX];

// --- 函数声明 ---
void IBUS_Init(void);
void IBUS_Parse_Data(void);

#endif