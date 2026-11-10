
#ifndef __DISPLAY_H
#define __DISPLAY_H

/* Includes ------------------------------------------------------------------*/
//#include "types.h"


//u16 DelayJoyStick(u16 nTime);
void Time_Display(u8 Line,u32 TimeVar);

//extern void Display_TXDData(u8 x,u8 y,u8 *Val);
//extern void Display_RXDData(u8 x,u8 y,u8 *Val);
extern void Display255(u8 Line,u8 data);
extern void Display512(u8 Line,u16 data);
extern void DisplayData(u8 Line,u16 data);
extern void DisplayLiveTime(u8 Line,u32 data1,u16 data2);

extern void  ShowADValue(u8 Line);
extern void  ShowTempValue(u8 Line,u8 Inx);
extern void DisplayLine(u8 Line,u8 *DisplayDataPtr);
extern u8 KeyDelay(u8 clear);
extern void LM75Display(void);
extern void SdPage(u8 *DisplayDataPtr);
extern void Display_DMXData(u8 *Val);
extern void StandByFunc(void);
extern void DisplayData5Byte(u8 Line,s32 data);


#endif

