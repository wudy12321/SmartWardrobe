#ifndef __OLED_H
#define __OLED_H

//显示接口使用 APP 汇总的系统状态
#include "./APP/system_view.h"

//设备地址宏定义
#define DEV_ADDR     0x78
//命令模式宏定义
#define CMD_MODE     0x00
//数据模式宏定义
#define DATA_MODE    0x40

//屏幕宽度(列数)
#define OLED_WIDTH   128
//屏幕高度(行数)
#define OLED_HEIGHT  64
//屏幕分成8页,每页8行
#define OLED_PAGE    8

//初始化
void OLED_Init(void);
//显示系统状态:一帧数据刷一屏
void OLED_ShowStatus(SystemView * view);

#endif
