/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"
#include "cmsis_os.h"
#include "key.h"
#include "hardware.h"


#define    KeyNumVal        4                //定义按键个数


static u32 IO_KeyFunc(u16 KeyNum)
{
     u32 io;

     switch (KeyNum)
     {
     	case 0:
               io = IO_KEY1;
     		break;
     	case 1:
               io = IO_KEY2;
     		break;
          case 2:
               io = IO_KEY3;
     		break;
     	case 3:
               io = IO_KEY4;
     		break;
     	default:
     		break;
     }
     
     return io;
}


//=============================================================================================================
void ReadKeyFunc(void)
{
    u16 i;
     
    KEY_CODE_Type CodeKey[KeyNumVal];

    memset(CodeKey,0,sizeof(CodeKey));
     
     for (i=0;i<KeyNumVal;i++)
     {
          CodeKey[i] = ScanKeyFunc(i);
          if (CodeKey[i])      
         {
             Power.iOffLCDLed = 0;    //有按键 不关显示屏
             Power.iKeyOut = 0;    //有按键 不显示待机界面
         }
     }
    
    Key1CodeFunc(CodeKey[0]);
    Key2CodeFunc(CodeKey[1]);
    Key3CodeFunc(CodeKey[2]);
    Key4CodeFunc(CodeKey[3]);

//--------------------------------------------------------
}


//=============================================================================================================
KEY_CODE_Type ScanKeyFunc(u16 KeyNum)
{
   static u16 iKey[KeyNumVal];
   
   static u16 iKeyRelease[KeyNumVal];   
     
   KEY_CODE_Type keycode[KeyNumVal];
     
   u16 i;

     for (i=0;i<KeyNumVal;i++)
     {
          keycode[i] = C_NO_KEY_CODE;
     }     
     
    if (KeyNum >= KeyNumVal)   return C_NO_KEY_CODE;   
     
    if (iKey[KeyNum] <= C_30ms)
    {
        
        if (IO_KeyFunc(KeyNum))
        {
            if (iKeyRelease[KeyNum]  >= C_25ms)  //无连续H 认为无按键 去掉干扰
            {
                iKey[KeyNum] = 0;
                keycode[KeyNum]  =  C_NO_KEY_CODE;
            }
            else
            {
                iKeyRelease[KeyNum]++;
            }
        }
        else
        {
            iKeyRelease[KeyNum]  = 0;
            if (++iKey[KeyNum] == C_25ms)  //5*5ms
            {
               keycode[KeyNum]  =  C_KEY_CODE; //key down  执行一次
            }
            else if (iKey[KeyNum] == C_30ms) 
            {
                //keycode[KeyNum]  =  C_NO_KEY_CODE;   //CLR KEY
            }
        }
    }
    else if (iKey[KeyNum]  < C_15s)
    {
        if (IO_KeyFunc(KeyNum))
        {
            if (++iKeyRelease[KeyNum]  == C_35ms)  //无连续H 认为无按键 去掉干扰
            {
                iKey[KeyNum]  = 0;
                keycode[KeyNum]  =  C_KEY_RELEASE_CODE;   //执行一次
            }
            else if (iKeyRelease[KeyNum] == C_30ms) 
            {
                //keycode[KeyNum]  =  C_NO_KEY_CODE;   //CLR KEY
            }
        }
        else
        {
            iKeyRelease[KeyNum]  = 0;
             
            ++iKey[KeyNum];

            if (iKey[KeyNum] >= C_300ms)  //5*5ms
            {
               keycode[KeyNum]  =  C_KEY_LONG_CODE; //key down
            }
//            else if (iKey[KeyNum] >= C_1s && iKey[KeyNum] < C_2s)  //5*5ms
//            {
//               keycode[KeyNum]  =  C_KEY_1_S_CODE; //key down
//            }
//            else if (iKey[KeyNum] >= C_2s && iKey[KeyNum] < C_3s)  //5*5ms
//            {
//               keycode[KeyNum]  =  C_KEY_2_S_CODE; //key down
//            }
//            else
//            {
//            
//            }
        }
    }
    else
    {
        if (IO_KeyFunc(KeyNum))
        {
            if (++iKeyRelease[KeyNum]  >= C_25ms)  //无连续H 认为无按键 去掉干扰
            {
                iKey[KeyNum]  = 0;
                keycode[KeyNum]  =  C_KEY_RELEASE_CODE;
            }
        }
        else
        {
            iKeyRelease[KeyNum]  = 0;
        }
    }
    
    return keycode[KeyNum];

}




