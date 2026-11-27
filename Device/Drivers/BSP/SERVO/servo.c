#include "servo.h"

//定时器句柄
TIM_HandleTypeDef g_tim3_handle;

//初始化
void SG90_Init(void)
{
	//配置定时器外设
	g_tim3_handle.Instance = TIM3;
	//配置参数
	//20ms周期
	g_tim3_handle.Init.Period = 199;
	//0.1ms
	g_tim3_handle.Init.Prescaler = 7199;
	HAL_TIM_PWM_Init(&g_tim3_handle);
	
	//配置输出通道
	TIM_OC_InitTypeDef tim_oc;
	tim_oc.OCMode = TIM_OCMODE_PWM1;
	tim_oc.OCPolarity = TIM_OCPOLARITY_HIGH;
	//0.5ms
	tim_oc.Pulse = 5;
	HAL_TIM_OC_ConfigChannel(&g_tim3_handle,&tim_oc,TIM_CHANNEL_1);
	
	//启动PWM输出
	HAL_TIM_PWM_Start(&g_tim3_handle,TIM_CHANNEL_1);
}

//硬件初始化
void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
	GPIO_InitTypeDef gpio_struct;
	if(htim->Instance==TIM3)
	{
		//时钟使能
		__HAL_RCC_TIM3_CLK_ENABLE();
		__HAL_RCC_GPIOA_CLK_ENABLE();
		
		//引脚工作模式
		gpio_struct.Mode = GPIO_MODE_AF_PP;
		gpio_struct.Pin = GPIO_PIN_6;
		gpio_struct.Speed = GPIO_SPEED_FREQ_HIGH;
		HAL_GPIO_Init(GPIOA,&gpio_struct);
	}
}

//设置角度
void SG90_SetAngle(uint8_t angle)
{
	float ccr = angle*(1.0/9.0)+5;
	__HAL_TIM_SET_COMPARE(&g_tim3_handle,TIM_CHANNEL_1,(uint16_t)ccr);
}

/**
 * @brief  执行开门命令
 * @note   仅输出舵机动作命令，无位置传感器，不上报"已到位"（符合任务要求）
 *         本函数仅提供接口，最终舵机动作由上层仲裁统一调用
 */
void Servo_SetOpen(void)
{
    // 开门角度可根据实际机构实测调整，这里以180度为示例
    SG90_SetAngle(180);
}

/**
 * @brief  执行关门命令
 * @note   仅输出舵机动作命令，禁止本模块主动调用关门覆盖通风请求
 */
void Servo_SetClose(void)
{
    // 关门角度可根据实际机构实测调整，这里以0度为示例
    SG90_SetAngle(0);
}
