/*
*********************************************************************************************************
*           main application
*           ST Microelectronics STM32
* Filename      : app.c
* Version       : V1.00
* Programmer(s) : dj.y
*                 2017-8-27
*********************************************************************************************************
*/

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"
#include "extern.h"



////================================================================================================
//u16 CRC16_ChkFunc(u8 *pData,u16 length)
//{
//    int j;
//    u16 reg_crc = 0xffff;
//    while(length--)
//    {
//        reg_crc ^= *pData++;
//        for(j=0;j<8;j++)
//        {
//            if (reg_crc&0x01)
//            {
//                reg_crc = (reg_crc>>1)^0xa001;
//            }
//            else
//            {
//                 reg_crc = (reg_crc>>1);
//            }
//        }
//    }
//    return reg_crc;
//}

static uint32_t CpuID[3];  
static uint32_t mac_Code;  
static uint32_t CapMCU;

void GetSTM32F4_ID(void)    //CPU MCU ID
{  
     
    //获取CPU唯一ID   0x39003E-0x34364711-0x38373634
    CpuID[0]=*(uint32_t*)(0x1fff7a10);  
    CpuID[1]=*(uint32_t*)(0x1fff7a14);  
    CpuID[2]=*(uint32_t*)(0x1fff7a18); 
     
    CapMCU = *(uint16_t *)(0X1FFF7a22);   

    mac_Code = (CpuID[0]>>1)+(CpuID[1]>>2)+(CpuID[2]>>3);      
     
    /* printf the chipid */  
    Debug_printf("\r\n 芯片的唯一ID为: %X-%X-%X\r\n",   CpuID[0],CpuID[1],CpuID[2]);  
    Debug_printf("\r\n 芯片flash的容量为: %dK \r\n",    CapMCU); 
    Debug_printf("\r\n mac_Code: %X \r\n",              mac_Code);  
    printf("https://yonyon.taobao.com/\r\n"); 
} 

void GetCpuSTM32F4_ID(u32 *cpuid)    //CPU MCU ID
{  
     
    //获取CPU唯一ID   0x39003E-0x34364711-0x38373634
    cpuid[0]=*(uint32_t*)(0x1fff7a10);  
    cpuid[1]=*(uint32_t*)(0x1fff7a14);  
    cpuid[2]=*(uint32_t*)(0x1fff7a18); 
     
     
}

/**
  * @brief  Writes a data in a specified RTC Backup data register.
  * @param  hrtc: pointer to a RTC_HandleTypeDef structure that contains
  *                the configuration information for RTC. 
  * @param  BackupRegister: RTC Backup data Register number.
  *          This parameter can be: RTC_BKP_DRx where x can be from 0 to 19 to 
  *                                 specify the register.
  * @param  Data: Data to be written in the specified RTC Backup data register.                     
  * @retval None
  */
void BKP_WriteBackupRegister(uint32_t BackupRegister, uint32_t Data)
{
  uint32_t tmp = 0U;
  
  /* Check the parameters */
  assert_param(IS_RTC_BKP(BackupRegister));
  
  tmp = (uint32_t)&(RTC->BKP0R);
  tmp += (BackupRegister * 4U);
  
  /* Write the specified register */
  *(__IO uint32_t *)tmp = (uint32_t)Data;
}

/**
  * @brief  Reads data from the specified RTC Backup data Register.
  * @param  hrtc: pointer to a RTC_HandleTypeDef structure that contains
  *                the configuration information for RTC. 
  * @param  BackupRegister: RTC Backup data Register number.
  *          This parameter can be: RTC_BKP_DRx where x can be from 0 to 19 to 
  *                                 specify the register.                   
  * @retval Read value
  */
uint32_t BKP_ReadBackupRegister(uint32_t BackupRegister)
{
  uint32_t tmp = 0U;
  
  /* Check the parameters */
  assert_param(IS_RTC_BKP(BackupRegister));

  tmp = (uint32_t)&(RTC->BKP0R);
  tmp += (BackupRegister * 4U);
  
  /* Read the specified register */
  return (*(__IO uint32_t *)tmp);
}

//*****************************************************************************************************************
//函数:static u32 GetSector(u32 Address)
//功能:	Gets the sector of a given address
//参数: Address: Flash address   
//说明: The sector of a given address
//*****************************************************************************************************************
//static u32 GetSector(u32 Address)
//{
//  uint32_t sector = 0;
//  
//    //用MCU型号 识别FLASH扇区  待写

//    return sector;
//}

//*****************************************************************************************************************
//函数:u32 FLASH_If_Write(__IO u32* FlashAddress, u32* Data ,u32 DataLength)
//功能:	This function writes a data buffer in flash (data are 32-bit aligned).
//参数: FlashAddress: start address for writing data buffer
//      Data: pointer on data buffer
//			DataLength: length of data buffer (unit is 32-bit word)   
//说明: 0: Data successfully written to Flash memory
//      1: Error occurred while writing data in Flash memory
//		2: Written Data in flash memory is different from expected one
//*****************************************************************************************************************
static u32 FLASH_If_Write(__IO u32* FlashAddress, u32* Data ,u32 DataLength)
{
  uint32_t i = 0;

    for (i = 0; (i < DataLength) && (*FlashAddress <= (USER_FLASH_END_ADDRESS-4)); i++)
    {
        
         while(FLASH->SR & FLASH_SR_BSY);  //有操作则一直等

         FLASH->CR |= FLASH_CR_PG;         //激活 Flash 编程
         
        /* Device voltage range supposed to be [2.7V to 3.6V], the operation will be done by word */ 
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,*FlashAddress, *(uint32_t*)(Data+i)) == HAL_OK)
        {
            /* Check the written value */
            if (*(uint32_t*)*FlashAddress != *(uint32_t*)(Data+i))
            {
                /* Flash content doesn't match SRAM content */
                Debug_printf("\r\n IAP_Flash_Write error i=%d  \r\n",i);
                return(2);
            }
            /* Increment FLASH destination address */
            *FlashAddress += 4;
        }
        else
        {
            /* Error occurred while writing data in Flash memory */
            return (1);
        }
    }

  return (0);
}

//*****************************************************************************************************************
//函数:u32 FLASH_If_Erase(u32 StartSector)
//功能:	This function does an erase of all user flash area
//参数: StartSector: start of user flash area
//说明: 0: user flash area successfully erased
//      1: error occurred
//*****************************************************************************************************************
u32 FLASH_StartSector_Erase(u32 StartSector,u32 EndSector)
{
  uint32_t i = 0;
  HAL_StatusTypeDef status = HAL_ERROR;
  /* Get the sector where start the user flash area */

  for(i = StartSector; i <= EndSector; i += 1)    // i+=8
  {
        Debug_printf ("Erase sector %d. \r\n",i);
        while(FLASH->SR & FLASH_SR_BSY);  //有操作则一直等
        /* Device voltage range supposed to be [2.7V to 3.6V], the operation will be done by word */ 
        FLASH_Erase_Sector(i, FLASH_VOLTAGE_RANGE_3);

        status = FLASH_WaitForLastOperation((uint32_t)5000U);  //5S
       
        if(status != HAL_OK) 
        {
          /* Error occurred while page erase */
            Debug_printf ("Erase error! =>continue\r\n");
            //return (1);
            continue;
        }
   }
  
  return (0);
}


//*****************************************************************************************************************
//函数:void FLASH_If_Init(void)
//功能:	Unlocks Flash for write access
//参数: None
//说明: None
//*****************************************************************************************************************
/**
  * @brief  Unlocks Flash for write access
  * @param  None
  * @retval None
  */
#define  FLASH_ClearFlag          __HAL_FLASH_CLEAR_FLAG

void FLASH_If_Init(void)
{ 
//  u32 i;
//  HAL_StatusTypeDef   flashStatus; 
//     
//   
//     for(i=0;i<300000;i++)
//     {
//          flashStatus = HAL_FLASH_Unlock(); 
//          if (flashStatus == HAL_OK)   
//          {
//               break;
//          }
//     } 
     
  HAL_FLASH_Unlock();     
     
  /* Clear pending flags (if any) */ 
/*
  *            @arg FLASH_FLAG_EOP: FLASH End of Operation flag 
  *            @arg FLASH_FLAG_OPERR: FLASH operation Error flag 
  *            @arg FLASH_FLAG_WRPERR: FLASH Write protected error flag 
  *            @arg FLASH_FLAG_PGAERR: FLASH Programming Alignment error flag 
  *            @arg FLASH_FLAG_PGPERR: FLASH Programming Parallelism error flag
  *            @arg FLASH_FLAG_PGSERR: FLASH Programming Sequence error flag
  *            @arg FLASH_FLAG_RDERR: FLASH Read Protection error flag (STM32F42/43xxx and STM32F401xx devices)   
  */  
  FLASH_ClearFlag(  FLASH_FLAG_BSY | 
                    FLASH_FLAG_EOP | 
                    FLASH_FLAG_OPERR | 
                    FLASH_FLAG_WRPERR | 
                    FLASH_FLAG_PGPERR | 
                    FLASH_FLAG_PGSERR | 
                    FLASH_FLAG_PGAERR);
    
}

//*****************************************************************************************************************
//函数:void* Flash_Read(u32 addr,u8 *buf,u32 size)
//功能:	This function writes a data buffer in flash (data are 32-bit aligned).
//参数: buf: pointer on data buffer
//			addr: address of read
//			size: length of data buffer (unit is 32-bit word)   
//说明: None
//*****************************************************************************************************************

u32 IAP_Start(u32 StartSector,u32 EndSector)
{
	
      FLASH_If_Init();
  
	 return FLASH_StartSector_Erase(StartSector,EndSector);		
				
}

//*****************************************************************************************************************
//函数:void* Flash_Read(u32 addr,u8 *buf,u32 size)
//功能:	This function writes a data buffer in flash (data are 32-bit aligned).
//参数: buf: pointer on data buffer
//			addr: address of read
//			size: length of data buffer (unit is 32-bit word)   
//说明: None
//*****************************************************************************************************************
void IAP_Stop(void)
{

	HAL_FLASH_Lock();

}

//==========================================================================================
u32 IAP_Erased_Start(u32 StartSector,u32 EndSector)
{
      u32 ret;
	
      FLASH_If_Init();   //FLASH_Unlock();  AND CLR  SR flag
     
      ret = FLASH_StartSector_Erase(StartSector,EndSector);
	
	 return 	ret;		
}
//*****************************************************************************************************************
//函数:void* Flash_Read(u32 addr,u8 *buf,u32 size)
//功能:	This function writes a data buffer in flash (data are 32-bit aligned).
//参数: buf: pointer on data buffer
//			addr: address of read
//			size: length of data buffer (unit is 32-bit word)   
//说明: None
//*****************************************************************************************************************
u32 IAP_Flash_Write(u32 addr,u8 *pbuf,u32 size)
{
		u32 ret;
     
          FLASH_If_Init(); 

		ret=FLASH_If_Write(&addr,(u32*)pbuf,size);
	
		return ret;
}
//*****************************************************************************************************************
//函数:void* Flash_Read(u32 addr,u8 *buf,u32 size)
//功能:	This function writes a data buffer in flash (data are 32-bit aligned).
//参数: buf: pointer on data buffer
//			addr: address of read
//			size: length of data buffer (unit is 32-bit word)   
//说明: None
//*****************************************************************************************************************
void IAP_Flash_Read(u32 addr,u8 *pbuf,u32 size)
{
	
#if OS_CRITICAL_METHOD == 3                                         /* Allocate storage for CPU status register             */
    OS_CPU_SR  cpu_sr = 0;
#endif
    u32 i;
    u32 *p=(u32*)pbuf;     
   
    for(i=0;i<(size/sizeof(u32));i++)     // U8 => U32  /4
    {
		*(p+i) = *(__IO u32*)(addr+i*4);
    }
    
    
}

//==========================================================================================
u32 IAP_Flash_Write32Bit(u32 addr,u32 *pbuf,u32 size)
{
		u32 ret;
     
          FLASH_If_Init(); 

		ret=FLASH_If_Write(&addr,(u32*)pbuf,size);
	
		return ret;
}

//==========================================================================================
void IAP_Flash_Read32Bit(u32 addr,u32 *pbuf,u32 size)
{
	
#if OS_CRITICAL_METHOD == 3                                         /* Allocate storage for CPU status register             */
    OS_CPU_SR  cpu_sr = 0;
#endif
    u32 i;
     
    FlashProtection(WRPSTATE_DISABLE, 0);    //解除扇区保护

    for(i=0;i<size;i++)
    {
		*(pbuf+i) = *(__IO u32*)(addr+i*4);
    }

}









