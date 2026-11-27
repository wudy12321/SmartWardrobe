#include "iic.h"

//I2C句柄
I2C_HandleTypeDef g_i2c_handle;

//初始化, 只做逻辑配置, 引脚和时钟在 HAL_I2C_MspInit 里配
void IIC_Init(void)
{
	g_i2c_handle.Instance = I2C1;
	g_i2c_handle.Init.ClockSpeed = 100000;                          //100kHz, 线长/上拉不够时别提速
	g_i2c_handle.Init.DutyCycle = I2C_DUTYCYCLE_2;
	g_i2c_handle.Init.OwnAddress1 = 0;
	g_i2c_handle.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;     //7位地址
	g_i2c_handle.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
	g_i2c_handle.Init.OwnAddress2 = 0;
	g_i2c_handle.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	g_i2c_handle.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;        //允许从机拉低SCL拖时间

	(void)HAL_I2C_Init(&g_i2c_handle);
}

//硬件初始化: 时钟使能 + 引脚配置
void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
	GPIO_InitTypeDef gpio_struct;

	if (hi2c->Instance == I2C1)
	{
		__HAL_RCC_I2C1_CLK_ENABLE();
		__HAL_RCC_GPIOB_CLK_ENABLE();

		//I2C引脚必须复用开漏, 内部上拉做兜底, 没有4.7k时靠它
		gpio_struct.Mode = GPIO_MODE_AF_OD;
		gpio_struct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
		gpio_struct.Pull = GPIO_PULLUP;
		gpio_struct.Speed = GPIO_SPEED_FREQ_HIGH;
		HAL_GPIO_Init(GPIOB,&gpio_struct);
	}
}

//探测某个8位地址有没有器件应答
uint8_t IIC_Probe(uint16_t addr8)
{
	if (HAL_I2C_IsDeviceReady(&g_i2c_handle, addr8, 2U, 5U) != HAL_OK)
	{
		return 1;
	}
	return 0;
}
