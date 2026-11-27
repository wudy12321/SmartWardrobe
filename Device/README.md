# 智慧衣柜下位机

STM32F103C8，HAL 库，主频 72 MHz。负责距离、温湿度采集，自动控制门、风扇、灯和蜂鸣器，并更新 OLED、上报串口状态。

[返回项目总说明](../README.md)

## 实物连接

<img src="../docs/images/hardware-photo.jpg" alt="智慧衣柜硬件实物连接" width="560">

## 引脚分配

| 模块信号 | 引脚 | 配置 |
|---|---|---|
| HC-SR04 Echo | PA0 | TIM2 输入捕获，上升沿与下降沿计算脉宽 |
| HC-SR04 Trig | PA1 | GPIO 输出，约 20 μs 触发脉冲 |
| DHT11 DATA | **PA11** | 开漏输出与输入切换 |
| SG90 信号 | PA6 | TIM3_CH1，20 ms PWM 周期 |
| 照明控制 | PA7 | 低电平开，高电平关 |
| 蜂鸣器控制 | PB0 | TIM1 中断翻转 GPIO，产生约 2.7 kHz 音调 |
| OLED SCL / SDA | PB6 / PB7 | I2C1，100 kHz |
| 风扇驱动信号 | PB8 | TIM4_CH3，20 kHz PWM |
| 串口 TX / RX | PA9 / PA10 | USART1，115200 8N1 |

DHT11 旧注释写的是 PA4，实际宏配置为 **PA11**，以表中配置为准。OLED 默认 7 位地址 `0x3C`，未应答时尝试 `0x3D`。

串口连接：**PA9/TX → USB 转串口 RX，GND 共地**。风扇、舵机和灯通过对应模块或驱动电路连接，GPIO 只提供控制信号。

## 任务与计时

`main.c` 完成 HAL、系统时钟、延时和串口初始化后，调用 `App_Init()`，随后在主循环中反复调用 `App_Task()`。

| 任务 | 目标周期 | 工作 |
|---|---|---|
| `App_TaskFast()` | 100 ms | 取距离、判断人员、触发下次测距、推进环境计时、更新输出 |
| `App_TaskSensor()` | 2 s | 读取 DHT11 并更新温湿度缓存 |
| `App_TaskDisplay()` | 500 ms | 填写 `SystemView`，交给 OLED 显示 |
| `App_TaskLog()` | 2 s | 打印状态帧 |

当前没有 RTOS，任务按时间差轮询；驱动中的短延时和通信会占用主循环时间。APP 毫秒计时采用 **DWT**，SysTick 用于延时；TIM1～TIM4 分别用于蜂鸣器、测距、舵机、风扇。

完整控制条件见[总说明的自动控制逻辑](../README.md#自动控制逻辑)。故障时的处理如下：

- 超声波结果不在 2～400 cm 或未取得有效回波：上报 `dist=INVALID`，人员判断按远距离处理。
- DHT11 读取失败：温湿度显示 `--`，清除环境报警计时，撤销通风需求；门与灯仍按人员状态控制。

## 串口协议

**115200、8 数据位、无校验、1 停止位、无流控**；每 2 秒左右一帧，以 `\r\n` 结束：

```text
[t=12000ms] servo_cmd=180deg fan=OFF dist=30.2cm temp=24C humi=48%RH dht=OK alarm=OFF buzzer=OFF
```

| 字段 | 含义与取值 |
|---|---|
| `t` | 设备毫秒计时值 |
| `servo_cmd` | 舵机命令角度：`0deg` 关、`180deg` 开，没有位置反馈 |
| `fan` | 风扇开关：`ON` / `OFF` |
| `dist` | 距离，单位 cm，保留一位小数；无效时为 `INVALID` |
| `temp` / `humi` | 整数温度与湿度；无效时为 `--C` / `--%RH` |
| `dht` | `OK` 有效、`ERROR` 读取失败、`WAIT` 尚未读到 |
| `alarm` / `buzzer` | 报警请求 / 上报瞬间是否鸣叫，均为 `ON` / `OFF` |

报警采用每 2 秒一组的双声节拍：响 200 ms、停 200 ms、再响 200 ms，其余时间静音。因此 `alarm=ON` 时，`buzzer` 也可能为 `OFF`。

字段顺序、名称和单位需与上位机 `telemetry.cpp` 一致。当前报文不包含人员、照明和风扇占空比的独立字段。

## 编译与烧录

1. 用 Keil µVision 打开 [base_proj_temp.uvprojx](Projects/MDK/base_proj_temp.uvprojx)，使用工程配置的 ARM Compiler 5.06 update 7。
2. 按引脚表连接模块，执行 Rebuild，确认构建无误。
3. 使用实际下载器烧录，输出 HEX 位于 `Output/base_proj_temp.hex`，复位后观察 OLED。
4. 连接上位机检查报文，再逐项验证靠近开门、离开关门、超限通风和持续异常报警。同一 COM 口不要同时由串口助手和上位机打开。
