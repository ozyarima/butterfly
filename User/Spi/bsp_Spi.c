#include "bsp_Spi.h"
#include "Delay/delay.h"

/*********************************************************
 * SPI1 / SPI2 初始化：完全正常的两路 SPI 主机模式
 *********************************************************/
void SPI5012B_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    SPI_InitTypeDef  SPI_InitStructure;

    /* 打开 GPIO 和 SPI 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                           RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_SPI1, ENABLE);

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);

    /******************** SPI1 -> 编码器 A ********************/
    // PA5(SCK), PA7(MOSI) 复用推挽输出
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5 ;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // PA6(MISO) 输入浮空
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;//PA7--MOSI--推挽输出
	GPIO_Init(GPIOA, &GPIO_InitStructure);

    // PA4(CS) 推挽输出
    GPIO_InitStructure.GPIO_Pin   = A_CS_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(A_CS_PORT, &GPIO_InitStructure);
    A_CS_H();   // 默认拉高

    /******************** SPI2 -> 编码器 B ********************/
    // PB13(SCK), PB15(MOSI) 复用推挽输出
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_13 ;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // PB14(MISO) 输入浮空
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_14;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;//PA7--MOSI--推挽输出
	GPIO_Init(GPIOB, &GPIO_InitStructure);
    // PB12(CS) 推挽输出
    GPIO_InitStructure.GPIO_Pin   = B_CS_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(B_CS_PORT, &GPIO_InitStructure);
    B_CS_H();

    /******************** SPI 公共配置（A / B 一样） ********************/
    SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex; // 全双工
    SPI_InitStructure.SPI_Mode      = SPI_Mode_Master;                 // 主机
    SPI_InitStructure.SPI_DataSize  = SPI_DataSize_16b;                // 16 位帧
    SPI_InitStructure.SPI_CPOL      = SPI_CPOL_Low;                    // 时钟空闲为低
    SPI_InitStructure.SPI_CPHA      = SPI_CPHA_2Edge;                  // 第二个边沿采样（CPHA=1）
    SPI_InitStructure.SPI_NSS       = SPI_NSS_Soft;                    // 软件管理 NSS
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_8; // 72/8=9MHz <10MHz
    SPI_InitStructure.SPI_FirstBit  = SPI_FirstBit_MSB;
    SPI_InitStructure.SPI_CRCPolynomial = 7;

    SPI_Init(SPI1, &SPI_InitStructure);
    SPI_Cmd(SPI1, ENABLE);

    SPI_Init(SPI2, &SPI_InitStructure);
    SPI_Cmd(SPI2, ENABLE);
}

/*********************************************************
 * 基础 SPI 16bit 读写：兼容你的 SPIx_ReadWriteByte 逻辑
 *********************************************************/
static uint16_t SPIx_ReadWrite16(SPI_TypeDef *SPIx, uint16_t data)
{
    uint16_t retry = 0;

    // 等待 TXE=1（发送缓冲空）
    while ( (SPIx->SR & SPI_SR_TXE) == 0 )
    {
        if (++retry > 200)
            return 0;
    }
    SPIx->DR = data;   // 发送

    retry = 0;
    // 等待 RXNE=1（接收缓冲非空）
    while ( (SPIx->SR & SPI_SR_RXNE) == 0 )
    {
        if (++retry > 200)
            return 0;
    }
    return SPIx->DR;   // 读 DR，清标志
}

/*********************************************************
 * 通讯流程和你原来的 ReadValue 完全一致：
 *  CS 拉低 -> 发送命令帧 -> 发送 0xFFFF 读取数据 -> CS 拉高
 *  返回值：((data & 0x7FFF) << 1)
 *********************************************************/

/********************* A 通道（SPI1） ************************/
static uint16_t TLE5012B_ReadValue_A(uint16_t cmd)
{
    uint16_t u16Data;

    A_CS_L();
    delay_us(1);

    SPIx_ReadWrite16(SPI1, cmd);      // 第 1 帧发送命令
    // 第 2 帧发 0xFFFF，只为了产生时钟，读回来的才是有效数据
    u16Data = SPIx_ReadWrite16(SPI1, 0xFFFF);
    
    A_CS_H();

    // 和你原来一样：保留 15bit，再左移一位
    u16Data = (u16Data & 0x7FFF) << 1;
    return u16Data;
}

uint16_t TLE5012B_ReadRaw_A(void)
{
    return TLE5012B_ReadValue_A(READ_ANGLE_VALUE);
}

float TLE5012B_ReadAngle_A(void)
{
    // 你原来是 *360 / 0x10000，这里一样
    return (float)TLE5012B_ReadRaw_A() * 360.0f / 65536.0f;
}

uint16_t TLE5012B_ReadSpeed_A(void)
{
    return TLE5012B_ReadValue_A(READ_SPEED_VALUE);
}

/********************* B 通道（SPI2） ************************/
static uint16_t TLE5012B_ReadValue_B(uint16_t cmd)
{
    uint16_t u16Data;

    B_CS_L();
    delay_us(1);

    SPIx_ReadWrite16(SPI2, cmd);      // SPI2 发命令
    u16Data = SPIx_ReadWrite16(SPI2, 0xFFFF);

    B_CS_H();

    u16Data = (u16Data & 0x7FFF) << 1;
    return u16Data;
}

uint16_t TLE5012B_ReadRaw_B(void)
{
    return TLE5012B_ReadValue_B(READ_ANGLE_VALUE);
}

float TLE5012B_ReadAngle_B(void)
{
    return (float)TLE5012B_ReadRaw_B() * 360.0f / 65536.0f;
}

uint16_t TLE5012B_ReadSpeed_B(void)
{
    return TLE5012B_ReadValue_B(READ_SPEED_VALUE);
}
