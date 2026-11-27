#include "environment.h"


//温度阈值，单位：℃
#define TEMP_HIGH_THRESHOLD       28
//#define TEMP_RECOVER_THRESHOLD    25


//湿度阈值，单位：%RH
#define HUMI_HIGH_THRESHOLD       75U
//#define HUMI_RECOVER_THRESHOLD    65U


// 持续异常报警时间，单位：ms（异常持续超过该值即开风扇并报警）
#define ALARM_TIME_MS             6000U


//当前环境状态 : 未知
static EnvState env_state = ENV_UNKNOWN;

//温度和湿度是否处于异常状态

//0：正常
//1：异常
static uint8_t temp_high = 0U;
static uint8_t humi_high = 0U;


// 报警计时相关变量
static uint8_t alarm_timing = 0U;       // 是否正在进行报警计时
static uint32_t alarm_start_ms = 0U;    // 报警计时开始时间


//报警请求：0 不报警，1 需要报警
static uint8_t alarm_request = 0U;



//函数：Environment_Init
//作用：初始化环境判断模块
void Environment_Init(void)
{
    //刚开始还没有温湿度数据
    env_state = ENV_UNKNOWN;

    //初始化温湿度异常标志
    temp_high = 0U;
    humi_high = 0U;

    //清除报警计时
    alarm_timing = 0U;
    alarm_start_ms = 0U;

    //初始不报警
    alarm_request = 0U;
}



//函数：Environment_Update
//作用：根据当前温湿度和时间，更新环境状态

void Environment_Update(int16_t temp_c,
                        uint16_t humi_rh,
                        uint32_t now_ms)
{

     // 第一步：判断温度状态

     //温度达到 30℃：认为温度异常
     //温度降到 25℃或以下：认为温度恢复
     //在 25℃和 30℃之间：保持之前的状态
    if (temp_c >= TEMP_HIGH_THRESHOLD)
    {
        temp_high = 1U;
    }
    else if (temp_c <= TEMP_HIGH_THRESHOLD)
    {
        temp_high = 0U;
    }


     //第二步：判断湿度状态

     //湿度达到 75%RH：认为湿度异常
     //湿度降到 65%RH或以下：认为湿度恢复
     //在 65%RH和 75%RH之间：保持之前的状态
    if (humi_rh >= HUMI_HIGH_THRESHOLD)
    {
        humi_high = 1U;
    }
    else if (humi_rh <= HUMI_HIGH_THRESHOLD)
    {
        humi_high = 0U;
    }


     //第三步：综合温度和湿度

     //只要有一个异常，就需要通风。
    if ((temp_high == 1U) || (humi_high == 1U))
    {
        //更新环境状态：异常
        env_state = ENV_HIGH;

         //第一次发现环境异常：
         //开始记录报警计时。

        if (alarm_timing == 0U)
        {
            alarm_timing = 1U;
            alarm_start_ms = now_ms;
        }
        //如果之前已经开始计时，
        //就判断异常是否持续了 6 秒。
        else if ((uint32_t)(now_ms - alarm_start_ms) >= ALARM_TIME_MS)
        {
            alarm_request = 1U;
        }
    }
    else
    {
        //温度和湿度都正常：
        //取消报警计时和报警请求。

        env_state = ENV_NORMAL;

        alarm_timing = 0U;
        alarm_request = 0U;
    }
}



//函数：Environment_GetState
//作用：获取当前环境状态
EnvState Environment_GetState(void)
{
    return env_state;
}


//函数：Environment_GetAlarmRequest
//作用：获取是否需要报警

//返回 1：需要报警
//返回 0：不需要报警

uint8_t Environment_GetAlarmRequest(void)
{
    return alarm_request;
}

/* 无有效数据时打断报警计时，保留温湿度回差标志以便恢复后继续判断。 */
void Environment_Invalidate(void)
{
    env_state = ENV_FAULT;
    alarm_timing = 0U;
    alarm_request = 0U;
}
