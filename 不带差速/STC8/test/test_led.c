#include "yl_led.h"
#include "test_led.h"

/* ²»¾«È·ÑÓÊ± */
extern void delayms(uint32_t ms);


  
  
 /**
  * @brief    ²âÊÔLEDµÆ
  *
  * @param    
  *
  * @return   
  *
  * @note     
  *
  * @example  
  *
  */
 
  
void Test_LED(void)
{
    LED_Init();   
    while (1)
    {          
		uint8_t xdata i;

		LED_Color(red);     //ºìµÆ
		delayms(1000);
		
		LED_Color(green);   //ÂÌµÆ
		delayms(1000);
		
		LED_Color(blue);    //À¶µÆ
		delayms(1000);
		
		LED_Color(violet);  //×ÏµÆ
		delayms(1000);
		
		LED_Color(yellow);  //»ÆµÆ
		delayms(1000);
		
		LED_Color(cyan);    //ÇàµÆ
		delayms(1000);
		
		LED_Color(white);   //°×µÆ
		delayms(1000);
		
		LED_Color(black);   //¹ØµÆ
		delayms(1000);

		for( i = 0; i < 20; i++)
		{
			LED_ColorReverse(red);     //ºìµÆÉÁË¸
			delayms(100);
		}		

		for( i = 0; i < 20; i++)
		{
			LED_ColorReverse(green);   //ÂÌµÆÉÁË¸
			delayms(100);
		}		

		for( i = 0; i < 20; i++)
		{
			LED_ColorReverse(blue);    //À¶µÆÉÁË¸
			delayms(100);
		}		

		for( i = 0; i < 20; i++)
		{
			LED_ColorReverse(violet);  //×ÏµÆÉÁË¸
			delayms(100);
		}		

		for( i = 0; i < 20; i++)
		{
			LED_ColorReverse(yellow);  //»ÆµÆÉÁË¸
			delayms(100);
		}		

		for( i = 0; i < 20; i++)
		{
			LED_ColorReverse(cyan);    //ÇàµÆÉÁË¸
			delayms(100);
		}				

		for( i = 0; i < 20; i++)
		{
			LED_ColorReverse(white);   //°×µÆÉÁË¸
			delayms(100);
		}
    }
}

