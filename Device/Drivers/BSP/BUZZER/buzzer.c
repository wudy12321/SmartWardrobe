#include "buzzer.h"

/*----------------------------------------------------------------------------
 * 蜂鸣器驱动 (PB0)
 * 硬件: PB0 -> 蜂鸣器驱动电路, 低电平导通;
 *       无源蜂鸣器内部没有振荡电路, 只给低电平是不会响的, 必须给方波.
 *
 * 做法: PB0 不是任何定时器的 PWM 输出脚, 所以这里用 TIM1 的更新中断当时基,
 *       1MHz 计数, 每 185us 进一次中断翻转一次 PB0, 得到约 2.7kHz 的方波.
 *       TIM1 只做计数器, 不占用任何引脚, 也不和其它模块(舵机用 TIM3,
 *       超声波用 TIM2, 风扇用 TIM4, 延时用 SysTick)冲突.
 *       如果板子上其实是"有源"蜂鸣器(自带振荡), 这个方波一样能把它驱动响.
 *
 * 用法: Buzzer_Init() 之后, Buzzer_On()/Buzzer_Off() 随时开关, 全程不阻塞,
 *       主循环该刷 OLED 刷 OLED, 该测距测距.
 *----------------------------------------------------------------------------*/

#define BUZZER_GPIO_PORT        GPIOB
#define BUZZER_GPIO_PIN         GPIO_PIN_0
#define BUZZER_GPIO_CLK_ENABLE()  do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)

/* 目标音调, 无源蜂鸣器谐振点一般在 2.3k~4kHz, 2.7kHz 最通用 */
#define BUZZER_TONE_HZ          2700U

/* TIM1 时钟 72MHz, 72 分频后 1MHz, 即 1us 计一个数 */
#define BUZZER_TIM_PSC          71U
/* 每翻转一次是半个周期, 所以中断频率 = 音调频率 x 2 */
#define BUZZER_TIM_ARR          (1000000U / (BUZZER_TONE_HZ * 2U) - 1U)

static volatile uint8_t s_buzzer_on = 0;

/* 初始化: PB0 推挽输出, 默认输出高电平(不响); TIM1 配好但先不启动 */
void Buzzer_Init(void)
{
    GPIO_InitTypeDef gpio_init_struct;

    BUZZER_GPIO_CLK_ENABLE();

    /* 先把电平写成"关", 再切成输出, 避免初始化瞬间"滴"一声 */
    HAL_GPIO_WritePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN, GPIO_PIN_SET);

    gpio_init_struct.Pin   = BUZZER_GPIO_PIN;
    gpio_init_struct.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio_init_struct.Pull  = GPIO_NOPULL;
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(BUZZER_GPIO_PORT, &gpio_init_struct);

    /* TIM1 只当计数器用: 1MHz 计数, 计到 ARR 产生更新中断 */
    __HAL_RCC_TIM1_CLK_ENABLE();
    TIM1->CR1  = 0;                     /* 先停掉 */
    TIM1->PSC  = BUZZER_TIM_PSC;
    TIM1->ARR  = BUZZER_TIM_ARR;
    TIM1->CNT  = 0;
    TIM1->EGR  = TIM_EGR_UG;            /* 产生一次更新, 让 PSC/ARR 立即生效 */
    TIM1->SR   = 0;                     /* 清掉刚才 UG 带来的更新标志 */
    TIM1->DIER = TIM_DIER_UIE;          /* 只开更新中断 */

    HAL_NVIC_SetPriority(TIM1_UP_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(TIM1_UP_IRQn);

    Buzzer_Off();
}

/* 开始鸣叫: 启动 TIM1, 中断里翻转 PB0 */
void Buzzer_On(void)
{
    if (s_buzzer_on != 0)
    {
        return;
    }
    s_buzzer_on = 1;
    TIM1->CNT = 0;
    TIM1->SR  = 0;
    TIM1->CR1 |= TIM_CR1_CEN;
}

/* 停止鸣叫: 停 TIM1, PB0 拉高(低电平才响, 高电平不响) */
void Buzzer_Off(void)
{
    s_buzzer_on = 0;
    TIM1->CR1 &= ~TIM_CR1_CEN;
    HAL_GPIO_WritePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN, GPIO_PIN_SET);
}

uint8_t Buzzer_IsOn(void)
{
    return s_buzzer_on;
}

/* TIM1 更新中断: 到点翻转一次 PB0, 输出方波 */
void TIM1_UP_IRQHandler(void)
{
    if ((TIM1->SR & TIM_SR_UIF) != 0)
    {
        TIM1->SR = 0;                   /* 清更新标志 */
        HAL_GPIO_TogglePin(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN);
    }
}
