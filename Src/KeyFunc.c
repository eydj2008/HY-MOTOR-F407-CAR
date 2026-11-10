/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"
#include "cmsis_os.h"
#include "key.h"
#include "menu.h"



/*
1、“0”：设置项  ——加
2、“1”：设置项  ——减
3、“2”：设置数据——加    
4、“3”：设置数据——减

*/

u16  KeyLongFlag = 0;

//============================================================================================
void Key1DownFunc(void)   //0
{

//     Menu_Key = ESC;
}

void Key1ReleaseFunc(void)   //0
{
     KeyLongFlag = 0;
//     Menu_Key = NOKEY;
}

void Key1NOkeyFunc(void)   //0
{


}

void Key2DownFunc(void)   //0
{
//     Menu_Key = DOWN;

}

void Key2ReleaseFunc(void)   //0
{
     KeyLongFlag = 0;
     //Menu_Key = NOKEY;
}
void Key2NOkeyFunc(void)   //0
{


}

//============================================================================================
void Key3DownFunc(void)  //++
{
//     Menu_Key = UP;
}

void Key3ReleaseFunc(void)   //0
{
     KeyLongFlag = 0;
//     Menu_Key = NOKEY;
}
void Key3NOkeyFunc(void)   //0
{


}

//============================================================================================
void Key4DownFunc(void)   //--
{
     //Menu_Key = ENTER;

}

void Key4ReleaseFunc(void)   //0
{
     KeyLongFlag = 0;
     //Menu_Key = NOKEY;
}

void Key4NOkeyFunc(void)   //0
{


}

//=============================================================================================================================
void Key1LongFunc(void)   //0
{

}


//============================================================================================
void Key2LongFunc(void)  //1
{
     static u16 i = 0;
     
     KeyLongFlag = 1;
     
     if (++i < 10)    return;    //5*10ms
     i = 0;
          
     //Menu_Key = DOWN;
}

//============================================================================================
void Key3LongFunc(void)  //++
{
     static u16 i = 0;
     
     KeyLongFlag = 1;
     
     if (++i < 10)    return;
     i = 0;
     
     //Menu_Key = UP;
}

//============================================================================================
void Key4LongFunc(void)   //--
{
     
}

//=============================================================================================================================
void Key1Long1sFunc(void)   //0
{

}


//============================================================================================
void Key2Long1sFunc(void)  //1
{
    
}

//============================================================================================
void Key3Long1sFunc(void)  //++
{

     
}

//============================================================================================
void Key4Long1sFunc(void)   //--
{
     
}

