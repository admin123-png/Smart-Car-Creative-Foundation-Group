#ifndef __TEST_CCD_H
#define __TEST_CCD_H

#include "stc8.h"

/**
  * @brief    CCD管脚初始化
  *
  * @param    无
  *
  * @return   无
  *
  * @note     
  *
  * @example  
  *
*/
void CCD_Init(void) ;

/**
  * @brief    CCD采集函数
  *
  * @param    p  ：  存放采集数据的首地址
  *
  * @return   无
  *
  * @note     
  *
  * @example  uint16_t ccd_buf[128];
  *           CCD_Collect(ccd_buf); 
  *
*/
void CCD_Collect(uint16_t *p) ;


/**
  * @brief    测试CCD  OLED画图 并上报上位机 
  *
  * @param    无
  *
  * @return   无
  *
  * @note     
  *
  * @example  
  *
*/
void Test_CCD(void);



#endif