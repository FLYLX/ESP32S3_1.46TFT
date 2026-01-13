/******************************************************************************
// * 文件名：Dislay.c
// *   作者：
// *   版本：
// *   介绍：单点函数、呼吸灯函数、炫彩函数等
******************************************************************************/
/* 头文件 -------------------------------------------------------------------*/
#include "Display.h"  

/* 宏定义 -------------------------------------------------------------------*/

/* 变量 ---------------------------------------------------------------------*/
/**********************************************************
//	*	函数名称：AiP33629单点扫描函数
//	*	功		能：逐点扫描
//	*	参		数：
//	*	返 回 值：
***********************************************************/
void AiP33629_LED_SCAN(void)
{	  
	  unsigned char i,j;
		for(i=0;i<9;i++)
		{
			for(j=0;j<8;j++)
		  {
				AiP33629_I2C_Write_Single(i,j,0xff,1);
				if(j>0)AiP33629_I2C_Write_Single(i,j-1,0x00,1);			
				Sys_Delay_ms(100);					
			}	
		  AiP33629_I2C_Write_Single(i,0,0x00,8);	
		}			
		for(i=0;i<9;i++)
		{			
			for(j=8;j<16;j++)
		  {
				AiP33629_I2C_Write_Single(i,j,0xff,1);
				if(j>0)AiP33629_I2C_Write_Single(i,j-1,0x00,1);			
				Sys_Delay_ms(100);					
			}				
			AiP33629_I2C_Write_Single(i,8,0x00,8);			
		}
}
/**********************************************************
//	*	函数名称：AiP33629  RGB选色函数
//	*	功		能：全局RGB选色，如写全红灯、全绿灯、全蓝灯
//	*	参		数：
//	*	返 回 值：
***********************************************************/
void AiP33629_LED_SCAN_RGB(unsigned char R_dat,unsigned char G_dat,unsigned char B_dat)
{	  
	unsigned char i,j;
	AiP33629_start();					   //开始
	AiP33629_write(Address_Write_00);
	AiP33629_ACK();	
	AiP33629_write(0x68);				//写入地址
	AiP33629_ACK();
  for(j=0;j<3;j++)
	{
    for(i=0;i<16;i++)
		{
		AiP33629_write(B_dat);			 //bule
		AiP33629_ACK();			
		}
		for(i=0;i<16;i++)
		{
		AiP33629_write(R_dat);			 //read
		AiP33629_ACK();			
		}
		for(i=0;i<16;i++)
		{
		AiP33629_write(G_dat);			 //grean
		AiP33629_ACK();			
		}
	}	
	  AiP33629_stop();					 //结束
}
/**********************************************************
//	*	函数名称：AiP33629  RGB函数
//	*	功		能：
//	*	参		数：
//	*	返 回 值：
***********************************************************/
void AiP33629_RGB_Display(unsigned int RGB_dat)
{	  
	unsigned char i,j;
	unsigned char R_dat,G_dat,B_dat;

	B_dat=0xff&RGB_dat;
	G_dat=0xff&(RGB_dat>>8);	
	R_dat=0xff&(RGB_dat>>16);
	
	AiP33629_start();					   //开始
	AiP33629_write(Address_Write_00);
	AiP33629_ACK();	
	AiP33629_write(0x68);				//写入地址
	AiP33629_ACK();
  for(j=0;j<3;j++)
	{
    for(i=0;i<16;i++)
		{
		AiP33629_write(B_dat);			 //bule
		AiP33629_ACK();			
		}
		for(i=0;i<16;i++)
		{
		AiP33629_write(R_dat);			 //read
		AiP33629_ACK();			
		}
		for(i=0;i<16;i++)
		{
		AiP33629_write(G_dat);			 //grean
		AiP33629_ACK();			
		}
	}	
	  AiP33629_stop();					 //结束
}
/**********************************************************
//	*	函数名称：AiP33629  RGB呼吸灯函数
//	*	功		能：
//	*	参		数：
//	*	返 回 值：
***********************************************************/
void AiP33629_LED_SCAN_RGB_Breath()
{	  
	  unsigned int i;
	
	unsigned char xdata indexWAVE[] = {
		  0,  0,  1,  1,  2,  2,  2,  2,  3,  3,  4,
		  4,  5,  5,  6,  7,  8,  9, 10, 11, 13,
		 15, 17, 19, 22, 25, 28, 32, 36,
		 41, 47, 53, 61, 69, 79, 89,102,
		116,131,149,170,193,219,255,
		255,219,193,170,149,131,116,
		102, 89, 79, 69, 61, 53, 47, 41,
		 36, 32, 28, 25, 22, 19, 17, 15,
		 13, 11, 10,  9,  8,  7,  6,  5,  5,  4,
		  4,  3,  3,  2,  2,  2,  2,  1,  1,  0,  0
		
	};
	
	

		
		for(i=0;i<88;i++)//红
	  {
			AiP33629_LED_SCAN_RGB(indexWAVE[i],0x00,0x00);
			Sys_Delay_ms(20);	
	  }
		
		for(i=0;i<88;i++)//绿
	  {
			AiP33629_LED_SCAN_RGB(0x00,indexWAVE[i],0x00);
			Sys_Delay_ms(20);	
	  }
		for(i=0;i<88;i++)//蓝色
	  {
			AiP33629_LED_SCAN_RGB(0x00,0x00,indexWAVE[i]);
			Sys_Delay_ms(20);	
	  }	
		for(i=0;i<88;i++)//紫色
	  {
			AiP33629_LED_SCAN_RGB(indexWAVE[i],0x00,indexWAVE[i]);
			Sys_Delay_ms(20);	
	  }	

		for(i=0;i<88;i++)//黄色
	  {
			AiP33629_LED_SCAN_RGB(indexWAVE[i],indexWAVE[i],0x00);
			Sys_Delay_ms(20);	
	  }	
		for(i=0;i<88;i++)//青色
	  {
			AiP33629_LED_SCAN_RGB(0x00,indexWAVE[i],indexWAVE[i]);
			Sys_Delay_ms(20);	
	  }	
		for(i=0;i<88;i++)//白色
	  {
			AiP33629_LED_SCAN_RGB(indexWAVE[i],indexWAVE[i],indexWAVE[i]);
			Sys_Delay_ms(20);	
	  }	
}
/**********************************************************
//	*	函数名称：AiP33629  RGB呼吸灯渐变函数
//	*	功		能：
//	*	参		数：
//	*	返 回 值：
***********************************************************/
void AiP33629_LED_RGB_Breath1()
{	  
	  unsigned char i;

		for(i=0;i<255;i++)//红-黄渐变
		{
			AiP33629_LED_SCAN_RGB(254,i,0);
//			Sys_Delay_ms(5);	
		}
		for(i=0;i<255;i++)//黄-绿渐变
		{
			AiP33629_LED_SCAN_RGB(254-i,254,0);
//			Sys_Delay_ms(5);	
		}
		for(i=0;i<255;i++)//绿-青渐变
		{
			AiP33629_LED_SCAN_RGB(0,254,i);
//			Sys_Delay_ms(5);	
		}
		for(i=0;i<255;i++)//青-蓝渐变
		{
			AiP33629_LED_SCAN_RGB(0,254-i,254);
//			Sys_Delay_ms(5);	
		}
		for(i=0;i<255;i++)//蓝-紫渐变
		{
			AiP33629_LED_SCAN_RGB(i,0,254);
//			Sys_Delay_ms(5);	
		}
		for(i=0;i<255;i++)//紫-红渐变
		{
			AiP33629_LED_SCAN_RGB(254,0,254-i);
//			Sys_Delay_ms(5);	
		}
}


/**********************************************************
//	*	函数名称：AiP33629  彩虹灯轮换函数
//	*	功		能：
//	*	参		数：
//	*	返 回 值：
***********************************************************/
unsigned char AiP33629_LED_RGB_Switch(unsigned char sta, unsigned char pwm)
{
	unsigned char tt;
	switch(sta)
	{
		case 0: tt = 20;break;
		case 1: tt = 20;break;
		case 2: tt = pwm;break;
		case 3: tt = 127;break;
		case 4: tt = 127;break;
		case 5: tt = (127-pwm);break;
	}
	return tt;
}
/**********************************************************
//	*	函数名称：AiP33629  RGB彩虹呼吸灯
//	*	功		能：
//	*	参		数：
//	*	返 回 值：
***********************************************************/
void AiP33629_LED_RGB_Breath2()
{	  
	  unsigned char i,j,k;
		unsigned char xdata led_sta[18]={0,3,4,1,2,5,
                                     1,4,5,2,3,0,
                                     2,5,0,3,4,1};
	
	//
	//AiP33629_LED_SCAN_RGB(254,  i,    0);     
	//AiP33629_LED_SCAN_RGB(254-i,254,  0);      
	//AiP33629_LED_SCAN_RGB(0,    254,  i);
	//AiP33629_LED_SCAN_RGB(0,    254-i,254);
	//AiP33629_LED_SCAN_RGB(i,    0,    254);
	//AiP33629_LED_SCAN_RGB(254,  0,    254-i);
	//

		//4 2 0
		//5 3 1
		//0 4 2
		//1 5 3
		//2 0 4
		//3 1 5


	while(1)
	{
		for(j=20;j<128;j++)//红-黄渐变
		{

			AiP33629_start();					   //开始
			AiP33629_write(Address_Write_00);
			AiP33629_ACK();	
			AiP33629_write(0x68);				//写入地址
			AiP33629_ACK();

			for(k=0;k<18;k++)
			{
				for(i=0;i<8;i++)
				{
					AiP33629_write(AiP33629_LED_RGB_Switch(led_sta[k],j));
					AiP33629_ACK();
				}
			}
			AiP33629_stop();					 //结束
			
		}
		
		for(j=0;j<18;j++)
		{
			led_sta[j] += 1;
			if( led_sta[j] == 6)
				led_sta[j]=0;
		}
	}
}


