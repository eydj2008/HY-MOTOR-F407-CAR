
#include "main.h"
#include "stm32f4xx_hal.h"



void BootToBFunc(void)
{
    void (*pUserApp)(void);
    u32 JumpAddress;
    
    #if 1
	      //updata:
	            __asm("CPSID  I");    //关中断     __asm("CPSIE  I");   //开中断
        
				JumpAddress = *(volatile uint32_t*) (USER_FLASH_IAP_ADDRESS_B+4);
				pUserApp = (void (*)(void)) JumpAddress;
				/* Initialize user application's Stack Pointer */
				__set_PSP(*(volatile uint32_t*) USER_FLASH_IAP_ADDRESS_B);
				__set_CONTROL(0);
				__set_MSP(*(volatile uint32_t*) USER_FLASH_IAP_ADDRESS_B);
				pUserApp();
				//*************************Jump to User Application area end***************************
	 #endif


}

void BootToAFunc(void)
{
    void (*pUserApp)(void);
    u32 JumpAddress;
    
    #if 1
	      //updata:
	            __asm("CPSID  I");    //关中断     __asm("CPSIE  I");   //开中断
        
				JumpAddress = *(volatile uint32_t*) (USER_FLASH_IAP_ADDRESS_A+4);
				pUserApp = (void (*)(void)) JumpAddress;
				/* Initialize user application's Stack Pointer */
				__set_PSP(*(volatile uint32_t*) USER_FLASH_IAP_ADDRESS_A);
				__set_CONTROL(0);
				__set_MSP(*(volatile uint32_t*) USER_FLASH_IAP_ADDRESS_A);
				pUserApp();
				//*************************Jump to User Application area end***************************
	 #endif


}



