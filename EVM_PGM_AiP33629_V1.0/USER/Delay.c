/******************************************************************************
 * @file      Delay.c
 * @author    
 * @version   
 * @date      
 * @brief     
 * @note
******************************************************************************/

/* 头文件 -------------------------------------------------------------------*/
#include "Delay.h"


/* 宏定义 -------------------------------------------------------------------*/


/* 变量 ---------------------------------------------------------------------*/


/**
 * @funtion    Delay_us
 * @brief      US延时
 * @param[in]  无     
 * @param[out] 无
 * @return     无
 */
void Sys_Delay_us(unsigned int us)
{
	unsigned int x;
	x = us;
	while(x--)
	{
	  _nop_();
	}
}

/**
 * @funtion    Delay_ms
 * @brief      ms延时
 * @param[in]  无     
 * @param[out] 无
 * @return     无
 */
void Sys_Delay_ms(unsigned int ms)
{
	unsigned int x;
	unsigned char i;
	unsigned char j;
	
	x = ms;
	
	while(x--)
	{
		i = 35;
		while(i--)
		{
			j = 33;
			while(j--);
		}
	}
}

