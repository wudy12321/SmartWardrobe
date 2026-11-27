#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"
#include "./APP/app.h"


int main()
{
	//HAL库初始化
	HAL_Init();
    //时钟初始配置
    sys_stm32_clock_init(RCC_PLL_MUL9);
	//初始化滴答定时器，延迟函数
    delay_init(72);
    //串口外设初始化
    usart_init(115200);

    //毫秒时基、各外设与判定模块初始化
    App_Init();

	while(1)
	{
		//主循环任务：采样、判定、输出，内部不阻塞
		App_Task();
	}
}
