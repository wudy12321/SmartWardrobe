#include "fan.h"

//定义定时器句柄
TIM_HandleTypeDef g_fan_tim_handle;

//初始化
void FAN_Init(void)
{
	//时钟使能
	FAN_GPIO_CLK_ENABLE();
	FAN_TIM_CLK_ENABLE();

	//引脚配置:复用推挽输出
	GPIO_InitTypeDef gpio_struct;
	gpio_struct.Mode = GPIO_MODE_AF_PP;
	gpio_struct.Pin = FAN_GPIO_PIN;
	gpio_struct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(FAN_GPIO_PORT,&gpio_struct);

	//配置定时器:72MHz/(0+1)/(3599+1)=20kHz
	g_fan_tim_handle.Instance = FAN_TIM;
	g_fan_tim_handle.Init.Prescaler = FAN_PSC;
	g_fan_tim_handle.Init.Period = FAN_ARR;
	HAL_TIM_PWM_Init(&g_fan_tim_handle);

	//配置输出通道:PWM1模式，初始占空比为0
	TIM_OC_InitTypeDef tim_oc;
	tim_oc.OCMode = TIM_OCMODE_PWM1;
	tim_oc.OCPolarity = TIM_OCPOLARITY_HIGH;
	tim_oc.Pulse = 0;
	HAL_TIM_OC_ConfigChannel(&g_fan_tim_handle,&tim_oc,FAN_TIM_CHANNEL);

	//上电默认不转
	__HAL_TIM_SET_COMPARE(&g_fan_tim_handle,FAN_TIM_CHANNEL,0);
}

//开启风扇
void FAN_Start(void)
{
	HAL_TIM_PWM_Start(&g_fan_tim_handle,FAN_TIM_CHANNEL);
}

//停止风扇
void FAN_Stop(void)
{
	HAL_TIM_PWM_Stop(&g_fan_tim_handle,FAN_TIM_CHANNEL);
}

//设置占空比/转速:percent为0~100
void FAN_SetSpeed(uint8_t percent)
{
	//超出范围时按100处理
	if(percent>100) percent = 100;

	//把百分比换算成比较值
	uint16_t compare = (uint32_t)percent*(FAN_ARR+1)/100;
	__HAL_TIM_SET_COMPARE(&g_fan_tim_handle,FAN_TIM_CHANNEL,compare);
}
