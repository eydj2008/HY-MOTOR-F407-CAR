
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"
#include "hardware.h"
#include "extern.h"


TimeFlag_type TimeFlag;

//==============================================================================================
void delayus(u16 u)			//delay routine		
{
	static u16 i;
	for(i=0;i<u*8;i++)		//*4  64M 1us  *1 16M  1us
	{
	     NOP();NOP();NOP();NOP();NOP();NOP();NOP();NOP();
	}
}

//==============================================================================================
void delayms(u16 m)
{
	static u16 j;
	static u16 i;
	
	for(i=0; i<m*8; i++)	  //*4  64M 1ms  *1 16M  1ms
	    for(j=0; j<2000; j++)
	        NOP();
}

u16 funcTime = 0, funcmaxTime = 0;

//==============================================================================================
void HAL_TIM_OC_DelayElapsedCallback(TIM_HandleTypeDef *htim)
{
    switch (htim->Channel)
    {
    case HAL_TIM_ACTIVE_CHANNEL_1:  //200us       ENCODER  
        
#ifdef APP
       #if ENCODER_EXIT_Val == 0
       TIM10->CNT = 0;
    
           MotorEncoderFunc();
    
       funcTime = TIM10->CNT;
    
      if (funcTime > funcmaxTime)
	 {
		funcmaxTime = funcTime;
	 }
      
       #endif
        
        HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_2);             //D4
#endif
        TIM9->CCR1 += Timer9cc1; 
        break;
    case HAL_TIM_ACTIVE_CHANNEL_2:
        //------------------------------------------------------
            
        //COM1_HeadFunc();
    
        //HAL_GPIO_TogglePin(GPIOE,GPIO_PIN_13);
        //TimeFlag.t5ms = 1;
        //Flag.TimeMotor = 1;
    
        osSystickHandler();
    
        TIM9->CCR2 += Timer9cc2;
        break;

    default:
        break;
    }
}

//==============================================================================================
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
     
     //huart->RxState;
     if(huart->Instance==USART1)              // from LED
     {    
          //USART_DMXReceiveFunc(huart->pRxBuffPtr);
     }    
     else if(huart->Instance==UART4)          // from DMX IN
     {    
          //USART_DMXReceiveFunc(huart->pRxBuffPtr);
     }
     
}


















