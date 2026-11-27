#include "app.h"
#include "./SYSTEM/sys/sys.h"
#include "door.h"
#include "environment.h"
#include "system_view.h"
#include "./BSP/OLED/oled.h"
#include <stdio.h>

#include "./BSP/HCSR04/hcsr04.h"
#include "./BSP/DHT11/dht11.h"
#include "./BSP/FAN/fan.h"
#include "./BSP/LIGHT/light.h"
#include "./BSP/BUZZER/buzzer.h"
#include "./BSP/SERVO/servo.h"

//采样周期，单位：ms
#define APP_SAMPLE_PERIOD_MS     100U    //超声波测距时间间隔
#define APP_DHT11_PERIOD_MS     2000U    //DHT11采取时间间隔
#define APP_UART_PERIOD_MS      2000U    //串口每2秒打印一组状态
#define APP_OLED_PERIOD_MS       500U    //屏幕刷新频率

//超声波量程，单位：cm
#define APP_DISTANCE_MIN_CM        2U
#define APP_DISTANCE_MAX_CM      400U
#define APP_DISTANCE_FAR_CM      999U  //没测到时，假装距离是 999cm

//风扇占空比：100 表示全速（FAN_Start 只负责开输出，占空比要单独给）
#define APP_FAN_DUTY_PERCENT     50U

//报警声
#define APP_ALARM_BEEP_MS        200U	//一声响多久
#define APP_ALARM_GAP_MS         200U	//两声之间停多久
#define APP_ALARM_PERIOD_MS     2000U   //一整轮多长

//毫秒时基相关
extern __IO uint32_t uwTick;            //沿用 HAL 的全局毫秒计数
static uint32_t s_last_cyc = 0U;        //上一次累加时 DWT 周期计数器的值
static uint32_t s_cycles_per_ms = 0U;   //1 毫秒 = 多少个 CPU 周期
static uint8_t s_tick_ready = 0U;       //秒表装好了没有

//各任务的上一轮执行时刻
static uint32_t s_sample_ms = 0U;//超声波
static uint32_t s_dht11_ms  = 0U;
static uint32_t s_oled_ms   = 0U;
static uint32_t s_uart_ms   = 0U;

//只保存调度层已取出的测距结果，打印时不再次读取或清除 distance。
static uint16_t s_distance_cm10 = 0U;   //0.1cm，例如 256 表示 25.6cm
static uint8_t  s_distance_valid = 0U;

//最近一次有效的温湿度
static uint8_t  s_env_valid      = 0U;   //1：手里的温湿度可以参与判定
static uint8_t  s_env_failed     = 0U;   //1：上一次读取失败，屏幕要显示故障
static int16_t  s_temp_c         = 0;    //温度，单位 ℃
static uint16_t s_humi_rh        = 0U;   //湿度，单位 %RH
static uint32_t s_env_sampled_ms = 0U;   //温湿度采样时刻

//当前已经下发给外设的输出，只在变化时动作
static uint8_t s_door_open  = 0U;
static uint8_t s_fan_on     = 0U;
static uint8_t s_light_on   = 0U;
static uint8_t s_alarm_on   = 0U;

//蜂鸣器节拍：s_alarm_on ，s_beep_on 
static uint8_t  s_beep_on        = 0U;//表示此刻正在响"
static uint32_t s_alarm_start_ms = 0U;//表示正在报警


//函数：App_TickUpdate
//作用：用 DWT 累加 HAL 毫秒计数，保留不足 1ms 的余数
//说明：每次 HAL 查询时间都会更新，所以 I2C 阻塞等待内也能正常超时。
//      不占定时器，不开启 SysTick 中断；运行中不要重置 DWT。

//它读取 CPU 周期计数器，把已经攒够的整毫秒加到 uwTick 上，
//不足 1ms 的零头留到下次，并在操作期间短暂关闭中断，防止计算重复。
static void App_TickUpdate(void)
{
    uint32_t irq_state;
    uint32_t now_cyc;
    uint32_t delta;
    uint32_t add;

    if (s_tick_ready == 0U)
    {
        return;
    }

    //保护计数与基准的成对更新，也保留调用前的中断开关状态。
    irq_state = __get_PRIMASK();
    __disable_irq();
    now_cyc = DWT->CYCCNT;
    delta   = now_cyc - s_last_cyc;
    add     = delta / s_cycles_per_ms;
    uwTick += add;
    s_last_cyc += add * s_cycles_per_ms;
    __set_PRIMASK(irq_state);
}

//覆盖 HAL 弱函数：App_Init 之前返回原计数，之后按 DWT 实时更新。
uint32_t HAL_GetTick(void)
{
    App_TickUpdate();
    return uwTick;
}


//函数：App_GetDistanceCm
//作用：把超声波模块给出的距离换成门模块要的整数厘米
//说明：量程外的值（没回波、刚上电的 0）一律当"很远"处理
static uint16_t App_GetDistanceCm(void)
{
	//保存这次取出的距离
    float measured;
	//保存操作前的中断屏蔽状态，后面恢复时要用
    uint32_t irq_state;

    //准备一个变量，专门用来记住中断原来的屏蔽状态。
	//查看并记住当前状态：
	//- 0：普通中断没有被整体屏蔽。
	//- 1：普通中断已经被整体屏蔽。
    irq_state = __get_PRIMASK();
	//暂时屏蔽普通中断，
    __disable_irq();
    measured = distance;
    distance = 0.0f;
	//取值、清零做完了，把中断屏蔽状态恢复成原来的样子。
    __set_PRIMASK(irq_state);

	//if (measured >= 2 && measured <= 400)
    s_distance_valid = 0U;//先默认“这次没量到”，因为还没检查
    if ((measured >= (float)APP_DISTANCE_MIN_CM) &&
        (measured <= (float)APP_DISTANCE_MAX_CM))
    {
        s_distance_cm10 = (uint16_t)(measured * 10.0f);
        s_distance_valid = 1U;
        return (uint16_t)measured;
    }

	//999
    return APP_DISTANCE_FAR_CM;
}


//函数：App_ApplyDoor
//作用：只在"该不该开门"变了的时候动舵机
//说明：舵机没有位置反馈，重复发同一条命令只会让它抖动和发烫，所以先比后发。
static void App_ApplyDoor(uint8_t door_cmd)
{
    if (door_cmd == s_door_open)
    {
        return;
    }

    s_door_open = door_cmd;

    if (door_cmd != 0U)
    {
        Servo_SetOpen();
    }
    else
    {
        Servo_SetClose();
    }
}


//函数：App_ApplyFan
//作用：只在"该不该吹风"变了的时候动风扇
//说明：FAN_Start 只负责打开输出，占空比要提前单独给，顺序反了第一下会全速。
static void App_ApplyFan(uint8_t fan_cmd)
{
    if (fan_cmd == s_fan_on)
    {
        return;
    }

    s_fan_on = fan_cmd;

    if (fan_cmd != 0U)
    {
        FAN_SetSpeed(APP_FAN_DUTY_PERCENT);
        FAN_Start();
    }
    else
    {
        FAN_SetSpeed(0U);
        FAN_Stop();
    }
}


//函数：App_ApplyLight
//作用：只在"该不该亮灯"变了的时候动照明
static void App_ApplyLight(uint8_t light_cmd)
{
    if (light_cmd == s_light_on)
    {
        return;
    }

    s_light_on = light_cmd;

    if (light_cmd != 0U)
    {
        Light_On();
    }
    else
    {
        Light_Off();
    }
}


//函数：App_ApplyAlarm
//作用：报警状态和蜂鸣器节拍在这里一起处理
//说明：报警成立时记下起始时刻，之后每 2 秒来一轮"嘀—嘀"；
//      环境一恢复正常，这一轮不管放到哪儿都立刻停。
static void App_ApplyAlarm(uint8_t alarm_cmd, uint32_t now)
{
    uint32_t phase;
    uint8_t  want_beep;

    //1. 报警状态本身变了：记下起点，保证第一声立刻响
    if (alarm_cmd != s_alarm_on)
    {
        s_alarm_on = alarm_cmd;

        if (alarm_cmd != 0U)
        {
            s_alarm_start_ms = now;
        }
    }

    //2. 拿"报警开始了多久"去套节拍，算这一刻该不该响
    want_beep = 0U;
    if (s_alarm_on != 0U)
    {
        phase = (uint32_t)(now - s_alarm_start_ms) % APP_ALARM_PERIOD_MS;

        if ((phase < APP_ALARM_BEEP_MS) ||
            ((phase >= (APP_ALARM_BEEP_MS + APP_ALARM_GAP_MS)) &&
             (phase < ((APP_ALARM_BEEP_MS * 2U) + APP_ALARM_GAP_MS))))
        {
            want_beep = 1U;
        }
    }

    //3. 只有"响/停"真的变了才去动蜂鸣器
    if (want_beep != s_beep_on)
    {
        s_beep_on = want_beep;

        if (want_beep != 0U)
        {
            Buzzer_On();
        }
        else
        {
            Buzzer_Off();
        }
    }
}


//函数：App_RefreshOutputs
//作用：把两个模块给出的"结论"翻成四路动作，只有变化才动外设
//说明：对应控制逻辑表——有人就开门开灯；温湿度超限就开门开风扇；
//      异常持续到报警时间后，蜂鸣器按"嘀—嘀"双短音循环，直到恢复。
//      四个 Apply 各自记住上一次发出去的命令，所以这个函数可以每 100ms 放心调用。
static void App_RefreshOutputs(uint32_t now)
{
    PersonState person;
    EnvState    env;
    uint8_t     door_cmd;
    uint8_t     fan_cmd;
    uint8_t     light_cmd;
    uint8_t     alarm_cmd;

    //1. 先把两个模块的结论读出来
    person = Door_GetPersonState();
    env    = Environment_GetState();

    //2. 再算这一轮想要的四路命令
    //   有人在       → 开门、开灯
    //   环境超限     → 开门、开风扇（里面闷，得先通风）
    //   超限满 6 秒  → 再让蜂鸣器叫
    door_cmd  = ((person == PERSON_PRESENT) || (env == ENV_HIGH)) ? 1U : 0U;
    fan_cmd   = (env == ENV_HIGH) ? 1U : 0U;
    light_cmd = (person == PERSON_PRESENT) ? 1U : 0U;
    alarm_cmd = Environment_GetAlarmRequest();

    //3. 逐个下发，谁变了谁动作
    App_ApplyDoor(door_cmd);
    App_ApplyFan(fan_cmd);
    App_ApplyLight(light_cmd);
    App_ApplyAlarm(alarm_cmd, now);
}


//函数：App_PrintStatus
//作用：打印已采集的数据和当前命令；不重新采样，不使用浮点 printf。
static void App_PrintStatus(uint32_t now)
{
    //舵机没有位置反馈，这里打印开门 180 度 / 关门 0 度的命令角度。
    printf("[t=%lums] servo_cmd=%udeg fan=%s ",
           (unsigned long)now,
           (s_door_open != 0U) ? 180U : 0U,
           (s_fan_on != 0U) ? "ON" : "OFF");

    if (s_distance_valid != 0U)
    {
        printf("dist=%u.%ucm ",
               (unsigned int)(s_distance_cm10 / 10U),
               (unsigned int)(s_distance_cm10 % 10U));
    }
    else
    {
        printf("dist=INVALID ");
    }

    if (s_env_valid != 0U)
    {
        printf("temp=%dC humi=%u%%RH dht=OK ",
               (int)s_temp_c, (unsigned int)s_humi_rh);
    }
    else
    {
        printf("temp=--C humi=--%%RH dht=%s ",
               (s_env_failed != 0U) ? "ERROR" : "WAIT");
    }

    //报警期间也有停顿，所以分别显示报警状态和此刻是否鸣叫。
    printf("alarm=%s buzzer=%s\r\n",
           (s_alarm_on != 0U) ? "ON" : "OFF",
           (Buzzer_IsOn() != 0U) ? "ON" : "OFF");
}


//函数：App_GetTick
//作用：返回上电以来的毫秒数
uint32_t App_GetTick(void)
{
    return HAL_GetTick();
}


//函数：App_Init
//作用：建立毫秒时基、初始化各外设与判定模块
void App_Init(void)
{
    //毫秒时基：打开 DWT 周期计数器（Cortex-M3 内核自带，不占定时器和中断）
	
	//打开 DWT 所需的功能开关 - 里面有一个计数器 CYCCNT
	//启用后，CPU 每经过一个时钟周期，它就加 1
	//1秒 → 72,000,000 个周期
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;	
	//把计数器清零，相当于秒表归零
    DWT->CYCCNT = 0U;
	//启动计数器，开始计数。
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
	//记下这次的计数值。以后用“新计数值减去旧计数值”，就知道经过了多少个周期。
    s_last_cyc  = DWT->CYCCNT;
	//计算 1毫秒对应多少个周期。当前结果就是：
    s_cycles_per_ms = SystemCoreClock / 1000U;
	//做个标记：计时工具已经准备好，可以使用了。
    s_tick_ready = 1U;

    //屏幕初始化内部会一并初始化 I2C1
	//调用初始化函数，但不使用它的返回值。
    OLED_Init();

    //各 BSP 模块
    DHT11_Init();
    HCSR04_Init();
    FAN_Init();
    Light_Init();
    Buzzer_Init();
    SG90_Init();

    //两个判定模块
    Door_Init();
    Environment_Init();

    //上电默认输出：门关、风扇停、灯灭、不报警
    Servo_SetClose();
    FAN_Stop();
    Light_Off();
    Buzzer_Off();
	
	/*
	变量		记录什么			0 的含义	1 的含义
	s_door_open	门的控制命令		关门		开门
	s_fan_on	风扇的控制命令		停止		开启
	s_light_on	照明的控制命令		关闭		开启
	s_alarm_on	是否处于报警状态	不报警		报警
	*/
    s_door_open = 0U;
    s_fan_on    = 0U;
    s_light_on  = 0U;
    s_alarm_on  = 0U;
    s_uart_ms = App_GetTick();  //初始化完成后开始计算首个 1s 打印间隔
}


//函数：App_TaskFast
//作用：每 100ms —— 判"有没有人"、推进环境判定，最后把结论变成动作
//说明：先取上一轮测好的距离，再启动下一次测量；顺序反了会取到刚被清零的 0。
static void App_TaskFast(uint32_t now)
{
    if ((uint32_t)(now - s_sample_ms) < APP_SAMPLE_PERIOD_MS)
    {
        return;                 //还没到 100ms，这一轮跳过
    }

    s_sample_ms = now;

    //1. 门：拿中断上一轮写回的 distance，看人在不在（够近、且满 2 秒才算有人）
    Door_Update(App_GetDistanceCm(), now);

    //2. 马上启动下一次测距，结果几十毫秒后由中断写回，下一轮再取
    HCSR04_Start();

    //3. 环境：温湿度数值每 2 秒才更新，但"超限持续了多久"要靠这句每 100ms 推进一次
    if (s_env_valid != 0U)
    {
        Environment_Update(s_temp_c, s_humi_rh, now);
    }

    //4. 把上面两项的结论交给输出
    App_RefreshOutputs(now);
}


//函数：App_TaskSensor
//作用：每 2 秒 —— 读一次温湿度，只存数值，不下结论
//说明：读失败就作废旧数据并让环境模块报故障，免得拿上一次的值继续判断。
static void App_TaskSensor(uint32_t now)
{
    uint8_t temp = 0U;
    uint8_t humi = 0U;

    if ((uint32_t)(now - s_dht11_ms) < APP_DHT11_PERIOD_MS)
    {
        return;
    }

    s_dht11_ms = now;

    if (DHT11_ReadData(&temp, &humi) == SUCCESS)
    {
        s_temp_c         = (int16_t)temp;
        s_humi_rh        = (uint16_t)humi;
        s_env_sampled_ms = now;
        s_env_valid      = 1U;
        s_env_failed     = 0U;
    }
    else
    {
        //读失败：不能拿上次的值继续判定，直接报故障
        s_env_valid  = 0U;
        s_env_failed = 1U;
        Environment_Invalidate();
    }
}


//函数：App_TaskDisplay
//作用：每 500ms —— 组一帧 SystemView 交给屏幕，屏幕只读，不重新采样
static void App_TaskDisplay(uint32_t now)
{
    SystemView view;

    if ((uint32_t)(now - s_oled_ms) < APP_OLED_PERIOD_MS)
    {
        return;
    }

    s_oled_ms = now;

    view.person = Door_GetPersonState();
    view.env    = Environment_GetState();

    //温湿度要分三种情况显示：有数、上次读失败、还没读到
    if (s_env_valid != 0U)
    {
        view.reading.status = SAMPLE_VALID;
    }
    else if (s_env_failed != 0U)
    {
        view.reading.status = SAMPLE_ERROR;
    }
    else
    {
        view.reading.status = SAMPLE_WAITING;
    }

    view.reading.temp_c10   = (int16_t)(s_temp_c * 10);
    view.reading.rh10       = (uint16_t)(s_humi_rh * 10U);
    view.reading.sampled_ms = s_env_sampled_ms;

    view.door_open_cmd = s_door_open;
    view.fan_on_cmd    = s_fan_on;
    view.light_on_cmd  = s_light_on;
    view.alarm_on_cmd  = s_alarm_on;

    OLED_ShowStatus(&view);
}


//函数：App_TaskLog
//作用：每 2 秒 —— 串口打一行状态，给上位机显示
static void App_TaskLog(uint32_t now)
{
    if ((uint32_t)(now - s_uart_ms) < APP_UART_PERIOD_MS)
    {
        return;
    }

    s_uart_ms = now;
    App_PrintStatus(now);
}


//函数：App_Task
//作用：主循环入口，四件事按各自的周期分时执行
//说明：每个任务内部都是"到点了才干活、干完就返回"，所以这里可以不停地被调用，
//      谁也不会把别的任务拖住。
void App_Task(void)
{
    uint32_t now;

    now = App_GetTick();

    App_TaskFast(now);      //1. 每 100ms：判人在不在、判环境、下发输出
    App_TaskSensor(now);    //2. 每 2s   ：读温湿度
    App_TaskDisplay(now);   //3. 每 500ms：刷屏

    now = App_GetTick();    //打印要用最新的时间，和原来一致
    App_TaskLog(now);       //4. 每 2s   ：串口打印
}
