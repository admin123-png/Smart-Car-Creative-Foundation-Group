#include "test_key.h"
#include "yl_key.h"
#include "yl_led.h"


/** 声明外部延时函数 */
extern void delayms(uint32_t ms);


/**
  * @brief    测试按键
  *
  * @param    无
  *
  * @return   无
  *
  * @note     无
  *
  * @see      Test_KEY();
  *
  * @date     2019/6/4 星期二
  */
void Test_KEY(void)
{ 
    LED_Init();
    KEY_Init(); 
    while (1)
    {  
        switch(KEY_Read(1))  
        {
            case 1:
                LED_Color(red);     
                break;           
            case 2:      
                LED_Color(green);   
                break;
            case 3:      
                LED_Color(blue);    
                break;
            default:
                LED_Color(white);   
                break;
        }

        delayms(50);
    }
}