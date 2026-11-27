#ifndef __HCSR04_H
#define __HCSR04_H

//导入依赖
#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"

//定义变量，记录距离 cm
extern volatile float distance;

//初始化
void HCSR04_Init(void);
//开始检测
void HCSR04_Start(void);

//只读诊断：保留现有 Init/Start/distance 接口，供串口观察捕获链路。
typedef struct
{
    uint32_t trigger_count;
    uint32_t capture_count;
    uint32_t rejected_count;
    uint16_t up_edge;
    uint16_t down_edge;
    uint16_t pulse_us;
    uint16_t counter;
    uint16_t ic_config;
    uint16_t edge_config;
    uint8_t  capture_seen;
    uint8_t  rise_seen;
    uint8_t  echo_high;
    uint8_t  timer_running;
} HCSR04_DebugInfo;

void HCSR04_GetDebugInfo(HCSR04_DebugInfo *info);


#endif
