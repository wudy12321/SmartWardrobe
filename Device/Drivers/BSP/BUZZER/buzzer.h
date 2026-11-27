#ifndef __BUZZER_H
#define __BUZZER_H

#include "./SYSTEM/sys/sys.h"

/* 蜂鸣器: PB0, 低电平驱动, 无源(需要方波才会响) */
void Buzzer_Init(void);      /* 初始化, 默认不响 */
void Buzzer_On(void);        /* 开始鸣叫, 不阻塞 */
void Buzzer_Off(void);       /* 停止鸣叫 */
uint8_t Buzzer_IsOn(void);   /* 返回 1 表示正在鸣叫 */

#endif
