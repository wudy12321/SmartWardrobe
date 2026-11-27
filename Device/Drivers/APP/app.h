#ifndef __APP_H
#define __APP_H

#include <stdint.h>

//函数：App_Init
//作用：建立毫秒时基，初始化所有外设和两个判定模块，并给出上电默认输出
void App_Init(void);

//函数：App_Task
//作用：主循环任务，完成超声波采样、温湿度采集、状态判定和输出，全部非阻塞
void App_Task(void);

//函数：App_GetTick
//作用：返回上电以来经过的毫秒数，给 door.c 和 environment.c 当时间基准
uint32_t App_GetTick(void);

#endif
