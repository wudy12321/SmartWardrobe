#include "door.h"

//距离阈值,单位：cm
#define NEAR_DISTANCE_CM   40U //near
#define FAR_DISTANCE_CM    60U // far

//判断持续时间,单位:ms
#define NEAR_TIME_MS       2000U //near
#define FAR_TIME_MS        5000U //far

//初始化是人的状态是未确认
static PersonState person_state = PERSON_UNKNOWN;

//靠近时计时相关变量
//是否正在进行靠近计时
static uint8_t near_timing = 0U;
//靠近计时开始的时间
static uint32_t near_start_ms = 0U;


//离开计时相关变量
//是否正在进行离开计时
static uint8_t far_timing = 0U;
//离开计时开始的时间
static uint32_t far_start_ms = 0U;

//初始化
void Door_Init(void)
{
    //刚开始还不知道门前是否有人
    person_state = PERSON_UNKNOWN;

    //清除靠近计时
    near_timing = 0U;
    near_start_ms = 0U;

    //清除离开计时
    far_timing = 0U;
    far_start_ms = 0U;
}

//根据当前距离和当前时间，更新人员状态
void Door_Update(uint16_t distance_cm, uint32_t now_ms)
{
    //先判断距离是否小于 40 cm
    if (distance_cm < NEAR_DISTANCE_CM)
    {
        //已经靠近，取消离开计时
        far_timing = 0U;

        //判断是不是第一次进入靠近范围
        if (near_timing == 0U)
        {
            //标记进入靠近范围
            near_timing = 1U;
            //第一次进入靠近范围的ms
            near_start_ms = now_ms;
        }
        //如果之前已经开始计时，就判断是否已经持续 2 秒。
        else if ((uint32_t)(now_ms - near_start_ms) >= NEAR_TIME_MS)
        {
            //已确认有人
            person_state = PERSON_PRESENT;
        }
    }

    else if (distance_cm > FAR_DISTANCE_CM)
    {

        near_timing = 0U;

        if (far_timing == 0U)
        {
            far_timing = 1U;
            far_start_ms = now_ms;
        }
        else if ((uint32_t)(now_ms - far_start_ms) >= FAR_TIME_MS)
        {
            person_state = PERSON_ABSENT;
        }
    }
    else
    {
        near_timing = 0U;
        far_timing = 0U;
    }
}
//函数：Door_GetPersonState
//作用：把当前人员状态返回给调用者
PersonState Door_GetPersonState(void)
{
    return person_state;
}

