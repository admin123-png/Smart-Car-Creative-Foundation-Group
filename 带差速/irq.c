#include "main.h"

/* STC8H中断表
中断源    中断向量    次序    优先级设置    优先级    中断请求位    中断允许位
INT0       0003H        0      PX0PX0H      0/1/2/3       IE0          EX0
Timer0     000BH        1      PT0,PT0H     0/1/2/3     TF0            ET0
INT1       0013H        2      PX1,PX1H     0/1/2/3     IE1            EX1
Timer1     001BH        3      PT1,PT1H     0/1/2/3     TF1            ET1
UART1      0023H        4      PS,PSH       0/1/2/3     RI || TI       ES
ADC        002BH        5      PADC,PADCH   0/1/2/3     ADC_FLAG       EADC
LVD        0033H        6      PLVD,PLVDH   0/1/2/3     LVDF           ELVD
PCA        003BH        7      PPCA,PPCAH   0/1/2/3     CCF1           ECCF1
UART2      0043H        8      PS2,PS2H     0/1/2/3     S2RI || S2TI   ES2
SPI        004BH        9      PSPI,PSPIH   0/1/2/3     SPIF           ESPI
INT2       0053H        10                  0           INT2IF         EX2
INT3       005BH        11                  0           INT3IF         EX3
Timer2     0063H        12                  0           T2IF           ET2
INT4       0083H        16     PX4,PX4H     0/1/2/3     INT4IF         EX4
UART3      008BH        17     PS3,PS3H     0/1/2/3     S3RI || S3TI   ES3
UART4      0093H        18     PS4,PS4H     0/1/2/3     S4RI || S4TI   ES4
Timer3     009BH        19                  0           T3IF           ET3
Timer4     00A3H        20                  0           T4IF           ET4
CMP        00ABH        21     PCMP,PCMPH   0/1/2/3     CMPIF          PIE|NIE
I2C        00C3H        24     PI2C,PI2CH   0/1/2/3     RXIF           ERXI
USB        00CBH        25     PUSB,PUSBH   0/1/2/3     USB Events     EUSB
PWM1       00D3H        26     PPWM1,PPWM1H 0/1/2/3     PWM1_SR        PWM1_IER
PWM2       00DDH        27     PPWM2,PPWM2H 0/1/2/3     PWM2_SR        PWM2_IER
*/



/* 外部中断0 中断服务函数 */
void INT0Tnterrupt()   interrupt    0
{
	/* 用户代码 */
	
}

/* 外部中断1 中断服务函数 */
void INT1Tnterrupt()   interrupt    2
{
	/* 用户代码 */
	
}

/* 外部中断2 中断服务函数 */
void INT2Tnterrupt()   interrupt    10
{
	/* 用户代码 */
	INT2_Clear();
}

/* 外部中断3 中断服务函数 */
void INT3Tnterrupt()   interrupt    11
{
	/* 用户代码 */
	LED_ColorReverse(blue);
	
	INT3_Clear();
	
}

/* 外部中断4 中断服务函数 */
void INT4Tnterrupt()   interrupt    16
{
	/* 用户代码 */
	INT4_Clear();
}

/* 定时器0 中断服务函数 */
void TIMER0_Tnterrupt() interrupt    1
{
	/* 用户代码 */
	//s_timerCounter++;

}

/* 定时器1 中断服务函数 */
void TIMER1_Tnterrupt() interrupt    3
{
	/* 用户代码 */
	dianci();
}

/* 定时器2 中断服务函数 */
void TIMER2_Tnterrupt() interrupt    12
{
	/* 用户代码 */
	TIMER2_Clear();
}

/* 定时器3 中断服务函数 */
void TIMER3_Tnterrupt() interrupt    19
{
	/* 用户代码 */
	TIMER3_Clear();
}

/* 定时器4 中断服务函数 */
void TIMER4_Tnterrupt() interrupt    20
{
	/* 用户代码 */
	TIMER4_Clear();
}


/* UART1 中断服务函数 */
void UART1_Interrupt()  interrupt 4
{
	if(UART1_TxIsOk())
	{
		// 发送一个字符完成中断
		/* 用户代码 */
		
		uart1Busy = 0;     //清除正在发送标志
		Uart1_TxClear();   //清除中断标志位
	}
	if(UART1_RxIsOk())
	{
		// 接收一个字符完成中断
		/* 用户代码 */
		
		
		Uart1_RxClear();   //清除中断标志位
	}
}

/* UART2 中断服务函数 */
void UART2_Interrupt()  interrupt 8
{
	if(UART2_TxIsOk())
	{
		// 发送一个字符完成中断
		/* 用户代码 */
		
		uart2Busy = 0;     //清除正在发送标志
		Uart2_TxClear();   //清除中断标志位
	}
	if(UART2_RxIsOk())
	{
		// 接收一个字符完成中断
		/* 用户代码 */
		
		Uart2_RxClear();   //清除中断标志位
	}
}

/* UART3 中断服务函数 */
void UART3_Interrupt()  interrupt 17
{
	if(UART3_TxIsOk())
	{
		// 发送一个字符完成中断
		/* 用户代码 */
		
		uart3Busy = 0;     //清除正在发送标志
		Uart3_TxClear();   //清除中断标志位
	}
	if(UART3_RxIsOk())
	{
		// 接收一个字符完成中断
		/* 用户代码 */

		
		Uart3_RxClear();   //清除中断标志位
	}
}

/* UART1 中断服务函数 */
void UART4_Interrupt()  interrupt 18
{
	if(UART4_TxIsOk())
	{
		// 发送一个字符完成中断
		/* 用户代码 */
		
		uart4Busy = 0;     //清除正在发送标志
		Uart4_TxClear();   //清除中断标志位
	}
	if(UART4_RxIsOk())
	{
		// 接收一个字符完成中断
		/* 用户代码 */
		
		Uart4_RxClear();   //清除中断标志位
	}
}

/* 定时器1 中断服务函数 */
void ADC_Tnterrupt() interrupt    5
{
	/* 用户代码 */
	ADC_Clear();           //清除中断标志位
}

/* 其他中断服务函数，如有需要 请自行添加 */
