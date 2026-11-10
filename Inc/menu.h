/******************** (C) COPYRIGHT 2009 STMicroelectronics ********************
* File Name          : menu.h
* Author             : MCD Application Team
* Version            : V2.0.0
* Date               : 04/27/2009
* Description        : This file contains all the functions prototypes for the
*                      menu navigation firmware driver.
********************************************************************************
* THE PRESENT SOFTWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
* WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE TIME.
* AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY DIRECT,
* INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING FROM THE
* CONTENT OF SUCH SOFTWARE AND/OR THE USE MADE BY CUSTOMERS OF THE CODING
* INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
*******************************************************************************/

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MENU_H
#define __MENU_H

/* Includes ------------------------------------------------------------------*/
#include "types.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
#define  MAX_MENU_LEVELS 4

#define  NOKEY      0
#define  ENTER      1
#define  RIGHT      2
#define  LEFT       3
#define  UP         4
#define  DOWN       5
#define  ESC        6

#define  UPLONG     7
#define  DOWNLONG   8



#define	Motor1DmxCh				     0 
#define	Motor2DmxCh				     1 
#define	Motor3DmxCh				     2 
#define	Motor4DmxCh				     3 
#define	Motor5DmxCh				     4 
#define	MotorVDmxCh				     5         //SPEED
#define	ResetDmxCh				     6         //rst
#define	DimmerDmxCh					7		//dimmer
#define	ShutterDmxCh					8         //flash  //Strobe
#define	RedDmxCh						9
#define	GreenDmxCh					10
#define	BlueDmxCh						11
#define	Program1DmxCh					12
#define	Program2DmxCh					13
#define	ProgramVDmxCh    				14        //





/* LCD color */
/*
#define White          0xFFFF
#define Black          0x0000
#define Grey           0xF7DE
#define Blue           0x001F
#define Blue2          0x051F
#define Red            0xF800
#define Magenta        0xF81F
#define Green          0x07E0
#define Cyan           0x7FFF
#define Yellow         0xFFE0
*/

/* Module private variables --------------------------------------------------*/
/* Exported macro ------------------------------------------------------------*/
#define countof(a) (sizeof(a) / sizeof(*(a)))

//---------------------KEY-----STM32100VII-----------------------------------


/* Private functions ---------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */

void DMXTestFunc(void);	   //test?---
void MotorTestFunc(void);  //test?---

void IPAddressFunc(void);
void NetSubMaskFunc(void);
void DMXAddressFunc(void);
void UniverseSetFunc(void);

void Menu_Init(void);
void DisplayMenu(void);
void KeyMenu(void);
u16   ReadKey(void);

void SelFunc(void);
void UpFunc(void);
void DownFunc(void);
void ReturnFunc(void);



void IdleFunc(void);
void DisplayIcons(void);
void ShowMenuIcons(void);
void FunnyCircles(void);
void STM32Intro(void);
//void HelpFunc(void);
void ResetFucn(void);
void MotorAdjustFucn(void);
void AboutFunc(void);


void SendFunc(void);
void ReceiveFunc(void);
u32  CheckBitmapFiles(void);   

void FastModeFunc(void);
void SlowModeFunc(void);

void SpeedFunc(void);
void ProgramFunc(void);

void LEDTempretureFunc(void);
void PCBTempretureFunc(void);
void LiveTimeFunc(void);
void RedLiveTimeFunc(void);
void GreenLiveTimeFunc(void);
void BlueLiveTimeFunc(void);
void WhiteLiveTimeFunc(void);

void Time_Adjust(void);
void Time_AdjustFunc(void);
void Time_Show(void);
void Time_ShowFunc(void);
void Date_Adjust(void);
void Date_Show(void);
void Alarm_Adjust(void);
void Alarm_Show(void);
void Mass_Storage_Start(void);

void PanFunc(void);
void TiltFunc(void);

void Motor1Func(void);
void Motor2Func(void);
void Motor3Func(void);
void Motor4Func(void);
void Motor5Func(void);

void ShutterFunc(void);
void DimmerFunc(void);
void RedFunc(void);
void GreenFunc(void);
void BlueFunc(void);
void WhiteFunc(void);
void ColorFunc(void);
void FocusFunc(void);
void Program1Func(void);
void Program2Func(void);

//void AutoFunc(void);

void MonitorPanFunc(void);
void MonitorTiltFunc(void);
void MonitorShutterFunc(void);
void MonitorDimmerFunc(void);
void MonitorRedFunc(void);
void MonitorGreenFunc(void);
void MonitorBlueFunc(void);
void MonitorWhiteFunc(void);
void MonitorColorFunc(void);
void MonitorFocusFunc(void);
void MonitorProgram1Func(void);
void MonitorProgram2Func(void);

extern u32 TimeDisplay;
extern u16 SendAddress;
extern u16 ReceiveAddress;
//extern u16 DMXSignalFlag;

extern u8 RXDData[512];	  //513
extern u8 TXDData[512];
//extern u16 BKPDataReg[];
extern u8 TempCelsius_Display[];
extern u8 TempFahrenheit_Display[];
//extern u16 Menu_Key;
extern s32 BackOffsetPos[];





#endif /* __MENU_H */

/******************* (C) COPYRIGHT 2009 STMicroelectronics *****END OF FILE****/
