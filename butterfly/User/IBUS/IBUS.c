#include "IBUS.h"
#include <string.h>

// --- 全局变量定义 ---
uint16_t ibus_channel[10];            // 存放最终解析出的通道值
uint8_t FUSI_rx_buffer[USART_DMA_RX_BUFFER_MAX];      // DMA 直接搬运的目的地
uint8_t FUSI_data[USART_DMA_RX_BUFFER_MAX];           // 拷贝出来用于解析的缓存区

volatile uint8_t ibus_update_flag = 0;

/**
 * @brief  初始化 IBUS 所需的硬件 (USART2_RX + DMA1_Channel6)
 */
void IBUS_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    DMA_InitTypeDef DMA_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 1. 开启时钟：GPIOA, USART2, DMA1
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);

    // 2. 初始化所有的通道值为 1500 (摇杆回中，防止上电电机狂转)
    for(uint8_t i = 0; i < IBUS_USER_CHANNELS; i++) {
        ibus_channel[i] = 1500;
    }

    // 3. GPIO 初始化：PA3 -> USART2_RX (浮空输入或上拉输入)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 4. USART2 初始化：115200波特率, 8位数据, 1位停止, 无校验
    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx; // IBUS只需要接收
    USART_Init(USART2, &USART_InitStructure);

    // 5. DMA1 通道6 初始化 (USART2_RX 固定对应 DMA1_Channel6)
    DMA_DeInit(DMA1_Channel6);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART2->DR;          // 外设地址：串口数据寄存器
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)FUSI_rx_buffer;           // 内存地址：我们的数组
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;                         // 方向：外设到内存
    DMA_InitStructure.DMA_BufferSize = USART_DMA_RX_BUFFER_MAX;                // 缓冲区大小
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;           // 外设地址不增
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;                    // 内存地址自增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;    // 外设数据单位：字节
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;            // 内存数据单位：字节
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;                              // 正常模式 (收完一次停下，由中断重启)
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel6, &DMA_InitStructure);

    // 6. 中断优先级配置 (配置USART2中断)
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1; // 抢占优先级 (根据你工程实际情况调整)
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;        // 子优先级
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    // 7. 使能各个外设及中断
    USART_DMACmd(USART2, USART_DMAReq_Rx, ENABLE); // 开启 USART2 的 DMA 接收请求
    USART_ITConfig(USART2, USART_IT_IDLE, ENABLE); // 开启 USART2 空闲中断
    USART_Cmd(USART2, ENABLE);                     // 使能 USART2
    DMA_Cmd(DMA1_Channel6, ENABLE);                // 启动 DMA1 通道6
}

/**
 * @brief  解析提取出的 IBUS 数据
 * @note   此函数将在 USART2 空闲中断服务函数中被调用
 */
void IBUS_Parse_Data(void)
{
    uint16_t checksum_cal = 0;
    uint16_t checksum_ibus = 0;
    uint16_t channel_buffer[IBUS_MAX_CHANNELS] = {0};

    // 判断帧头是否正确：长度0x20，指令码0x40
    if(FUSI_data[0] == IBUS_LENGTH && FUSI_data[1] == IBUS_COMMAND)
    {
        checksum_cal = 0xFFFF - FUSI_data[0] - FUSI_data[1];

        // 解析通道数据并计算校验和
        for(int i = 0; i < IBUS_MAX_CHANNELS; i++)
        {
            channel_buffer[i] = (uint16_t)(FUSI_data[i * 2 + 3] << 8 | FUSI_data[i * 2 + 2]);
            checksum_cal = checksum_cal - FUSI_data[i * 2 + 3] - FUSI_data[i * 2 + 2];
        }

        // 提取遥控器发来的校验和
        checksum_ibus = (FUSI_data[31] << 8) | FUSI_data[30];

        // 校验比对，如果一致才更新全局变量
        if(checksum_cal == checksum_ibus)
        {
            for(int j = 0; j < IBUS_USER_CHANNELS; j++)
            {
                ibus_channel[j] = channel_buffer[j];
            }
						ibus_update_flag = 1;
        }
    }
}