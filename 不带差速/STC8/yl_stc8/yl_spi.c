  #include "yl_spi.h"
  
/**
  * @brief    SPI读写N个字节
  *
  * @param    txData  ：  写入的buff
  * @param    rxData  ：  读出的buff
  * @param    len     ：  长度
  *
  * @return   无
  *
  * @note     无
  *
  * @see      uint8_t tbuff[2], rbuff[2];
  * @see      SPI_ReadWriteNByte(tbuff, rbuff, 2); //使用SPI 读写两个字节 
  *
  */
uint8_t  SPI_ReadWriteNByte(uint8_t *txData, uint8_t *rxData, uint8_t len)
{
#if (STC8A== 1)
	SPI_SS_1 = 0;
#else
	SPI_SS_4 = 0;
#endif
	while(len--)
	{
		SPDAT = *txData++;
		SPI_Wait();
		*rxData++ = SPDAT;
	}
#if (STC8A== 1)
	SPI_SS_1 = 1;
#else
	SPI_SS_4 = 1;
#endif
	return 0;
}
  