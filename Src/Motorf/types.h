#ifndef __TYPES_H
#define __TYPES_H

#include <stdint.h>

//==========================================================================================================
//dj.y

//typedef   signed          char   s8;
//typedef   signed short     int   s16;
//typedef   signed           int   s32;
////typedef   signed       __INT64   s64;

//typedef unsigned          char   u8;
//typedef unsigned short     int   u16;
//typedef unsigned           int   u32;
//typedef unsigned       __INT64   u64;

//typedef const int32_t       sc32;  /*!< Read Only */
//typedef const int16_t       sc16;  /*!< Read Only */
//typedef const int8_t        sc8;   /*!< Read Only */

//typedef __IO int32_t        vs32;
//typedef __IO int16_t        vs16;
//typedef __IO int8_t         vs8;

//typedef __I int32_t         vsc32;  /*!< Read Only */
//typedef __I int16_t         vsc16;  /*!< Read Only */
//typedef __I int8_t          vsc8;   /*!< Read Only */

//typedef uint32_t            u32;
//typedef uint16_t            u16;
//typedef uint8_t             u8;

//typedef const uint32_t      uc32;  /*!< Read Only */
//typedef const uint16_t      uc16;  /*!< Read Only */
//typedef const uint8_t       uc8;   /*!< Read Only */

//typedef __IO uint32_t       vu32;
//typedef __IO uint16_t       vu16;
//typedef __IO uint8_t        vu8;

//typedef __I uint32_t        vuc32;  /*!< Read Only */
//typedef __I uint16_t        vuc16;  /*!< Read Only */
//typedef __I uint8_t         vuc8;   /*!< Read Only */



//#define CLI()		  	 __set_PRIMASK(1) //NVIC_SETPRIMASK();NVIC_SETFAULTMASK();
//#define SEI()			 __set_PRIMASK(0) //NVIC_RESETPRIMASK();NVIC_RESETFAULTMASK();
//#define NOP()			 __nop()


//#define   BIT0           0X0001
//#define   BIT1           0X0002
//#define   BIT2           0X0004
//#define   BIT3           0X0008
//#define   BIT4           0X0010
//#define   BIT5           0X0020
//#define   BIT6           0X0040
//#define   BIT7           0X0080
//#define   BIT8           0X0100
//#define   BIT9           0X0200
//#define   BIT10          0X0400
//#define   BIT11          0X0800
//#define   BIT12          0X1000
//#define   BIT13          0X2000
//#define   BIT14          0X4000
//#define   BIT15          0X8000


typedef enum {false = 0, true = !false} bool;

#define  UcharToWord(HIGH,LOW)      ((u16)(((u16)HIGH << 8) | (u16)LOW))


//KEY
typedef enum eKEY
{
    C_NO_KEY_CODE  = 0,

    C_KEY_CODE,
    C_KEY_RELEASE_CODE,
    C_KEY_LONG_CODE,      //3
    C_KEY_1_S_CODE,
    C_KEY_2_S_CODE,       //5
    C_KEY_5_S_CODE,       //
    C_KEY_10_S_CODE,      //
    C_KEY_15_S_CODE,      //8
    C_KEY_2_CLICK_CODE,

} KEY_CODE_Type;


typedef enum
{

    DisConnet = 0,
    ChkConnet, //
    Normal,
    OverPower   //>500W

} Status_type;


//------------------------------------------------------------------------------------------------------
typedef struct tFlag
{
    u8 RevArtNetStart:1;
    u8 TimeMotor:1;
    u8 RstMotor:1;       //电机复位完成
    u8 AdjMotor:1;
    u8 SendOver:1;

    u8 EraseApp:1;
    u8 DmxSignal:1;
    u8 ArtNetSignal:1;
    u8 ManualDMX:1;         //手动控制

    u8 LEDmode:1;          //DMX LED 显示方式
    u8 DmxLedOff:1;        //关DMX LED

    //u8 EncoderFlag:1;       //打开和关闭 此功能
    u8 DHCP:1;             //自动取得IP ADDR

    u8 WriteW25QXX:1;         //准备写入SPI FLASH
    u8 WriteFlash:1;          //准备写入MCU FLASH

    u8 Time1ms:1;
    u8 Time5ms:1;
    u8 Time10ms:1;
    u8 Time100ms:1;
    u8 Time1s:1;
    u8 Time30s:1;
    u8 Time1min:1;
    u8 Time30min:1;

} Flag_type;

extern Flag_type Flag;

typedef struct tflagTime
{
    u8 t5ms:1;
    u8 t5msA:1;
    u8 t5msC:1;
    u8 t1s:1;
    u8 t1sA:1;
    u8 t2s:1;
    u8 t5s:1;
    u8 t10s:1;
    u8 t1min:1;
    u8 t120s:1;


} TimeFlag_type;

extern TimeFlag_type TimeFlag;


typedef struct tPower
{
    u8  TimeH;
    u8  TimeM;


    u8  IRQFlag;

    u16 iSec;
    u16 iSleeping;
    u16 iArtSignalOutTime;   //没信号计数
    u16 iDmxSignalOutTime;   //没信号计数
    u16 iDmxLedOff;          //超过10S关LED

    u16 iOffLCDLed;            //LCD OFF
    u16 iTimes;
    u16 iTestC;
    u16 iKeyOut;            //无按键 按下

    s16  TempMotor;       //电机温度
    s16  TempPower;       //电源温度
    u16  TimeFunc;        //关键的函数时间
    u16  MaxTimeFunc;

    u32 iHours;


} Power_type;

extern Power_type     Power;

typedef struct tTime
{
    u8 hours;
    u8 min;   //minute
    u8 sec;   //second


} Time_type;

extern Time_type     Time;

/* Date Structure definition */
typedef struct tDate
{
    u8  month;
    u8  day;
    u16 year;
} Date_type;

extern Date_type       Date;
extern Date_type       ValidDate;


typedef struct tCom   // RFcard Customers
{
    u16 status;
    u16 iHead;
    u16 iError;
    u16 iTime;

    u32 size;

} Com_type;

extern Com_type     Com;

typedef struct tTimeA   // RFcard Customers
{
    u16 DutyCCR1;
    u16 DutyCCR2;
    u16 DutyCCR3;
    u16 DutyCCR4;

} TimeA_type;

extern TimeA_type     MotorPwm;

// 升级包结构
typedef struct tMCUData               //加密后的数据格式  +16B = 1024
{
    u8  head[7];   //yonyon.
    u8  fadd;   //高四位
    u32 crc32;
    u32 leng;
    u8 data[1008];
} type_MCUData;


typedef struct tFlashData     //参数保存结构体
{
    u32 IP4addr;


} FlashData_type;


//节目数据结构
typedef struct tProgram
{
    u32 addr;
    u32 length;

} Program_type;





#endif





