/**************************************************************************//**
 * @file     AiP8F3516.h
 * @brief    Header File for AiP8F3516
 * @version  V1.00
 * @date     2023-05-19
 * @note
 ******************************************************************************/
#ifndef _AiP8F3516_H_
#define _AiP8F3516_H_
#include  <intrins.h>

sfr       P0                            = 0x80;                 //端口P0数据寄存器
   sbit   P07                           = P0^7;
   sbit   P06                           = P0^6;
   sbit   P05                           = P0^5;
   sbit   P04                           = P0^4;
   sbit   P03                           = P0^3;
   sbit   P02                           = P0^2;
   sbit   P01                           = P0^1;
   sbit   P00                           = P0^0;
sfr       SP                            = 0x81;                 //堆栈指针寄存器
sfr       DPL                           = 0x82;                 //数据指针低8位寄存器
sfr       DPH                           = 0x83;                 //数据指针高8位寄存器
sfr       DPL1                          = 0x82;                 //数据指针低8位寄存器1
sfr       DPH1                          = 0x83;                 //数据指针高8位寄存器1
sfr       LVICR                         = 0x86;                 //LVD控制寄存器
sfr       PCON                          = 0x87;                 //电源管理控制寄存器
sfr       P4                            = 0x88;                 //端口P4数据寄存器
   sbit   P47                           = P4^7;
   sbit   P46                           = P4^6;
   sbit   P45                           = P4^5;
   sbit   P44                           = P4^4;
   sbit   P43                           = P4^3;
   sbit   P42                           = P4^2;
   sbit   P41                           = P4^1;
   sbit   P40                           = P4^0;
sfr       CKCON                         = 0x89;
sfr       WDTDR                         = 0x8A;                 //WDT溢出寄存器,可写不可读
sfr       WDTCNT                        = 0x8A;                 //WDT计数寄存器,可读不可写
sfr       WTDR                          = 0x8B;                 //WT数据寄存器,可写不可读
sfr       WTCNT                         = 0x8B;                 //WT计数寄存器,可读不可写
sfr       EIFLAG2                       = 0x8C;                 //外部中断标志5寄存器
sfr       FRECR                         = 0x8E;                 //预分频控制寄存器
sfr       FRECNT                        = 0x8F;                 //WDT预分频计数器 

sfr       P1                            = 0x90;                 //端口P1数据寄存器 
   sbit   P14                           = P1^4;
   sbit   P13                           = P1^3;
   sbit   P12                           = P1^2;
   sbit   P11                           = P1^1;
   sbit   P10                           = P1^0;
sfr       DPS                           = 0x91;                 //数据指针选择寄存器
sfr       WDTCR                         = 0x92;                 //WDT控制寄存器
sfr       WTCR                          = 0x93;                 //WT控制寄存器
sfr       P0IO                          = 0x95;                 //端口P0方向控制寄存器
sfr       P1IO                          = 0x96;                 //端口P1方向控制寄存器
sfr       P5                            = 0x98;                 //端口P5数据寄存器
   sbit   P54                           = P5^4;
   sbit   P53                           = P5^3;
   sbit   P52                           = P5^2;
   sbit   P51                           = P5^1;
   sbit   P50                           = P5^0;
sfr       T0CR1                         = 0x99;                 //定时器T0控制寄存器1
sfr       T0CR2                         = 0x9A;                 //定时器T0控制寄存器2
sfr       T0DR1L                        = 0x9B;                 //定时器T0周期寄存器低8位
sfr       T0DR1H                        = 0x9C;                 //定时器T0周期寄存器高8位
sfr       T0DR2L                        = 0x9D;                 //定时器T0占空比寄存器低8位
sfr       T0DR2H                        = 0x9E;                 //定时器T0占空比寄存器高8位

sfr       P2                            = 0xA0;
sfr       T1CR1                         = 0xA1;                 //定时器T1控制寄存器1
sfr       T1CR2                         = 0xA2;                 //定时器T1控制寄存器2
sfr       T1DR1L                        = 0xA3;                 //定时器T1周期寄存器低8位
sfr       T1DR1H                        = 0xA4;                 //定时器T1周期寄存器高8位
sfr       T1DR2L                        = 0xA5;                 //定时器T1占空比寄存器低8位
sfr       T1DR2H                        = 0xA6;                 //定时器T1占空比寄存器高8位
sfr       P4IO                          = 0xA7;                 //端口P4方向控制寄存器
sfr       IE0                           = 0xA8;                 //中断控制寄存器0
   sbit   EA                            = IE0^7;                //全局中断使能
   sbit   INT5IE                        = IE0^5;                //外部中断5使能
   sbit   INT4IE                        = IE0^4;                //外部中断4使能
   sbit   INT3IE                        = IE0^3;                //外部中断3使能
   sbit   INT2IE                        = IE0^2;                //外部中断2使能
   sbit   INT1IE                        = IE0^1;                //外部中断1使能
   sbit   INT0IE                        = IE0^0;                //外部中断0使能
sfr       IE1                           = 0XA9;                 //中断控制寄存器1
sfr       IE2                           = 0XAA;                 //中断控制寄存器1
sfr       ADCCRL                        = 0xAB;                 //AD控制寄存器低字节
sfr       ADCCRH                        = 0xAC;                 //AD控制寄存器高字节
sfr       ADCDRL                        = 0xAD;                 //AD转换结果寄存器低字节
sfr       ADCDRH                        = 0xAE;                 //AD转换结果寄存器高字节
sfr       P5IO                          = 0xAF;                 //端口P5方向控制寄存器

sfr       P3                            = 0xB0;
sfr       T2CR1                         = 0xB1;                 //定时器T2控制寄存器1
sfr       T2CR2                         = 0xB2;                 //定时器T2控制寄存器2
sfr       T2DR1L                        = 0xB3;                 //定时器T2周期寄存器低8位
sfr       T2DR1H                        = 0xB4;                 //定时器T2周期寄存器高8位
sfr       T2DR2L                        = 0xB5;                 //定时器T2占空比寄存器低8位
sfr       T2DR2H                        = 0xB6;                 //定时器T2占空比寄存器高8位
sfr       EIFLAG1                       = 0xB7;                 //外部中断标志4寄存器
sfr       IP0                           = 0xB8;                 //中断优先级控制寄存器
   sbit   IP0_5                         = IP0^5;
   sbit   IP0_4                         = IP0^4;
   sbit   IP0_3                         = IP0^3;
   sbit   IP0_2                         = IP0^2;
   sbit   IP0_1                         = IP0^1;
   sbit   IP0_0                         = IP0^0;   

sfr       EIFLAG0                       = 0xC0;                 //外部中断标志0寄存器
sfr       UART1CR1                      = 0xC1;                 //UART1控制寄存器1
sfr       UART1CR2                      = 0xC2;                 //UART1控制寄存器2
sfr       UART1CR3                      = 0xC3;                 //UART1控制寄存器
sfr       UART1SR                       = 0xC4;                 //UART1状态寄存器
sfr       UART1DR                       = 0xC5;                 //UART1数据寄存器
sfr       UART1BRR1                     = 0xC6;                 //UART1波特率控制寄存器1
sfr       UART1BRR2                     = 0xC7;                 //UART1波特率控制寄存器2
sfr       OSCCR                         = 0XC8;                 //系统时钟控制寄存器
sfr       UART2CR1                      = 0xC9;                 //UART2控制寄存器1
sfr       UART2CR2                      = 0xCA;                 //UART2控制寄存器2
sfr       UART2CR3                      = 0xCB;                 //UART2控制寄存器3
sfr       UART2DR                       = 0xCC;                 //UART2数据寄存器
sfr       UART2SR                       = 0xCD;                 //UART2状态寄存器
sfr       UART2BRR1                     = 0xCE;                 //UART2波特率控制寄存器1
sfr       UART2BRR2                     = 0xCF;                 //UART2波特率控制寄存器2

sfr       PSW                           = 0xD0;                 //程序状态寄存器
   sbit   CY                            = PSW^7;
   sbit   AC                            = PSW^6;
   sbit   RS1                           = PSW^4;
   sbit   RS0                           = PSW^3;
   sbit   OV                            = PSW^2;
   sbit   P                             = PSW^0;
sfr       I2CSR1                        = 0xD1;                 //I2C状态寄存器1
sfr       I2CSR2                        = 0xD2;                 //I2C状态寄存器2
sfr       I2CDR                         = 0xD3;                 //I2C控制寄存器
sfr       I2CADDR                       = 0xD4;                 //I2C从机地址寄存器
sfr       I2CCCRL                       = 0xD5;                 //I2C时钟控制寄存器低字节
sfr       I2CCCRH                       = 0xD6;                 //I2C时钟控制寄存器高字节
sfr       I2CTOCR                       = 0xD7;                 //I2C超时控制寄存器
sfr       LVRCR                         = 0xD8;                 //LVR控制寄存器
sfr       I2CCR1                        = 0xD9;                 //I2C控制寄存器
sfr       SPICR1                        = 0xDA;                 //SPI控制寄存器1
sfr       SPICR2                        = 0xDB;                 //SPI控制寄存器2
sfr       SPISR                         = 0xDC;                 //SPI状态寄存器
sfr       SPIDR                         = 0xDD;                 //SPI数据寄存器
sfr       FSCR1                         = 0xDE;                 //页保护控制寄存器
sfr       KEYCODE                       = 0xDF;                 //钥密寄存器

sfr       ACC                           = 0xE0;                 //累加器A
sfr       RSTFR                         = 0xE8;                 //复位标志寄存器

sfr       B                             = 0xF0;                 //累加器B
sfr       SYSCR1                        = 0XF2;
sfr       SYSCR2                        = 0XF3;
sfr       SYSCR                         = 0XF4;                 //唤醒时钟控制寄存器
sfr       CKCR                          = 0XF5;                 //系统时钟源控制寄存器
sfr       OSCCR1                        = 0XF6;                 //系统时钟控制寄存器1
sfr       OSCTS                         = 0XF7;                 //外部晶振稳定时间检测寄存器
sfr       IP1                           = 0xF8;                 //中断优先级控制寄存器1
   sbit   IP1_5                         = IP1^5;
   sbit   IP1_4                         = IP1^4;
   sbit   IP1_3                         = IP1^3;
   sbit   IP1_2                         = IP1^2;
   sbit   IP1_1                         = IP1^1;
   sbit   IP1_0                         = IP1^0;
sfr       FSCR                          = 0xFC;                 //自编程控制寄存器
sfr       FSDR                          = 0xFD;                 //自编程数据寄存器
sfr       FSALR                         = 0xFE;                 //自编程低位地址寄存器
sfr       FSAHR                         = 0xFF;                 //自编程高位地址寄存器

//=============================================================
// ESFR
//=============================================================
#define   TOUCHRES       *((unsigned char code *)(0x0027))        //RB校验寄存器 
	
#define   P0PU           *((unsigned char xdata *)(0x40E1))     //端口P0上拉控制寄存器
#define   P1PU           *((unsigned char xdata *)(0x40E2))     //端口P1上拉控制寄存器
#define   P4PU           *((unsigned char xdata *)(0x40E5))     //端口P4上拉控制寄存器
#define   P5PU           *((unsigned char xdata *)(0x40E6))     //端口P5上拉控制寄存器

#define   EIPOL0         *((unsigned char xdata *)(0x4118))     //外部中断触发控制寄存器0
#define   EIPOL1         *((unsigned char xdata *)(0x4119))     //外部中断触发控制寄存器1
#define   EINT4SEL       *((unsigned char xdata *)(0x411A))     //外部中断4输入端口选择寄存器
#define   EINT5SEL       *((unsigned char xdata *)(0x411B))     //外部中断5输入端口选择寄存器

#define   CCTCR0         *((unsigned char xdata *)(0x4130))     //CCT控制寄存器0
#define   CCTCR1         *((unsigned char xdata *)(0x4131))     //CCT控制寄存器1
#define   CCTCR2         *((unsigned char xdata *)(0x4132))     //CCT控制寄存器2
#define   CCTCR3         *((unsigned char xdata *)(0x4133))     //CCT控制寄存器3
#define   CCTDRL         *((unsigned char xdata *)(0x4134))     //CCT计数结果低字节寄存器(只读)
#define   CCTDRH         *((unsigned char xdata *)(0x4135))     //CCT计数结果高字节寄存器(只读)
#define   CCTIDA         *((unsigned char xdata *)(0x4136))     //CCT上拉电流源配置寄存器
#define   CCTANA         *((unsigned char xdata *)(0x4137))     //CCT扫描参数配置寄存器
#define   CCTCH0         *((unsigned char xdata *)(0x4138))     //CCT通道选择寄存器0
#define   CCTCH1         *((unsigned char xdata *)(0x4139))     //CCT通道选择寄存器1
#define   CCTCH2         *((unsigned char xdata *)(0x413A))     //CCT通道选择寄存器2
#define   CCTCH3         *((unsigned char xdata *)(0x413B))     //CCT通道选择寄存器3

#define   SLEDC          *((unsigned char xdata *)(0x4144))     //端口驱动电流选择寄存器      
#define   P0DC           *((unsigned char xdata *)(0x4145))     //端口P0驱动电流使能寄存器
#define   P1DC           *((unsigned char xdata *)(0x4146))     //端口P1驱动电流使能寄存器
#define   P4DC           *((unsigned char xdata *)(0x4149))     //端口P4驱动电流使能寄存器
#define   P5DC           *((unsigned char xdata *)(0x414A))     //端口P5驱动电流使能寄存器

#define   ADAN0          *((unsigned char xdata *)(0x4150))     //AD模拟输入端口使能控制寄存器0
#define   ADAN1          *((unsigned char xdata *)(0x4151))     //AD模拟输入端口使能控制寄存器1
#define   ADAN4          *((unsigned char xdata *)(0x4154))     //AD模拟输入端口使能控制寄存器4
#define   COMCR          *((unsigned char xdata *)(0x4159))     //COM口使能控制寄存器
#define   LCMCR0         *((unsigned char xdata *)(0x415A))     //映射端口控制寄存器0
#define   LCMCR1         *((unsigned char xdata *)(0x415B))     //映射端口控制寄存器1
#define   LCMCR2         *((unsigned char xdata *)(0x415C))     //映射端口控制寄存器2
#define   LCDCR          *((unsigned char xdata *)(0x415D))     //LCD控制寄存器

#define   RAMCTRL        *((unsigned char xdata *)(0x41D0))     //RAM数据校验状态及控制寄存器
#define   SFRSAFECR      *((unsigned char xdata *)(0x41D1))     //SFR安全保护寄存器

#define   T5PWMOE        *((unsigned char xdata *)(0x41E2))     //定时器5通道输出使能寄存器
#define   T5DCR1         *((unsigned char xdata *)(0x41E3))     //定时器5死区控制寄存器1
#define   T5DCR2         *((unsigned char xdata *)(0x41E4))     //定时器5死区控制寄存器2
#define   T5DR0L         *((unsigned char xdata *)(0x41E6))     //定时器5周期寄存器低8位
#define   T5DR0H         *((unsigned char xdata *)(0x41E7))     //定时器5周期寄存器高8位
#define   T5DR1L         *((unsigned char xdata *)(0x41E9))     //定时器5通道1占空比寄存器低8位
#define   T5DR1H         *((unsigned char xdata *)(0x41EA))     //定时器5通道1占空比寄存器高8位 
#define   T5DR2L         *((unsigned char xdata *)(0x41EB))     //定时器5通道2占空比寄存器低8位
#define   T5DR2H         *((unsigned char xdata *)(0x41EC))     //定时器5通道2占空比寄存器高8位
#define   T5DR3L         *((unsigned char xdata *)(0x41ED))     //定时器5通道3占空比寄存器低8位
#define   T5DR3H         *((unsigned char xdata *)(0x41EE))     //定时器5通道3占空比寄存器高8位
#define   T5CR1          *((unsigned char xdata *)(0x41EF))     //定时器5控制寄存器1
#define   T5DR4L         *((unsigned char xdata *)(0x41F1))     //定时器5通道4占空比寄存器低8位
#define   T5DR4H         *((unsigned char xdata *)(0x41F2))     //定时器5通道4占空比寄存器高8位
#define   T5DR5L         *((unsigned char xdata *)(0x41F3))     //定时器5通道5占空比寄存器低8位 
#define   T5DR5H         *((unsigned char xdata *)(0x41F4))     //定时器5通道5占空比寄存器高8位
#define   T5DR6L         *((unsigned char xdata *)(0x41F5))     //定时器5通道6占空比寄存器低8位
#define   T5DR6H         *((unsigned char xdata *)(0x41F6))     //定时器5通道6占空比寄存器高8位
#define   T5CR2          *((unsigned char xdata *)(0x41F7))     //定时器5控制寄存器2

//===================其他=============================================================
#define   NOP            _nop_()
#define   SystemKeyCode  KEYCODE=0x3C;KEYCODE=0x02;KEYCODE=0xA0;   //关闭系统控制寄存器写保护
#define   FSCRKeyCode    KEYCODE=0x3C;KEYCODE=0x02;KEYCODE=0xA1;   //关闭FSCR写保护
#define   KeyCodeOff     KEYCODE=0x00;

#endif