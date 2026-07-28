#include "test_pwm.h"
#include "yl_pwm.h"

/* 不精确延时 */
extern void delayms(uint32_t ms);

#if (STC8A == 1)

/**
  * @brief    测试STC8A 母板 PWM  接口 
  *
  * @param    无
  *
  * @return   无
  *
  * @note      
  *
  * @see      
  *
  */
void Test_PWM(void)
{
	char xdata duty = 0;
	
	PWM_Init(2, 0, 12500, 0);
	PWM_Init(2, 1, 12500, 0);
	PWM_Init(2, 2, 12500, 0);
	PWM_Init(2, 3, 12500, 0);
	
	
	while(1)
	{
		
		if(duty > 0)
		{
			PWM_SetDuty(2, 0, 0);
			PWM_SetDuty(2, 1, duty * 1000);
			PWM_SetDuty(2, 2, 0);
			PWM_SetDuty(2, 3, duty * 1000);
		}
		else
		{
			PWM_SetDuty(2, 0, -duty * 1000);
			PWM_SetDuty(2, 1, 0);
			PWM_SetDuty(2, 2, -duty * 1000);
			PWM_SetDuty(2, 3, 0);
		}
		
		
		
		duty ++;
		
		if(duty > 5)
		{
			duty = -5;
		}
		
		delayms(1000);
	}
	
}


#else


/**
  * @brief    测试STC8H 母板 PWM  接口 
  *
  * @param    无
  *
  * @return   无
  *
  * @note      
  *
  * @see      
  *
  */
void Test_PWM(void)
{
	char xdata duty = 8;
	
	PWM_Init(0, 0, 12500, 0);   //初始化 P10
	PWM_Init(1, 1, 12500, 0);   //初始化 P22
	PWM_Init(1, 2, 12500, 0);   //初始化 P24
	PWM_Init(1, 3, 12500, 0);   //初始化 P26
	
	
	while(1)
	{
		
		if(duty > 0)
		{
			PWM_SetDuty(0, 0, 0);
			PWM_SetDuty(1, 1, duty * 1000);
			PWM_SetDuty(1, 2, 0);
			PWM_SetDuty(1, 3, duty * 1000);
		}
		else
		{
			PWM_SetDuty(0, 0, -duty * 1000);
			PWM_SetDuty(1, 1, 0);
			PWM_SetDuty(1, 2, -duty * 1000);
			PWM_SetDuty(1, 3, 0);
		}
		
		
		
		//duty ++;
		
//		if(duty > 5)
//		{
//			duty = -5;
//		}
		
//		delayms(1000);
	}
	
}




void Test_Servo(void)
{
	PWM_Init(0, 7, 50, Servo_Center_Mid);   // 舵机初始化 P10
	while(1)
	{
		PWM_SetDuty(0, 7, Servo_Center_Mid);		//舵机控制
	}
}




#endif
