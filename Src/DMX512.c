#include "main.h"
#include "stm32f4xx_hal.h"
#include "artnet.h"
#include "hardware.h"
//#include "extern.h"

#define  ToltalChannelVal   512
#define  SEND_LED_USART     UART4

//u16 DMXSignalFlag = 0;    //DmxSignal
u16 LEDReceiveAddress = 1;
u16 ReceiveAddress = 1;
u16 SendAddress    = 1;

u8 RXDData[ToltalChannelVal];
u8 TXDData[ToltalChannelVal];
u8 LEDData[5];                  //用于数据转发

//====================================================================================================
void USART_SendData(USART_TypeDef* USARTx, uint16_t Data)
{
  /* Check the parameters */
  assert_param(IS_USART_ALL_PERIPH(USARTx));
  assert_param(IS_USART_DATA(Data)); 
    
  /* Transmit Data */
  USARTx->DR = (Data & (uint16_t)0x01FF);
}

//====================================================================================================
uint16_t USART_ReceiveData(USART_TypeDef* USARTx)
{
  /* Check the parameters */
  assert_param(IS_USART_ALL_PERIPH(USARTx));
  
  /* Receive Data */
  return (uint16_t)(USARTx->DR & (uint16_t)0x01FF);
}



 //====================================================================================================
void USART_SendFunction(u8 *prt,u16 size)
{
	static u16 i = 0;
	static u16 j = 0;
	static u16 k = 0;
	static u16 MTBPFlag = 0;

	if (MTBPFlag)		   //0-1s
	{
		if (k++ == 2)    //100 times
		{
			k = 0;
			MTBPFlag = 0;
		}
	}
	else
	{
		k = 0;
		i++;
		MTBPFlag = 0;

		if (j >= size)
		{
			i = 0;
			j = 0;
			MTBPFlag = 1;
			//Flag.SendOver = 1;
            CLEAR_BIT(SEND_LED_USART->CR1, USART_CR1_TXEIE);
		}
		//----------------------------------------
		if (i <= 2)	  //BREAKFlag	 88us-1s
		{
			USART_SendData(SEND_LED_USART,0x0000);
		}
		else if (i == 3)  //Start Code	 44us
		{
			USART_SendData(SEND_LED_USART,0x01AA);
		}
		else// if (i == addr+3+j) //channel 1-512  44us*512
		{
			USART_SendData(SEND_LED_USART,0x0100 | (*(prt+j++)));
		}
	}
}


//====================================================================================================
void USART_DMXReceiveFunc(u16 UDR)    // interrupt 4 using 1
{
	static u16  start = 0;
	static u16  head = 0;
	static u16 counter = 0;
	//static u16 UDR  = 0;
	static u16  RXB8 = 0;
	static u16  SBUF = 0;

	//-----------------------------------------------------------------------------------//
	//UDR = USART_ReceiveData(USART3);  //16bit  0-8  9bit

	RXB8 = (u8)((UDR>>8)&0x01);

	SBUF = (u8)UDR;

	if (!RXB8)
	{
		start=0;
		if (SBUF==0x00)
		{
			head=1;
		}
	}
	else if (head==1)
	{
		head=0;
		start=0;
		if (SBUF==0x00)
		{
			start=1;
			counter=0;
		}
	}
	else if (start==1)
	{
		
        //Flag.DmxSignal = 1;       //DMX 信号
          //Power.iDmxSignalOutTime = 0;
		counter++;
		if (counter>=ReceiveAddress)
		{
           if ((counter-ReceiveAddress) < ToltalChannelVal)
           {
                RXDData[counter-ReceiveAddress] = SBUF;
           }
		}
	}
}


//====================================================================================================
void USART_LEDReceiveFunc(u16 UDR)    // interrupt 4 using 1
{
	static u16  start = 0;
	static u16  head = 0;
	static u16 counter = 0;
	//static u16 UDR  = 0;
	static u16  RXB8 = 0;
	static u16  SBUF = 0;

	//-----------------------------------------------------------------------------------//
	//UDR = USART_ReceiveData(USART3);  //16bit  0-8  9bit

	RXB8 = ((UDR>>8)&0x01);

	SBUF = UDR;

	if (!RXB8)
	{
		start=0;
		if (SBUF==0x00)
		{
			head=1;
		}
	}
	else if (head==1)
	{
		head=0;
		start=0;
		if (SBUF==0x1AA)
		{
			start=1;
			counter=0;
		}
	}
	else if (start==1)
	{
		//DMX_Flag=0;
		counter++;
		if (counter>=LEDReceiveAddress)   //LEDReceiveAddress = 1
		{
            if ((counter-LEDReceiveAddress) < sizeof(LEDData))
            {
               LEDData[counter-LEDReceiveAddress] = SBUF;
            }
		}
	}
}

/*

//===============================================================================================
void ShowSignalLEDFunc(void)
{
     static u16 iTimes2;
     static Flag_type lastFlag;
     u16 flg = 0;
     
     
      Flag.LEDmode = 1;         //10s后关 信号指示灯
     
      if (Flag.DmxLedOff && Flag.LEDmode)   //有信号时 闪10S后关闭  无信号不闪
      {             
          DMXLED_OFF();
      }
      else
      {
           if (Flag.ArtNetSignal)      //有信号则闪LED
           {                                     
               if (++iTimes2 > 5)     //闪烁速度 50ms
               {
                    iTimes2 = 0;
                    HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_4);             //DMX  100ms
               }   
           }
           else if (Flag.DmxSignal)
           {
               if (++iTimes2 > 50)    //闪烁速度 500ms
               {
                    iTimes2 = 0;
                    HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_4);             //DMX   500ms
               } 
           }
           else   //Flag.ManualDMX  关闭LED
           {
               DMXLED_OFF();
           }
     }
     //------------------------------------------------------------------------------
     if (lastFlag.ArtNetSignal != Flag.ArtNetSignal)
     {
          lastFlag.ArtNetSignal = Flag.ArtNetSignal;
          flg = 1;
     }
     
     if (lastFlag.DmxSignal != Flag.DmxSignal)
     {
          lastFlag.DmxSignal = Flag.DmxSignal;
          flg = 1;
     }
     
     if (flg)     
     {
           Flag.DmxLedOff = 0; 
           Power.iDmxLedOff = 0;        
     }
      
     //------------------------------------------------------------------------------
      if (Power.iArtSignalOutTime > 300)        //3s 内都没有信号则 CLR
      {
           Flag.ArtNetSignal = 0;           
      }
      else
      {
          Power.iArtSignalOutTime ++;   //有art dmx  Power.iArtSignalOutTime = 0;
      }
      
      if (Power.iDmxSignalOutTime > 300)        //3s 内都没有信号则 CLR
      {
           Flag.DmxSignal = 0;     
      }
      else
      {
          Power.iDmxSignalOutTime ++;  //有dmx512  Power.iDmxSignalOutTime = 0;
      }
      
      if (Power.iDmxLedOff > 1000)   //10s
      {
          Flag.DmxLedOff = 1;
      }
      else
      {
          Power.iDmxLedOff ++;
      }

}
*/







