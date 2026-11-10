/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"
#include "cmsis_os.h"
#include "lwip.h"
#include "key.h"
#include "menu.h"
#include "hardware.h"
#include "motorf.h"
#include "artnet.h"
#include "spi_flash.h"
#include "extern.h"

//======================================================================================================
//说明: 最大1MBit 一个节目
//      16MB 共16个节目  一个节目最大1911包数据 一包数据大小为536BYTE
static u16 AutoProgramFunc(void)  //10ms
{
 
   return 3;  
}


//======================================================================================================
// 功能:网络  DMX512 手动 三个选择输出
//
//
void ArtNetDataProcessingFunc(void)  // 10ms / times
{



}






