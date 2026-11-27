#include "light.h"
#include "./SYSTEM/sys/sys.h"

#define LIGHT_PORT GPIOA
#define LIGHT_PIN  GPIO_PIN_7

//PA7低电平点亮
#define LIGHT_ON_LEVEL  GPIO_PIN_RESET//0
#define LIGHT_OFF_LEVEL GPIO_PIN_SET//1

//初始化
void Light_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
	//GPIOA时钟使能
    __HAL_RCC_GPIOA_CLK_ENABLE();

    //初始化 : 关灯
    HAL_GPIO_WritePin(LIGHT_PORT, LIGHT_PIN, LIGHT_OFF_LEVEL);
	
	//通用推挽输出
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
	//无上下拉
    gpio.Pull = GPIO_NOPULL;
	//PA7
	gpio.Pin = LIGHT_PIN;
	//低速
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
	
    HAL_GPIO_Init(LIGHT_PORT, &gpio);
}
//开灯
void Light_On(void)
{
    HAL_GPIO_WritePin(LIGHT_PORT, LIGHT_PIN, LIGHT_ON_LEVEL);
}
//关灯
void Light_Off(void)
{
    HAL_GPIO_WritePin(LIGHT_PORT, LIGHT_PIN, LIGHT_OFF_LEVEL);
}
