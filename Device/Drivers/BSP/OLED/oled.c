#include "oled.h"
#include "../IIC/iic.h"
#include "oled_font.h"
#include "./SYSTEM/delay/delay.h"
#include <stdio.h>
#include <string.h>

//显存缓冲区:8页,每页128列,一页对应屏幕上8行
static uint8_t gram[8][128];
//屏上已经显示出来的内容,用来判断这帧要不要重发
static uint8_t displayed[8][128];
//1 = 屏初始化成功
static uint8_t oled_ready;
//屏的实际写地址:一般是 0x78,少数模块是 0x7A
static uint16_t dev_addr = DEV_ADDR;

//5行文字,行距13(字高12 + 1像素空隙),5*13-1 = 64,正好占满一屏
#define Y_STAT      0       //第1行:整体状态
#define Y_TH        13      //第2行:温度 / 湿度
#define Y_WHO       26      //第3行:人员 / 门
#define Y_OUT       39      //第4行:风扇 / 照明
#define Y_ENV       52      //第5行:环境 / 报警

#define X_V1        30      //左半行的值
#define X_V2        80      //门(开/关)
#define X_V3        92      //右半行的值(湿度、照明、报警)
#define X_STAT      54      //第1行的状态值
#define X_LBLH      66      //第2行的"湿度",给最宽的负温让位
#define X_LBL2      62      //其余右半行标签的列

//内部函数声明
static void OLED_SetPointer(uint8_t page,uint8_t col);
static void OLED_Clear(void);

//初始化
void OLED_Init(void)
{
	//定义显示屏初始化指令数组
	uint8_t cmd[] = {
		0xAE, //关闭显示屏
		0xD5, 0x80, //设置时钟分频
		0xA8, 0x3F, //设置复用比为1/64
		0xD3, 0x00, //显示偏移为0
		0x40, //起始行为0
		0x8D, 0x14, //开启电荷泵(不开就是黑屏)
		0x20, 0x02, //设置为页寻址模式
		0xA1, //列重映射
		0xC8, //行重映射
		0xDA, 0x12, //COM引脚配置
		0x81, 0xCF, //设置对比度
		0xD9, 0xF1, //设置预充电周期
		0xDB, 0x40, //设置VCOMH
		0xA4, //显示跟随显存
		0xA6, //正常显示(非反显)
		0x2E, //关闭滚动
		0xAF //开启显示屏
	};

	//调用i2c初始化
	IIC_Init();

	//等模块内部稳压稳定再发指令
	delay_ms(100);

	//探测屏在不在:0x78 没应答就换 0x7A 再试
	if(IIC_Probe(dev_addr) != 0)
	{
		dev_addr = 0x7A;
	}

	//使用HAL封装的IIC方法,将指令发送给SSD1306
	if(HAL_I2C_Mem_Write(
		&g_i2c_handle, //I2C句柄
		dev_addr, //设备写地址
		CMD_MODE, //内容模式:命令
		I2C_MEMADD_SIZE_8BIT, //命令位数
		cmd, //命令内容
		sizeof(cmd), //命令长度
		1000 //超时时间
	) != HAL_OK)
	{
		return; //屏没应答,不用往下走了
	}

	//屏在线
	oled_ready = 1;

	//屏内显存上电是随机值,清一次
	OLED_Clear();
}

//设置坐标:1.设置寻址模式 2.设置坐标位置
static void OLED_SetPointer(uint8_t page,uint8_t col)
{
	//定义设置坐标的指令数组
	//1.配置页寻址模式 2.设置页和列的开始位置
	uint8_t cmd[]={
		0x20,
		0x02, //设置为页寻址模式
		0xB0 | page, //设置页起始地址
		col & 0x0F, //设置列地址的低四位
		0x10 | (col>>4) //设置列地址的高四位
	};

	//发送设置坐标的指令
	HAL_I2C_Mem_Write(
		&g_i2c_handle,
		dev_addr,
		CMD_MODE,
		I2C_MEMADD_SIZE_8BIT,
		cmd,
		5,
		1000
	);
}

//定义用于清屏的字节数组
static const uint8_t clear_data[128]={0};

//清屏:把128*64个像素写成0
static void OLED_Clear(void)
{
	//缓冲区一起清掉,保证两边一致
	memset(gram,0,sizeof(gram));
	memset(displayed,0,sizeof(displayed));

	if(oled_ready == 0)
	{
		return;
	}

	for(uint8_t i=0;i<OLED_PAGE;i++)
	{
		//1.指定写入位置 2.再发送数据
		OLED_SetPointer(i,0);
		HAL_I2C_Mem_Write(
			&g_i2c_handle,
			dev_addr,
			DATA_MODE,
			I2C_MEMADD_SIZE_8BIT,
			(uint8_t *)clear_data,
			128,
			1000
		);
	}
}

//刷新:把整块缓冲区写到屏上,返回 0 = 全部写成功
static uint8_t OLED_Refresh(void)
{
	if(oled_ready == 0)
	{
		return 1;
	}

	for(uint8_t i=0;i<OLED_PAGE;i++)
	{
		//1.指定写入位置 2.再发送这一页的128列
		OLED_SetPointer(i,0);
		if(HAL_I2C_Mem_Write(
			&g_i2c_handle,
			dev_addr,
			DATA_MODE,
			I2C_MEMADD_SIZE_8BIT,
			gram[i],
			128,
			1000
		) != HAL_OK)
		{
			return 1; //这帧没写完整,下次整屏重发
		}
	}
	return 0;
}

//在缓冲区点亮一个像素
static void OLED_DrawPoint(uint8_t x,uint8_t y)
{
	if(x < OLED_WIDTH && y < OLED_HEIGHT)
	{
		gram[y/8][x] |= (uint8_t)(1<<(y%8));
	}
}

//按GBK双字节查汉字,返回汉字字模数组的索引,找不到返回 0xFF
static uint8_t OLED_FindChinese(char * p)
{
	for(uint8_t i=0;i<OLED_CN_NUM;i++)
	{
		if(s_cn_str[i*2] == p[0] && s_cn_str[i*2+1] == p[1])
		{
			return i;
		}
	}
	return 0xFF;
}

//按码值查字符,返回字符字模数组的索引,找不到按'?'显示('?'是最后一项)
static uint8_t OLED_FindChar(uint8_t ch)
{
	for(uint8_t i=0;i<OLED_ASC_NUM;i++)
	{
		if(s_asc_key[i] == ch)
		{
			return i;
		}
	}
	return (uint8_t)(OLED_ASC_NUM-1);
}

//显示一个字符:6x12点阵,x,y 是像素坐标
static void OLED_ShowChar(uint8_t x,uint8_t y,uint8_t index)
{
	for(uint8_t r=0;r<12;r++)
	{
		//取出这个字符第r行的数据,只用低6位
		uint8_t data = s_asc[index][r];
		for(uint8_t c=0;c<6;c++)
		{
			if((data & (0x80>>c)) != 0)
			{
				OLED_DrawPoint(x+c,y+r);
			}
		}
	}
}

//显示汉字:12x12点阵,index 汉字字模数组的索引
static void OLED_ShowChinese(uint8_t x,uint8_t y,uint8_t index)
{
	//索引越界就不画
	if(index >= OLED_CN_NUM)
	{
		return;
	}

	for(uint8_t r=0;r<12;r++)
	{
		//一个汉字一行占两个字节
		uint16_t data = (uint16_t)((s_cn[index][r*2]<<8) | s_cn[index][r*2+1]);
		for(uint8_t c=0;c<12;c++)
		{
			if((data & (0x8000>>c)) != 0)
			{
				OLED_DrawPoint(x+c,y+r);
			}
		}
	}
}

//显示字符串内容:汉字12宽,字符6宽,中英文混排
static void OLED_ShowString(uint8_t x,uint8_t y,uint8_t * str)
{
	while(*str != 0)
	{
		//GBK编码里一个汉字占两个字节,首字节大于0x80
		if(*str >= 0x80 && *(str+1) != 0)
		{
			OLED_ShowChinese(x,y,OLED_FindChinese((char *)str));
			x = x+12;
			str = str+2;
		}
		else
		{
			OLED_ShowChar(x,y,OLED_FindChar(*str));
			x = x+6;
			str++;
		}
	}
}

//显示0.1单位的数值:235 显示成 23.5,unit 是后面的单位(%)
static void OLED_ShowX10(uint8_t x,uint8_t y,int32_t value,char * unit)
{
	//定义数字字符串
	char nums[16]={0};
	uint8_t * p = (uint8_t *)nums;

	//负数先补个负号,后面按绝对值拼
	if(value < 0)
	{
		*p = '-';
		p = p+1;
		value = -value;
	}

	//整数部分和小数部分分开拼
	sprintf((char *)p,"%ld.%ld%s",(long)(value/10),(long)(value%10),unit);

	//输出字符串
	OLED_ShowString(x,y,(uint8_t *)nums);
}

//显示系统状态:一帧数据刷一屏
void OLED_ShowStatus(SystemView * view)
{
	uint8_t * s;
	SampleStatus rs;
	uint8_t ok_t;
	uint8_t ok_h;

	if(view == NULL)
	{
		return;
	}

	//温湿度都要是有效数据才显示,越界就当作没读到
	rs = view->reading.status;
	ok_t = (rs == SAMPLE_VALID && view->reading.temp_c10 > -1000 && view->reading.temp_c10 < 1000) ? 1 : 0;
	ok_h = (rs == SAMPLE_VALID && view->reading.rh10 <= 1000) ? 1 : 0;

	//先清空缓冲区,再往上画
	memset(gram,0,sizeof(gram));

	//第1行:整体状态
	if(rs == SAMPLE_WAITING)
	{
		s = (uint8_t *)"未知"; //刚上电,还没读到数据
	}
	else if(view->env == ENV_FAULT || rs == SAMPLE_ERROR || rs == SAMPLE_STALE)
	{
		s = (uint8_t *)"故障";
	}
	else
	{
		s = (uint8_t *)"正常";
	}
	OLED_ShowString(0,Y_STAT,(uint8_t *)"衣柜状态:");
	OLED_ShowString(X_STAT,Y_STAT,s);

	//第2行:温度
	OLED_ShowString(0,Y_TH,(uint8_t *)"温度");
	if(ok_t != 0)
	{
		OLED_ShowX10(X_V1,Y_TH,view->reading.temp_c10,"");
	}
	else
	{
		OLED_ShowString(X_V1,Y_TH,(uint8_t *)"--");
	}

	//第2行右边:湿度
	OLED_ShowString(X_LBLH,Y_TH,(uint8_t *)"湿度");
	if(ok_h != 0)
	{
		OLED_ShowX10(X_V3,Y_TH,(int32_t)view->reading.rh10,"%");
	}
	else
	{
		OLED_ShowString(X_V3,Y_TH,(uint8_t *)"--");
	}

	//第3行:人员
	OLED_ShowString(0,Y_WHO,(uint8_t *)"人员:");
	switch(view->person)
	{
		case PERSON_PRESENT: s = (uint8_t *)"有人"; break;
		case PERSON_ABSENT:  s = (uint8_t *)"无人"; break;
		default:             s = (uint8_t *)"未知"; break;
	}
	OLED_ShowString(X_V1,Y_WHO,s);

	//第3行右边:门
	OLED_ShowString(X_LBL2,Y_WHO,(uint8_t *)"门:");
	OLED_ShowString(X_V2,Y_WHO,(view->door_open_cmd != 0) ? (uint8_t *)"开" : (uint8_t *)"关");

	//第4行:风扇
	OLED_ShowString(0,Y_OUT,(uint8_t *)"风扇:");
	OLED_ShowString(X_V1,Y_OUT,(view->fan_on_cmd != 0) ? (uint8_t *)"开" : (uint8_t *)"关");

	//第4行右边:照明
	OLED_ShowString(X_LBL2,Y_OUT,(uint8_t *)"照明:");
	OLED_ShowString(X_V3,Y_OUT,(view->light_on_cmd != 0) ? (uint8_t *)"开" : (uint8_t *)"关");

	//第5行:环境
	OLED_ShowString(0,Y_ENV,(uint8_t *)"环境:");
	switch(view->env)
	{
		case ENV_NORMAL: s = (uint8_t *)"正常"; break;
		case ENV_HIGH:   s = (uint8_t *)"超限"; break;
		case ENV_FAULT:  s = (uint8_t *)"故障"; break;
		default:         s = (uint8_t *)"未知"; break;
	}
	OLED_ShowString(X_V1,Y_ENV,s);

	//第5行右边:报警
	OLED_ShowString(X_LBL2,Y_ENV,(uint8_t *)"报警:");
	OLED_ShowString(X_V3,Y_ENV,(view->alarm_on_cmd != 0) ? (uint8_t *)"开" : (uint8_t *)"关");

	//画面没变就不重发,省总线时间
	if(memcmp(gram,displayed,sizeof(gram)) == 0)
	{
		return;
	}

	//写完整了才记成"屏上已有",没写完整下次一定重发
	if(OLED_Refresh() == 0)
	{
		memcpy(displayed,gram,sizeof(gram));
	}
}
