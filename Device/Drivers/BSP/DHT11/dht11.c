#include "dht11.h"

//初始化
void DHT11_Init(void)
{
	//时钟使能
	DHT11_GPIO_CLK_ENABLE();
}

//引脚切换为输出模式
void DHT11_Output(void)
{
	GPIO_InitTypeDef gpio_struct;
	//通用开漏输出
	gpio_struct.Mode = GPIO_MODE_OUTPUT_OD;
	gpio_struct.Pin = DHT11_GPIO_PIN;
	gpio_struct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(DHT11_GPIO_PORT,&gpio_struct);
}

//引脚切换为输入模式
void DHT11_Input(void)
{
	GPIO_InitTypeDef gpio_struct;
	gpio_struct.Mode = GPIO_MODE_INPUT;
	gpio_struct.Pin = DHT11_GPIO_PIN;
	gpio_struct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(DHT11_GPIO_PORT,&gpio_struct);
}

//用于错误记录状态
int state = 0;
int err_timeout = 0;
static uint8_t s_read_error = 0U;

//发送起始信号
void DHT11_Start(void)
{
	//把引脚切换为输出模式
	DHT11_Output();

	//拉低至少20ms
	DHT11_DQ(0);
	delay_ms(20);
	DHT11_DQ(1);
	delay_us(13);
}

//校验DHT11是否在线(接收从机响应信号)
uint8_t DHT11_Check(void)
{
	//把引脚切换为输入模式
	DHT11_Input();

	//检测低电平是否超出阈值(78-88)
	uint8_t timeout = 0;
	while(DHT11_READ()==GPIO_PIN_RESET && timeout<100)
	{
		timeout++;
		delay_us(1);
	}

	//响应的低电平信号超出阈值，报错
	if(timeout>=100)
	{
		state = 1;
		err_timeout = timeout;
		return ERROR;
	}

	//检测高电平是否超出阈值(80-92)
	timeout=0;
	while(DHT11_READ()==GPIO_PIN_SET && timeout<100)
	{
		timeout++;
		delay_us(1);
	}

	//响应的高电平信号超出阈值，报错
	if(timeout>=100)
	{
		state = 2;
		err_timeout = timeout;
		return ERROR;
	}

	//两个高低电平都没有超出阈值，返回成功
	return SUCCESS;

}

//沿用现有 delay_us 轮询方式，等待有上限，不依赖 app.c 的时基。
static uint8_t DHT11_WaitLevelEnd(GPIO_PinState level)
{
    uint8_t timeout = 0U;

    while(DHT11_READ() == level)
    {
        if(timeout >= 100U)
        {
            s_read_error = 1U;
            return ERROR;
        }
        timeout++;
        delay_us(1);
    }
    return SUCCESS;
}

//接收从机返回的单字节数据
uint8_t DHT11_ReadByte(void)
{
	uint8_t data = 0;
	for(uint8_t i=0;i<8;i++)
	{
		//等待当前数据位低电平结束
		if(DHT11_WaitLevelEnd(GPIO_PIN_RESET) == ERROR)
		{
			return 0U;
		}
		//低电平变为高电平时，直接等待40us
		delay_us(40);
		//读取当前位置电平是(1)还是(0)
		//数据向左移位，用于存储当前读取的bit数据
		data <<= 1;
		if(DHT11_READ())
		{
			data |= 0x01;

			//等待高电平结束
			if(DHT11_WaitLevelEnd(GPIO_PIN_SET) == ERROR)
			{
				return 0U;
			}
		}
	}
	return data;
}


//读取温湿度数据(从读取的5个字节中，提取温湿度数据)
uint8_t DHT11_ReadData(uint8_t * temp,uint8_t * humi)
{
	s_read_error = 0U;
	//发送起始信号
	DHT11_Start();
	//校验从机响应
	if(DHT11_Check()==ERROR)
	{
		printf("state: %d , timeout: %d \r\n",state,err_timeout);
		return ERROR;
	}


	//定义长度为5的字节数组，接收从机返回的40bit数据
	uint8_t buf[5]= {0};
	for(uint8_t i=0;i<5;i++)
	{
		buf[i] = DHT11_ReadByte();
		if(s_read_error != 0U)
		{
			return ERROR;  //超时不能作为合法的 0 字节参与校验
		}
	}

	//校验数据是否正确
	if(buf[0]+buf[1]+buf[2]+buf[3]!=buf[4])
	{
		return ERROR;
	}

	//数据正确，返回温度和湿度数据
	*temp = buf[2];
	*humi = buf[0];

	return SUCCESS;

}
