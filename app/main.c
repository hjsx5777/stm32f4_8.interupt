#include <stdint.h>
#include <string.h>
#include "stm32f4xx.h"

int main(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);  // 打开gpioe时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE); // 打开系统配置时钟，为了使用中断

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4); // 抢占（主）优先级和响应（次）优先级：设置为4相当于分配了4个给抢占0个给响应，所以只有0-15的高低之分，没有次级判断来显得麻烦

	/*led的初始化配置*/
	GPIO_InitTypeDef GPIO_InitStruct; // 定义结构体GPIO_InitStruct。	GPIO_InitTypeDef是官方给好的结构体形式
	GPIO_StructInit(&GPIO_InitStruct);
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Medium_Speed;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_6;
	GPIO_Init(GPIOE, &GPIO_InitStruct);
	GPIO_WriteBit(GPIOE, GPIO_Pin_5 | GPIO_Pin_6, Bit_SET); // 初始化时先让led默认灭，低电平亮高电平灭

	/*按键的初始化配置*/
	GPIO_StructInit(&GPIO_InitStruct); // 使用GPIO_StructInit函数，用默认的配置先填充了结构体，防止忘记配置某个参数导致错误
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Medium_Speed;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1; // 配置引脚时，可以使用按位或的方式同时配置多个引脚，这样代码更简洁
	GPIO_Init(GPIOE, &GPIO_InitStruct);					// 传递结构体指针给初始化函数

	/*中断的初始化配置*/
	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOE, EXTI_PinSource0); // 将中断线连接到了gpioe的0号引脚上，参数1是指定gpioe，参数2是指定0号引脚
	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOE, EXTI_PinSource1);

	EXTI_InitTypeDef EXTI_InitStruct;					 // 定义官方结构体EXTI_InitStruct
	EXTI_StructInit(&EXTI_InitStruct);					 // 用函数EXTI_StructInit填充了默认配置，防止漏配置
	EXTI_InitStruct.EXTI_Line = EXTI_Line0 | EXTI_Line1; // 配置中断线
	EXTI_InitStruct.EXTI_Mode = EXTI_Mode_Interrupt;	 // 配置为中断模式，另外还有事件模式，事件模式是当触发条件满足时会在事件寄存器中记录一个事件标志位，软件可以通过查询这个标志位来判断是否发生了事件，而中断模式则是直接触发一个中断请求，让CPU去处理这个请求
	EXTI_InitStruct.EXTI_Trigger = EXTI_Trigger_Falling; // 配置为下降沿触发，另外还有上升沿触发和双边沿触发，下降沿触发就是当引脚电平从高变低时触发中断，上升沿触发就是当引脚电平从低变高时触发中断，双边沿触发就是当引脚电平发生变化时都触发中断，无论是从高变低还是从低变高
	EXTI_InitStruct.EXTI_LineCmd = ENABLE;				 // 正式授权EXTI去接受并且处理来自0号和1号引脚的中断请求
	EXTI_Init(&EXTI_InitStruct);						 // 传递结构体指针给初始化函数

	NVIC_InitTypeDef NVIC_InitStruct;					   // 定义官方结构体NVIC_InitStruct
	memset(&NVIC_InitStruct, 0, sizeof(NVIC_InitStruct));  // 将结构体内部内存块全部清零，效果和EXTI_StructInit差不多，确保结构体内没有随机值垃圾值
	NVIC_InitStruct.NVIC_IRQChannel = EXTI0_IRQn;		   // 指定现在在给0号中断线进行配置，0到4是分开的，5到9和10到15是两个共用的
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 5; // 抢占(主)优先级
	NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;		   // 响应(次)优先级，其实上面NVIC_PriorityGroup_4的设置就没有给响应优先级分配位置，但是写0也很规范没有问题
	NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;		   // 正式授权NVIC去接受并且处理来自EXTI0的中断请求
	NVIC_Init(&NVIC_InitStruct);

	NVIC_InitStruct.NVIC_IRQChannel = EXTI1_IRQn; // 指定现在在给1号中断线进行配置
	NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;  // 正式授权NVIC去接受并且处理来自EXTI1的中断请求
	NVIC_Init(&NVIC_InitStruct);				  // 传递结构体指针给初始化函数

	while (1)
	{
		;
	}
}

void EXTI0_IRQHandler(void)
{
	GPIO_ToggleBits(GPIOE, GPIO_Pin_6); // 中断时翻转led引脚的电平，达成亮灭转换
	EXTI_ClearITPendingBit(EXTI_Line0); // 清除中断的标志位
}

void EXTI1_IRQHandler(void)
{
	GPIO_ToggleBits(GPIOE, GPIO_Pin_5);
	EXTI_ClearITPendingBit(EXTI_Line1);
}
