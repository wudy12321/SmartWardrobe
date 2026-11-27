
#include "hcsr04.h"

//定时器句柄
TIM_HandleTypeDef g_tim_handle;

static volatile HCSR04_DebugInfo s_debug;
static volatile uint8_t s_waiting = 0U;

//初始化
void HCSR04_Init(void)
{
	//外设
	g_tim_handle.Instance = TIM2;
	//参数
	g_tim_handle.Init.Period = 65535;
	g_tim_handle.Init.Prescaler = 71;  //us
    g_tim_handle.Init.CounterMode = TIM_COUNTERMODE_UP;
    g_tim_handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	HAL_TIM_Base_Init(&g_tim_handle);
	
	//配置两个输入通道
	TIM_IC_InitTypeDef tim_ic;
	
	//通道1
	//信号源
	tim_ic.ICSelection = TIM_ICSELECTION_DIRECTTI;
	//极性条件
	tim_ic.ICPolarity = TIM_ICPOLARITY_RISING;
	//信号分频
	tim_ic.ICPrescaler = TIM_ICPSC_DIV1;
	//信号过滤
	tim_ic.ICFilter = 15;  //两路输入都启用数字滤波，抑制短毛刺
	HAL_TIM_IC_ConfigChannel(&g_tim_handle,&tim_ic,TIM_CHANNEL_1);
	
	//通道2
	tim_ic.ICSelection = TIM_ICSELECTION_INDIRECTTI;
	//极性条件
	tim_ic.ICPolarity = TIM_ICPOLARITY_FALLING;
	HAL_TIM_IC_ConfigChannel(&g_tim_handle,&tim_ic,TIM_CHANNEL_2);
	
	//启动通道1
	HAL_TIM_IC_Start(&g_tim_handle,TIM_CHANNEL_1);
	//以中断方式启动通道2
	HAL_TIM_IC_Start_IT(&g_tim_handle,TIM_CHANNEL_2);
	
}

//硬件初始化
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
	GPIO_InitTypeDef gpio_struct;
	if(htim->Instance==TIM2)
	{
		//时钟使能
		__HAL_RCC_TIM2_CLK_ENABLE();
		__HAL_RCC_GPIOA_CLK_ENABLE();
		
		//引脚配置:PA0 输入
		gpio_struct.Mode = GPIO_MODE_INPUT;
		gpio_struct.Pin = GPIO_PIN_0;
		gpio_struct.Pull = GPIO_NOPULL;
		HAL_GPIO_Init(GPIOA,&gpio_struct);
		
		//PA1:发送触发信号
		gpio_struct.Mode = GPIO_MODE_OUTPUT_PP;
		gpio_struct.Pin = GPIO_PIN_1;
		gpio_struct.Speed = GPIO_SPEED_FREQ_HIGH;
		HAL_GPIO_Init(GPIOA,&gpio_struct);
		
		//中断配置
		HAL_NVIC_SetPriority(TIM2_IRQn,3,0);
		HAL_NVIC_EnableIRQ(TIM2_IRQn);
	}
}

//定义中断处理函数
void TIM2_IRQHandler()
{
	HAL_TIM_IRQHandler(&g_tim_handle);
}

//定义变量，记录距离 cm
volatile float distance = 0;

//通道2中断回调
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	//TIM2 CH2 触发的中断
	if(htim->Instance==TIM2 && htim->Channel==HAL_TIM_ACTIVE_CHANNEL_2)
	{
        uint16_t upEdge;
        uint16_t downEdge;
        uint16_t echo_time_us;
        uint8_t rise_seen;

        s_debug.capture_count++;
        if (s_waiting == 0U)
        {
            return;  //没有待测请求时，不让杂散下降沿覆盖结果
        }

        //先看本轮是否捕获过上升沿，再读 CCR；读捕获寄存器可能清标志。
        rise_seen = (__HAL_TIM_GET_FLAG(htim, TIM_FLAG_CC1) != RESET) ? 1U : 0U;
        upEdge = (uint16_t)HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        downEdge = (uint16_t)HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
        //16位无符号差处理计数器65535 -> 0的一次回绕。
        echo_time_us = (uint16_t)(downEdge - upEdge);

        s_debug.up_edge = upEdge;
        s_debug.down_edge = downEdge;
        s_debug.pulse_us = echo_time_us;
        s_debug.rise_seen = rise_seen;
        s_debug.capture_seen = 1U;

        if ((rise_seen != 0U) && (echo_time_us >= 10U) && (echo_time_us <= 25000U))
        {
            distance = echo_time_us * 0.0343f / 2.0f;
            s_waiting = 0U;  //只有有效脉宽才结束本轮
        }
        else
        {
            s_debug.rejected_count++;
            distance = 0.0f;
            //零宽度/异常捕获不结束等待，让后续真正回波仍有机会被采用。
        }
	}
}

//开始检测
void HCSR04_Start(void)
{
    uint32_t irq_state;

    //先准备计数器和本轮状态，再发Trig，避免在回波两条边沿之间清零。
    irq_state = __get_PRIMASK();
    __disable_irq();
    __HAL_TIM_SET_COUNTER(&g_tim_handle, 0U);
    __HAL_TIM_CLEAR_FLAG(&g_tim_handle, TIM_FLAG_CC1 | TIM_FLAG_CC2 |
                        TIM_FLAG_CC1OF | TIM_FLAG_CC2OF | TIM_FLAG_UPDATE);
    s_debug.trigger_count++;
    s_debug.capture_seen = 0U;
    s_debug.rise_seen = 0U;
    s_debug.up_edge = 0U;
    s_debug.down_edge = 0U;
    s_debug.pulse_us = 0U;
    s_waiting = 1U;
    __set_PRIMASK(irq_state);

	//发送至少10us高电平到Trig端，用于启动测距(发送超声波信号)
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_1,GPIO_PIN_SET);
	//高电平持续20us
	delay_us(20);
	//拉低电平，完成触发信号的发送
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_1,GPIO_PIN_RESET);
	
    //计数器已在触发前清零，这里不能再清一次。
	
}

//只拷贝诊断信息，不触发测距，不读取会影响捕获标志的CCR寄存器。
void HCSR04_GetDebugInfo(HCSR04_DebugInfo *info)
{
    uint32_t irq_state;

    if (info == NULL)
    {
        return;
    }
    irq_state = __get_PRIMASK();
    __disable_irq();
    *info = s_debug;
    info->counter = (uint16_t)__HAL_TIM_GET_COUNTER(&g_tim_handle);
    info->ic_config = (uint16_t)TIM2->CCMR1;
    info->edge_config = (uint16_t)TIM2->CCER;
    info->timer_running = ((TIM2->CR1 & TIM_CR1_CEN) != 0U) ? 1U : 0U;
    info->echo_high = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET) ? 1U : 0U;
    if (info->capture_seen == 0U)
    {
        info->rise_seen = (__HAL_TIM_GET_FLAG(&g_tim_handle, TIM_FLAG_CC1) != RESET) ? 1U : 0U;
    }
    __set_PRIMASK(irq_state);
}
