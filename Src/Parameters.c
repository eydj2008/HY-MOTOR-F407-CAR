/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"
#include "cmsis_os.h"
#include "fatfs.h"
#include "lwip.h"
#include "key.h"
#include "menu.h"
#include "hardware.h"
#include "motorf.h"
#include "artnet.h"
#include "W25Q128FVSG.h"

#include "extern.h"



u8  ParaSaveData    [1024];      //spi flash   4096B 一个扇区
u32 DataFlash       [256];          //mcu flash   1024B  
u16 UniverseAddress = 0;  //域地址
u16 ChannelModeFlag = 0; //Fast

//===============================================================================================
void ParaSaveInSpiFlashFunc(void)
{
 #ifdef APP    
       if (!Flag.WriteW25QXX)   return;
       
       Flag.WriteW25QXX = 0;     

       ParaSaveData[0] = 'Y';
       ParaSaveData[1] = 'o';
       ParaSaveData[2] = 'n';
            
       //W25QXX_Write(ParaSaveData, 0x0000, sizeof(ParaSaveData));
 #endif       
}

//===============================================================================================
void ParaSaveInMcuFlashFunc(void)
{
     u16 num;
     #ifdef APP
     if (!CheckAllMotorStopFunc())  return;        //有一电机未停止 返回
     #endif
     
     if (!Flag.WriteFlash)   return;               //写入为假 返回

     Flag.WriteFlash = 0;                          //清写入标志

     IAP_Erased_Start(FLASH_SECTOR_3, FLASH_SECTOR_3);   //DATAFLASH_ADDRESS_VAL

//     DataFlash[0] = g_netif.ip4_addr.addr;        //IP addr
//     DataFlash[1] = g_netif.netmask.addr;         //子网掩码
//     DataFlash[2] = UniverseAddress;              //域地址
//     DataFlash[3] = ChannelModeFlag;              //DMX模式

     #ifdef APP
     DataFlash[4] = 0;                            // 已经初始化过 不用再初始化
     
     for (num=0;num<MaxNumMotorVal;num++)
     {
          DataFlash[5+num] = BackOffsetPos[num];
     }
     #endif
     
     DataFlash[10] = ReceiveAddress;
       
     IAP_Flash_Write32Bit(DATAFLASH_ADDRESS_VAL, DataFlash, 11);
       

}


//===============================================================================================
void ParaSaveInFlashFunc(void)
{
     
     ParaSaveInSpiFlashFunc();
     
     ParaSaveInMcuFlashFunc();
     
}













