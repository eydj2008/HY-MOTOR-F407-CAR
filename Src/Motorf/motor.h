#ifndef  __MOTOR_H_
#define  __MOTOR_H_

//#include "motor.h"

//-----------------------------------------------------------------------------------------------------
#define   VS_VAL                     1
#define   KEIL_VAL                   2
#define   CompilerCondition          KEIL_VAL

#if CompilerCondition== VS_VAL
#ifndef   DebugA
#define  DebugA                     1             //VS_VAL       KEIL在预定义栏有定义
#endif
#else
#define  DebugA                    5
#endif
//-----------------------------------------------------------------------------------------------------
//1-10   级 越大等级越高 0 不编译DEBUG
#if  (DebugA > 0)
#define   MOTOR_DEBUG_VAL                  3      //
#else
#define   MOTOR_DEBUG_VAL                  0
#endif
//-----------------------------------------------------------------------------------------------------
#define   ARI_INT                    1
#define   ARI_SINT                   2             //s曲线 整型算法
#define   ARI_Sfloat                 3             //s曲线 浮点算法

#define   MOTOR_Arithmetic           ARI_Sfloat

#define   SinAri1                    1             //数组  快速 但需要空间
#define   SinAri2                    2             //sin() 生成算法

/* 0x00 = 旧 sin/cos 实验分支(库内，不可用)；0x01 = 2PWM+DIR(DRV8841 PH/EN)；
   0x02 = 4 路互补 PWM，L6205 全桥标准接法，与三相分支同为纯查表 PWM。
   必须与 Motorf_V2/Motorf/inc/motor.h 保持一致：库输出 4 路占空比，
   应用侧 MotorPwnDutyCycle() 才能 4 路直给。两边不一致会导致方向脚恒低、电机抖动。 */
#define  PH_CONTROL                  2

#define    MOTOR_TYPE                3             //电机相数

#if   MOTOR_TYPE==2 
    #define   MOTOR_SinAri               SinAri2
#elif   MOTOR_TYPE==3 
    #define   MOTOR_SinAri               SinAri1
#endif

typedef   float    DataTypeMf;   //float  double

//-----------------------------------------------------------------------------------------------------
//驱动方法设置
#define  MOTOR_DRIVE_CASE    2    //1定时法   2变细分法    3 定时变细分 综合法
//电机相数设置
//#define  MOTOR_TYPE          3    //2 PHASE  3 PHASE  

//#define
#if   MOTOR_TYPE==3  //3相步进电机
    #ifndef MaxMicroStepVal
//3000*4/6.0 = 2000细分 但是要PWM占空比有那么多值  1500*4/6.0 = 1000细分
    #define    MaxMicroStepVal           3000                        //(3000*4/6=2000细分)
    #define    MicroStepVal              (MaxMicroStepVal*4/6)       //2000
    #endif
    #ifndef StepPerRoundVal
    #define    StepPerRoundVal           300                  //一圈的步数
    #endif
    
    #define    MicroStepPiDiv2Val        4/6                   //2PI = 360度  三相电机为6步
    
#elif MOTOR_TYPE==2   //2相步进电机
    #define    MaxMicroStepVal           2560   //=>2 pi = 2*MaxMicroStepVal
    #define    MicroStepVal              (MaxMicroStepVal)       //1280
    #define    StepPerRoundVal           200                    //一圈的步数  
    #define    MicroStepPiDiv2Val        1                      //2PI = 360度  二相电机为4步
#endif

//====================================================================================================
#define    MaxMicroStep              MaxMicroStepVal

#define    MaxNumMotorVal            2              //电机总数量                                   //电机个数
#define    MaxVmaxTimeVal            (60.0f*30.0f)          //最高速度时 最大时间
#define    EncoderPerCircleVal       4096           //编码器每圈的值   1024
#define    LostPosVal                5              //机械偏差  LostStep=RatioVal*LostPosVal

// 电机总行程 145步
//#define    MaxRoundVal         1*145/300    //一个DMX 0-255 为 Round 圈  %x
//         注意不能超过细分值  不然定不了位 (must angleSinAdd < SinAddVm)
//#define    MaxVtargetVal            35.0f         //3.0f=28.6rpm 10f=95 20f=190 30f=286
#define    MaxTimeVal               30.0f         //1.0f :sec 加减速段最大时间

//====================================================================================================
#define    MotorResetCCW              0          //1 为逆时针复位方向 CCW  0为顺时针复位方向CW

#define    Posper25Val               (StepPerRoundVal/4*MicroStepVal)
#define    Posper50Val               (StepPerRoundVal/2*MicroStepVal)                    
#define    Posper100Val              (StepPerRoundVal*MicroStepVal)
#define    Posper150Val              (StepPerRoundVal*3/2*MicroStepVal)                  //电机复位行程 转动多少圈(StepPerRoundVal 为一圈的值 3/2=1.5 为一圈半)
#define    PosMiddleVal              (Posper25Val-MicroStepVal*3)                        //返回中间 后面为偏移量
#define    PosMaxVal                 (MicroStepVal*StepPerRoundVal*MaxRoundVal)          //0-255 最大值

//-----------------------------------------------------------------------------------------------------
//64位 除法 很慢 慢10倍  只有硬件32位 算法
// #if (SpeedMode==2)
// 0 LINE
// 1 S 曲线
// 2 采用变细分++ --  直接 加 减速

#define  LcurveVal                  0
#define  ScurveVal                  1
#define  AcurveVal                  2

#define  SpeedMode                  ScurveVal
//-----------------------------------------------------------------------------------------------------
// 减速点 t1 的求解方式（Algorithm.c / JerkCalcPos567Func）—— 便于对比切换
//   MOTOR_JERK_SOLVE_KXX  : 迭代解  JerkV3FindRootT1Func()  牛顿迭代 15 次
//                           （原实现；J1/J2 可以不对称；单次约 5~6us @168MHz）
//   MOTOR_JERK_SOLVE_FAST : 解析解  t1 = sqrt((V3-V0)/J1)   （Algorithm2 的写法）
//                           （闭式，单次约 0.3us；前提是 J1 == J2，本工程满足）
// 注：t2 的反算式 JerkV3FindT2Func() 两份实现完全一致，不需要切换
#define  MOTOR_JERK_SOLVE_KXX        1
#define  MOTOR_JERK_SOLVE_FAST       2

#define  MOTOR_JERK_SOLVE            MOTOR_JERK_SOLVE_FAST
//-----------------------------------------------------------------------------------------------------
// 速度算法层选择（库切换）—— 对应 Lib/ 目录下的预编译算法库
//   MOTOR_ALGO_MOTORF : 原 MOTORF 算法。速度曲线由 Motorf3.c 就地续算，
//                       刹车距离等数学来自 MOTORF_Algo_CM4F 库（Algorithm.c 已库化）
//                       调用链: MotorfDriverInTimerFunc -> MotorStartBrakeFunc
//                               -> DriverSpeedCurvesFunc -> MotorPwmOutFunc
//   MOTOR_ALGO_V2     : Motorf_V2 规划器。闭式规划 + 段表求值，来自 V2Motor_CM4F 库
//                       调用链: MotorfDriverInTimerFunc -> MotorfAlgo_Step()
//                               -> MotorfAlgo_Apply() -> MotorPwmOutFunc
// 说明: 两套算法库可以同时链接（未被引用的成员不会被拉入），切换只影响这处宏。
#define  MOTOR_ALGO_MOTORF           1
#define  MOTOR_ALGO_V2               2

#ifndef  MOTOR_ALGO_SEL
#define  MOTOR_ALGO_SEL              MOTOR_ALGO_MOTORF
#endif

// V2 规划器类型（仅当 MOTOR_ALGO_SEL == MOTOR_ALGO_V2 时有效，初始化时二选一）
//   MOTOR_V2_JERK7 : 3 阶 Jerk-limited，7 段（位置/速度/加速度连续）—— 默认
//   MOTOR_V2_SNAP8 : 4 阶 Snap-limited，8/9 段（加速度/jerk 均连续，更平滑）
#define  MOTOR_V2_JERK7              1
#define  MOTOR_V2_SNAP8              2
#ifndef  MOTOR_V2_PLANNER
#define  MOTOR_V2_PLANNER            MOTOR_V2_JERK7
#endif

// ---- 跟手模式（增量式 STREAM）----
//   0 = 关闭，用上面的段表规划器（点到点，精确到位）
//   1 = 打开，每拍重算（最跟手，适合按键/DMX 连续跟随）
//   打开时 MOTOR_V2_PLANNER 被忽略；阶数由 MOTOR_STREAM_ORDER 决定
// ---- 速度跟随模式（方案③）----
//   0 = 关闭   1 = 打开：位置误差 -> 期望速度 + 加速度限幅
//   连续跟随最快（响应 2~3 拍）、无过冲、无需整定；与 STREAM_EN 同时为 1 时本项优先
#ifndef  MOTOR_V2_FOLLOW_MODE
#define  MOTOR_V2_FOLLOW_MODE        1
#endif

#ifndef  MOTOR_V2_STREAM_EN
#define  MOTOR_V2_STREAM_EN          1
#endif

// STREAM 的阶数（编进库，改了要重建 V2Motor 库）
//   3 = 只限 jerk（默认，与 MOTORF 同阶，最跟手）
//   4 = 再限 snap（jerk 连续，起停更柔）
#ifndef  MOTOR_STREAM_ORDER
#define  MOTOR_STREAM_ORDER          3
#endif
//-----------------------------------------------------------------------------------------------------
//#define  MinStepVal                10    //motor1.c
//#define  MaxStepVal                200

// 1000/(1.0/84MHZ*5000) = 16.8khz
#define  CyclePWMVal		        period_pulse_val   //5000 = 16.8K 3000 => 28KHZ  f = (1000. fcres)/PWMclcle
#define  CyclePWM1P2               (CyclePWM>>1)   //用于计算PWM输出 不要修改

//====================================================================================================
//dt 每次时间增加值      MotorTimerVal ==2000us=0.002S   0.0001 = 100us
// 注意 MSUT (MaxSinAddVal < Vm)  不然需要调小 TimerVal
#if defined(MOTOR_PC_SIM)
//---- PC simulation: runtime variable ----------------------------------------
//Period follows MotorIn_type.TimerValS / the UI setting, unit: second.
extern DataTypeMf TimerVal;
#define  MotorTimerVal             ((u32)(TimerVal*1000000.0f))   //unit: us, for TIM ARR
#define  timermsVal                (MotorTimerVal/1000.0f)        //unit: ms, 300us -> 0.3
#else
//---- MCU (Keil / IAR): compile-time constant --------------------------------
//0.00010 s = 100us（2026-11-12 由 300us 降下来）。节拍越细，同一转速下
//angleSinAdd（每拍走的微步数）越小，正弦表分辨率越高、低速越平顺。
//改这里必须同步改 main.c 的 TIM1CCR2_Val（两者一个是模型时间、一个是真实时基），
//否则实际转速会差 3 倍。同时注意中断耗时：tRunTime[1].RunMaxTime 必须明显
//小于 100us，否则节拍会丢（看 g_tick_per_bad 是否持续增长）。
#ifndef  TimerVal
#define  TimerVal                  ((DataTypeMf)0.00010f)
#endif
#ifndef  MotorTimerVal
#define  MotorTimerVal             ((u32)(TimerVal*1000000))
#endif
#ifndef  timermsVal
#define  timermsVal                MotorTimerVal/1000
#endif
#endif
//#define  C_TimeusVal               (TimerVal)         //exp1 = 60*1.0/(step*time*200/10^6 ); //time = 100us  (* r/min *)
//#define  C_TimeVal                 ((s32)60*1000*10/200)    //10  0.1ms=100us
//#define  C_TimeVal                 ((s32)(3000/C_TimeusVal))  //300000 us  1ms=300rpm 100us=3000rpm

//#define  C_V0SpeedVal              10   //5 rpm        //起始速度
#define  MotorDecCurrTimeVal       100000UL   //0.1s  us计算 停止后多久时间衰减电流 
#define  MotorDecCurrentTimeVal    (MotorDecCurrTimeVal/MotorTimerVal)   //3MS*1000=3S  2ms*1500
#define  CurrentDecVal             8/10    // 1/X   //4= 1/4 停止时电流衰减多少倍
#define  OverCurrentTimesVal       3    //过流次数
#define  MaxCurrentVal             10.0f   //单位安培 硬件最大电流值 

//#define  MulDataLineVal            ((s32)1000000)     //线性放 大后计算 不要浮点
//#define  MulDataVal                ((s32)1000000)     //s曲线  大后计算 不要浮点

//#define    startPosVal             0
//#define    endPosVal               300000  //300*3000*4/6  /2 //半圈

//====================================================================================================
//太大 速度 和 终点问题   测试通过(1-3000)
//#define  C_AccelerationVal         ((DataTypeMf)2.0)  //rad/s^3 0.5 max 1- 5000          //加加速度
#define  daVal                     (C_Jerk1Val*TimerVal)
#define  MaxAccJerkVal             ((DataTypeMf)daVal*(u32)(MaxAccRadVal/daVal + 1))   //和负载惯量有关

//检测 和 停止 允许的最大误差 细分值    2560*4/6=1800  0.1
#define  C_PosGapOffsetVal          (MicroStepVal>>1)

//-----------------------------------------------------------------------------------------------------
//#if (SpeedMode==2)                           //采用变细分++ --  直接 加 减速
//#define  C_AccVal                  1    //1 加速度 越大越慢
//#else
//#define  C_AccVal                  1    ///加速度  r/min^2    ///Microstep/100us^2
//#endif

//------------------------------------------------------------------------------------------------------
//变细分 每步加多少细分
//最小速度  最大速度
//实际限速  变细分法    add决定最大 最小 细分数
//#define    MaxMicroPerStep           3                                      //变细分法 每步的细分数 决定最高速度
#define    MinSinAddVal              ((s32)   5  )                          //7 最小速度 2560	3   3.516998828 RPM
/* 速度模式（SpeedMode.c）开关与参数 */
#ifndef  MOTOR_VELOCITY_MODE_VAL
#define  MOTOR_VELOCITY_MODE_VAL  1
#endif
#ifndef  StartRpmVal
#define  StartRpmVal              15     /* 速度模式丢步检测门槛 [RPM] */
#endif
#define    MaxSinAddVal              ((s32)  1800 )    //最大速度 300 333 RPM   /*4/6/8 则为8细分  MicroStepVal/MaxMicroPerStep


//应用层限速====================================================================
//#define    C_VminSpeedVal            0                           ///5 rpm
//#define    C_VmaxSpeedVal            300                         ///300 rpm

//调试用参数 -------------------------------------------------------------------
//#define   CurrentVal                 100/100            //不要括号 电流大小 100%  DRV8841 暂时未用

//#define   TimesVal                  ((u32)1)          //t1 max 1000   MotorTimerVal*TimesVal/1000 ms
//#define   TimesAVal                 ((u32)2*1)         //s test
//应用层限制====================================================================
//rad/s^3    冲击力
/* ---- Shared motion profile: MOTORF <-> V2 JERK7 A/B ---------------------
 * Single source of truth = V2 profile in RPM units.
 * MOTORF uses rad units:  x_rad = x_RPM * 2*pi/60.
 * V2 Motor_SetProfile() divides RPM values by 60 into rev units, so both
 * paths end up with the same physical vmax / amax / jmax.
 * NOTE: MotorfDmxControlFunc scales Vtarget/Jerk1In by (301-VMaxControl)/300,
 *       so TestMotorFucn must pass notch=1 for these nominal values to apply 1:1. */
#define MOTOR_PROFILE_VMAX_RPM      100.0f
#define MOTOR_PROFILE_AMAX_RPMS     300.0f
#define MOTOR_PROFILE_JMAX_RPMS2    1000.0f
#define MOTOR_PROFILE_RPM2RADS      (2.0f * 3.14159265359f / 60.0f)
#define MOTOR_PROFILE_VMAX_RADS     (MOTOR_PROFILE_VMAX_RPM   * MOTOR_PROFILE_RPM2RADS)
#define MOTOR_PROFILE_AMAX_RADS2    (MOTOR_PROFILE_AMAX_RPMS  * MOTOR_PROFILE_RPM2RADS)
#define MOTOR_PROFILE_JMAX_RADS3    (MOTOR_PROFILE_JMAX_RPMS2 * MOTOR_PROFILE_RPM2RADS)
#define   MOTOR_JERK_RAD_S3         MOTOR_PROFILE_JMAX_RADS3
#define   C_Jerk1Val                ((DataTypeMf)MOTOR_JERK_RAD_S3)   //was 10000.0F
#define   C_Jerk2Val                ((DataTypeMf)C_Jerk1Val) //2 3 4

//#define YES   1
//#define NO    1
//结构相关参数定义---------------------------------------------------------------
#define  Mass1             0.9f    //kg 重量  
#define  Mass2             0.9f    //kg 重量
#define  Radius1           0.1f    //M 半径
#define  Radius2           0.1f    //M 半径
#define  TaoTrque               1.0f   //N.M 力矩  根据电机力矩估算  平均力矩 按最高速度时的力矩算
#define  RatioVal          4.5f       //转速比
#define  TaoDiscount       (TaoTrque*RatioVal)  //按150RPM 算 力矩为静力矩70%

//I = (L1^2 M1)/12 + (L2^2 M2)/12    //双头转动惯量计算  主要目的限制加速度  MaxAccVal 防止丢步
//转动惯量
#define  InertiaVal           ((Radius1*Radius1*Mass1+Radius2*Radius2*Mass2)/12)  //1/6
#define  MaxAccRadVal         ((DataTypeMf)(TaoDiscount/InertiaVal))   //rad/s^2
#define  MaxAccVal            ((DataTypeMf)MaxAccRadVal/(2*Pi))        //round/s^2
//复杂时可以建立 据力矩曲线 做一个加速度表


#define BIT0		0x0001
#define BIT1		0x0002
#define BIT2		0x0004
#define BIT3        0x0008
#define BIT4		0x0010
#define BIT5		0x0020
#define BIT6		0x0040
#define BIT7		0x0080	   

#define BIT8		0x0100
#define BIT9		0x0200
#define BIT10		0x0400
#define BIT11		0x0800
#define BIT12		0x1000
#define BIT13		0x2000
#define BIT14		0x4000
#define BIT15		0x8000

//-----------------------------------------------------------------------------------------------------
typedef enum eMotorNum
{
    Motor1 = 0, //1
    Motor2,     //
    Motor3,     //
    Motor4,     //
    Motor5,     //

} MotorNum_type;


//#if CompilerCondition == VS_VAL
typedef struct tTimeA   // RFcard Customers
{
u16 DutyCCR1;
u16 DutyCCR2;
u16 DutyCCR3;
u16 DutyCCR4;


} TimeA_type;

extern TimeA_type     MotorPwm;
//#endif

typedef struct tFlag
{
    u8 KEY1:1;	
    u8 PowerSave:1;    //LPM
    u8 RevFinishUsbConfig:1;
    u8 TxSerialNum:1;
    
    u8 USB_Configured:1;
    u8 SliderKeyInt:1;
    
    u8 Com1Decode:1; 
    u8 ReceiveEP0:1;    //
    u8 ReceiveEP1:1;
    u8 ReceiveEP2:1;
    u8 ReceiveEP3:1;
    u8 ReceiveEP4:1;
    
    u8 TxdEP1:1;
    u8 TxdEP2:1;
    u8 TxdEP3:1;
    u8 TxdEP4:1;
    u8 TxdEP5:1;
    
    u8 Time1ms:1;
    u8 Time5ms:1;
    u8 Time1s:1;
    
    u8 RstMotor:1;       //电机复位完成
    u8 AdjMotor:1; 
    
    
} Flag_type;

extern Flag_type  Flag;


#define MaxNumTstData		2000

#if DEBUG >= 5
extern DataTypeMf   TstData[MaxNumTstData];   //4k
extern DataTypeMf   g_ShowData;
extern u16 g_EnShowData;
#endif

#endif
