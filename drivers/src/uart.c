#include "uart.h"

void uart_init(uint32_t baud){
	//打开时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	
	//初始化初始化 PA9/PA10
	GPIO_InitTypeDef GPIO_InitStruct;
	
	//PA9 TX
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;//复用推挽输出
	GPIO_Init(GPIOA, &GPIO_InitStruct);
	//PA10  RX
	GPIO_InitStruct.GPIO_Mode 	= GPIO_Mode_IPU;      //上拉输入
	GPIO_InitStruct.GPIO_Pin 		= GPIO_Pin_10; 				
	GPIO_InitStruct.GPIO_Speed 	= GPIO_Speed_50MHz;   
  GPIO_Init(GPIOA, &GPIO_InitStruct);
	/*
		配置USART1	
		BaudRate = baud
		WordLength = 8bit
		StopBits = 1
		Parity = none
		Mode = Rx | Tx
		FlowControl = none*/
		USART_InitTypeDef USART_InitStruct;
		
		USART_InitStruct.USART_BaudRate = baud;
		USART_InitStruct.USART_HardwareFlowControl 	= USART_HardwareFlowControl_None; //不使用硬件流控制
		USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
		USART_InitStruct.USART_Parity = USART_Parity_No; //不校验
		USART_InitStruct.USART_StopBits 						= USART_StopBits_1;  //1 位停止位
		USART_InitStruct.USART_WordLength 					= USART_WordLength_8b;  //8位数据位		
		
		USART_Init(USART1,&USART_InitStruct);
		
		//使能
		USART_Cmd(USART1,ENABLE);
		
	}


// usart3 --- 接蓝牙（PB10=TX, PB11=RX）
void uart3_init(uint32_t baud)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    // GPIOB + AFIO + USART3 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    // PB10 = USART3_TX
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // PB11 = USART3_RX
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = baud;   // JDY31: 9600
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;

    USART_Init(USART3, &USART_InitStructure);
    USART_Cmd(USART3, ENABLE);
}
	
	
	
	
	
	
int uart_read_byte(uint8_t *out){
	  // 1) 参数检查：out 不能为 NULL（懒得做）
    // 2) 判断 RXNE 
	if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == SET)
	{
		uint16_t data = USART_ReceiveData(USART1);
		*out = (uint8_t)data;//只取低八位
		
		return 1;
	}
    //     没数据：return 0
	else
	{
		return 0;
	}

}
 

int uart3_read_byte(uint8_t *out)
{
    if (USART_GetFlagStatus(USART3, USART_FLAG_RXNE) == SET)
    {
        *out = (uint8_t)USART_ReceiveData(USART3);
        return 1;
    }
    return 0;
}
//=====================usart3的发送函数=====================
void uart3_send_byte(uint8_t b)
{
    USART_SendData(USART3, b);
    while (USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET) { }
}

void uart3_send_str(const char *s)
{
    while (*s) uart3_send_byte((uint8_t)*s++);
}

//==========================================================
#if 1
#pragma import(__use_no_semihosting)             
//标准库需要的支持函数                 
struct __FILE 
{ int handle; 
}; 

FILE __stdout;       
//定义_sys_exit()以避免使用半主机模式    
void _sys_exit(int x) 
{ x = x; } 

//重定义fputc函数 
int fputc(int ch, FILE *f)
{      
    while((USART1->SR&0X40)==0);//循环发送,直到发送完毕   
    USART1->DR = (u8) ch;      
   return ch;
}
#endif 


