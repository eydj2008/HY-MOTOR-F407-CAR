/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2020 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under Ultimate Liberty license
  * SLA0044, the "License"; You may not use this file except in compliance with
  * the License. You may obtain a copy of the License at:
  *                             www.st.com/SLA0044
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
//#include <stdlib.h>
//#include <stdio.h>
//#include <string.h>
//#include "LCD.h"

#include <stdlib.h> 
#include <math.h>
#include <string.h>
#include <stdio.h>
//#include "iwdg.h"
#include "tim.h"
#include "freemaster.h"


typedef int32_t  s32;
typedef int16_t s16;
typedef int8_t  s8;

typedef uint32_t  u32;
typedef uint16_t u16;
typedef uint8_t  u8;

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

#define  FREEMASTER                          1

#define  DEBUG_VAL                           5

//=======================================================================================================
#define CyclePWM		                    1500   //48KHZ  //3456  20.833KHZ

#define PanHall                             0x01
#define TiltHall                            0x02

//------LEDErrorStatus-----------------------
#define ErrorNO				0x0000

#define ErrorComBrd1		   0x0001
#define ErrorComBrd2		   0x0002
#define ErrorComBrd3		   0x0004
#define ErrorPanHall   		0x0008
#define	ErrorTiltHall		0x0010
#define ErrPanEncoder		0x0020
#define ErrTiltEncoder		0x0040
#define xxxxxxxxxxxxx		0x0080	   //test?---

#define	ErrorIrisHall		0x0100
#define ErrorGobo1Hall		0x0200
#define ErrorGobo1Rota		0x0400
#define ErrorGobo2Hall		0x0800
#define ErrorPrismHall		0x1000
#define ErrorFocusHall		0x2000
#define ErrorZoomHall		0x4000
#define ErrTemperature		0x8000

//========================================================================================================
#define MAXMOTORSPEED                    380
#define step							        128		    //ϸ߲  ޸ģϸй
#define MaxStep 						        16			  //
#define SMALL_STEP						     128          //ϸֲ ʼ
#define StartPostion					        1024        //
#define MotorXResetBackPostion			    ((s32)(StartPostion+MaxStep*255*7))
#define MotorYResetBackPostion			    ((s32)(StartPostion+MaxStep*255*3))

/* Private define ------------------------------------------------------------*/
#define CLI()		  	        __set_PRIMASK(1)					
#define SEI()			        __set_PRIMASK(0)
#if defined(__ICCARM__)
#define NOP()			        __no_operation()      //IAR
#else
#define NOP()			        __nop()               //MDK
#endif
#define Delay100ns()        NOP();NOP();NOP();NOP();NOP();   //72 NOP == 1us
#define Delay200ns()        NOP();NOP();NOP();NOP();NOP();NOP();NOP();NOP();NOP();NOP();
                           
//=============================================================================
#define	YES			        1
#define	NO			        0
#define True		        1
#define False		        0

//=============================================================================
#define DMXLEDH()           (GPIOB->BSRR = GPIO_Pin_2)
#define DMXLEDL()           (GPIOB->BRR  = GPIO_Pin_2)

// #define DMXLED1H()           (GPIOC->BSRR = GPIO_Pin_4)
// #define DMXLED1L()           (GPIOC->BRR  = GPIO_Pin_4)
// #define DMXLED2H()           (GPIOC->BSRR = GPIO_Pin_5)
// #define DMXLED2L()           (GPIOC->BRR  = GPIO_Pin_5)


//=============================================================================
#define XEnCoderA           (GPIOC->IDR & GPIO_Pin_2)
#define XEnCoderB           (GPIOC->IDR & GPIO_Pin_3)

#define YEnCoderA           (GPIOC->IDR & GPIO_Pin_0)
#define YEnCoderB           (GPIOC->IDR & GPIO_Pin_1)
//-----------------------------------------------------------------------------

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
#define Debug_printf	       printf
/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
extern const u16 SinDataA[];
extern const u16 SinDataB[];
extern const u16 SinDataC[];
extern const u16 SinDataD[];
extern const u16 SpeedCurveTimerVal[];
extern const u16 SpeedCurve64TimerValUp[];
extern const u16 SpeedCurve64TimerValDown[];

extern u16 TIM1CCR1_Val;
extern u16 TIM1CCR2_Val;
extern u16 TIM1CCR3_Val;
extern u16 TIM1CCR4_Val;

extern u16 MotorXSpeedPos;
extern s32 CounterMotorXStepPostionCurrent;
extern u16 MotorXStep_StartStop; 

extern u16 MotorYSpeedPos;
extern s32 CounterMotorYStepPostionCurrent;
extern u16 MotorYStep_StartStop; 

extern u8 DecayXCurrentFlag;

void LED_FLASH(u16 times);
void ReadKEYFunc(void);

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

extern void USART_DMXReceiveFunc(u16 UDR);

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
