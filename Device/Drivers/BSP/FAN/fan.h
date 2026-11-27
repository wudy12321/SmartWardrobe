#ifndef __FAN_H
#define __FAN_H

//包含基础头文件
#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"

//引脚与定时器分配:PB8 / TIM4_CH3
#define FAN_GPIO_PORT 			GPIOB
#define FAN_GPIO_PIN 			GPIO_PIN_8
#define FAN_GPIO_CLK_ENABLE() 	__HAL_RCC_GPIOB_CLK_ENABLE()

#define FAN_TIM 				TIM4
#define FAN_TIM_CLK_ENABLE() 	__HAL_RCC_TIM4_CLK_ENABLE()
#define FAN_TIM_CHANNEL 		TIM_CHANNEL_3

//72MHz / (0+1) / (3599+1) = 20kHz
#define FAN_PSC 				0
#define FAN_ARR 				3599

//初始化(默认关闭风扇)
void FAN_Init(void);
//开启风扇
void FAN_Start(void);
//停止风扇
void FAN_Stop(void);
//设置占空比/转速(0~100)
void FAN_SetSpeed(uint8_t percent);

#endif
