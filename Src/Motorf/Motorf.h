#ifndef __MOTORF_H_
#define __MOTORF_H_

#include "motor.h"        //电机公共定义


//电机公共定义
//-----------------------------------------------------------------------------------------------------
typedef enum eMotor
{
    stop = 0,
    cw,      //1 顺时针(clockwise)；
    ccw,     //2 逆时针(counterclockwise)；
    add,     //3
    max,     //4    //梯形最大速度
    dec,     //5
    willbak, //6    //待反转
    constant,//7    //恒速
    error,   //8
    reset,   //9
    willInvert //10 速度模式：待反转（速度降到最低后再反方向）
} M_type;

/* 速度模式状态机输入（SpeedMode.c 的 Motor_Mdt_startbrakeFunc 用） */
typedef enum eMstart
{
    motor_start = 0,    // 启动/加速：md0 -> md1
    motor_brake,        // 减速/制动：md1/md2 -> md3，md4 -> md5
    motor_invert        // 反转：md0 直接 md1 并置 add
} Mstart_type;

//-----------------------------------------------------------------------------------------------------
typedef enum eMt
{
    md0 = 0, //stop
    md1,     //a++
    md2,     //a=c     //5段梯形法 无d2均速段
    md3,     //a--     //7段 梯形法
    md4,     //a = 0
    md5,     //a--
    md6,     //a=-c
    md7,     //a++
} Mtime_type;

////S 结构体
//浮点结构体
typedef struct tMotorf
{
    u16 funcTime;
    u16 maxTime;            //test fmaxtime

    M_type       status;    //电机当前状态
    Mtime_type   mdt;       //时间段

    //Flag-------------------------------------------------
    u16 MotorType;         //二相或是三相步进电机 类型
    u16 RstFlag;           //电机复位标志 BIT0-BIT4
    u16 StopFlag;          //位置未到 电机也可以停止 并反转
    u16 StartFlag;         //启动标志  停止 = 0
    u16 WillBackFlag;      //欲反向  ACC不能突变 速度为0 才能反相
    u16 insufficient;      // insuff 不够减速 需要马上减速 a--
    u16 EncoderFlag;       //是否打开 ENCODER
    u16 EnPosMode;         //位置模式
    u16 LostStepFlag;      //是否丢步 丢步后必须 重置后才能被控制 不然乱撞
    u16 TestNum;           //测试状态NO.

    u32 iStopTime;     //停止时衰减电流时间
    s32 it;
    s32 SinAddVm;          //addMax 增加的最大细分  速度分辨率
    s32 angleSinAdd;       //决定速度的参数
    s32 lastSinAdd;        //上一次的参数
    s32 posstep;
    s32 incAdd;

    u32 dir;            //用户指定电机方向 0 stop  1 CW 2 CCW
    u32 currDir;        //当前电机运行方向
    s32 Pointer;        //数据指针
    s32 currPos;        //current  0-1280000
    s32 userPos;        //目标位置 0-1280000
    s32 microStep;         //微步数
    s32 PosBrake;          //刹车位置
    s32 dynaPosGap;        //dynamic 动态位置差
    s32 userPosGap;        //+ 离目标位置差 只有正
    s32 targetPosGap;      //+ - 目标位置差
    s32 lastPosGap;        //上一次目标位置差
    s32 incPosGap;         //变化的目标位置差
    s32 lastUserPos;       //上一次目标位置
    s32 incUserPos;        //目标位置  正在 ++ OR --
    s32 currPosVzero;      //速度为0 时的 电机的启动位置

    s32 incEncoder;        //和上一次的差值
    s32 Encoder;           //编码器位置
    s32 lastEncoder;       //上一次的
    s32 LostPosGap;        //丢步多少
    s32 limtPosFlag;       //极限标志
    u32 iEncoderStop;      //编码器停止计数
    u32 EncoderStop;       //encoder stop
    u32 iEncoderTime;      //检测次数
    s32 Journey;           //电机行程 单位:步 step
    u32 iHallTime;         //HALL 次数
    u32 Fault;             //fault 故障记录
    
    u32 iOverCurr;         //过流次数
    
    DataTypeMf OverCurrThreshold;   //过流阀值
    DataTypeMf OverCurr;            //过流时的值
    DataTypeMf tempMos;             //MOS温度
    
    DataTypeMf tao;          //转矩 静力矩

    DataTypeMf currPosf;             //位置 rad
    DataTypeMf targetPosf;           //rad
    DataTypeMf PosfGap;              //

    //s32 ia;        //加速度计数
    DataTypeMf Jerk1In;  //控制 输入参数冲击力  加加速度 加速度的变化率  J = da/dt
    DataTypeMf Jerk2In;
    DataTypeMf JerkOut;     //输出显示
    DataTypeMf JerkOutTrue; //实测输出显示
    DataTypeMf Jerk1Max;    //冲击力1段的最大值
    DataTypeMf Jerk2Max;    //冲击力2段的最大值
    
    //DataTypeMf c;         //+- 正和负
    DataTypeMf cc;          //+  正 赋值给C
    DataTypeMf a;          //加速度 + -  a = +Acc  -Acc
    DataTypeMf Acc;        //加速度 +   acc = dv/dt
    DataTypeMf AccTrue;
    DataTypeMf maxAcc;
    DataTypeMf maxAccHard;      //acceleration hard limit [rad/s^2], set by InitAllMotorfFunc
    DataTypeMf TimerValS;       //timer period [s] carried from MotorIn_type (TimerVal is a macro)

    DataTypeMf v;                 //currV 当前速度
    DataTypeMf v0;
    DataTypeMf v1;
    DataTypeMf v2;
    DataTypeMf v3;
    DataTypeMf Vmin;
    DataTypeMf Vmax;
    DataTypeMf Vtrue;    //真实速度 RPM
    DataTypeMf Vtarget;  //目标最大速度  rad/s    x/2Pi=rpm
    DataTypeMf VSetTarget;  //设置的速度
    //s32 VStart;   //启动速度  每次可能启动速度不同
    //s32 VBrake;   //制动速度  每次可能不同
    DataTypeMf  Vlast;    //上次的速度

    /* ---- 速度模式（SpeedMode.c / 2026-12 新增）----
       Vcurr/Accel 每拍由 MotorfLegacy_TimerTick 从 v / a 回填，供速度状态机比较；
       s32V* 是 ×100 定点化的中间量（便于 FreeMASTER 看）；
       EncoderSpeedRpm/EncoderRpmAbs 仅在 EncoderFlag=1 时由 EncoderSpeedFunc 更新。 */
    DataTypeMf Vcurr;          // 当前速度 rad/s
    DataTypeMf Accel;          // 当前加速度 rad/s^2
    s32  s32Vtarget;           // Vtarget × 100
    s32  s32Vcurr;             // Vcurr × 100（ccw 时为负）
    s32  s32Vgap;              // s32Vtarget - s32Vcurr
    s32  s32lastVtarget;       // 上一拍 s32Vtarget
    s16  EncoderSpeedRpm;      // 编码器测速 RPM（带符号）
    s16  EncoderRpmAbs;        // 编码器测速绝对值

    DataTypeMf t;
    DataTypeMf t1;           //a++
    DataTypeMf t2;           //a
    DataTypeMf t3;           //a--
    DataTypeMf t4;           //a=0
    DataTypeMf t5;           //a--
    DataTypeMf t6;           //a
    DataTypeMf t7;           //a++

    DataTypeMf ft;          //浮点计数
    
    s32 LeadAngle;   //超前角
    DataTypeMf ia;
    DataTypeMf ib;
    DataTypeMf id;
    DataTypeMf iq;
    DataTypeMf is;
    
    DataTypeMf ud;
    DataTypeMf uq;
    DataTypeMf us;
    
    DataTypeMf  Valfa;
    DataTypeMf  Vbeta;
    
    //DataTypeMf timeStart;     //启动时间
    //s32 timeBrake;     //制动时间
    //s32 tMaxAdd;
    //s32 step;
    s32 steplast;
    s32 stepmax;
    s32 stepadd;   //BasciMotorDriver
    s32 stepdec;

    u16 sina;
    u16 sinb;
    u16 sinc;

    u16 taoPercent;   //力矩 / 电流的 百分比 100%

    //-----------------------------------------------------
    u16  ControlData;        //电机位置控制
    u16  VMaxControl;     //电机最大速度控制
    u32 pwmmax;          //PWM


    /* Vtrue 显示符号：1=按电机电气方向(cw+/ccw-)，-1=取反。
       应用层按电机安装方向设置（PPM 模式 = PPM_DIR_Mx），
       让左右轮 Vtrue 的符号都跟「整车前进/后退」一致；0 按 1 处理。 */
    DataTypeMf VtrueSign;

} Motorf_type;

extern Motorf_type *pMf;

typedef struct tMotorIt
{
    DataTypeMf ta;  //md1 t
    DataTypeMf tb;  //md2
    DataTypeMf tc;  //md3
    DataTypeMf t1;
    DataTypeMf t2;
    DataTypeMf t3;

    DataTypeMf A0;
    //DataTypeMf A2;  //Amax
    DataTypeMf V0;
    DataTypeMf V2;
    DataTypeMf V3;
    DataTypeMf J1;  //Jerk1
    DataTypeMf J2;  //-J2
    DataTypeMf pos;
    DataTypeMf Amax; //md2

} MotorIt_type;  //iteration


typedef struct tMotorPid
{
    //DataTypeMf  out;
    DataTypeMf  target; 
    
    DataTypeMf  kp;
    DataTypeMf  ki;
    DataTypeMf  kd;
    
    DataTypeMf  lastErr;
    DataTypeMf  prevErr;
    DataTypeMf  sumErr;
    
} Pid_type;

//extern Pid_type MotorPid;

//fast sin
////////////////////////////////////////////////////////////////////////////////
#define CV_PI        3.14159265359f
#define halfPi       ((float)(CV_PI*0.5))

#define C_Pi1p3       (CV_PI/3)
#define C_Pi2p3       (CV_PI*2/3)
#define C_Pi4p3       (CV_PI*4/3)
#define C_Pi5p3       (CV_PI*5/3)
#define C_1Pi         (CV_PI)
#define C_2Pi         (CV_PI*2)

#define Pi           ((float)CV_PI)
// 注意 最多只能处理0-Pi 再大不行
#define f_f1         (4.0f/Pi)
#define f_f2         (-4.0f/(Pi*Pi))
#define f_p          (0.225f)
#define f_y          ((f_f1*(radx)) + (f_f2*(radx)*(radx)))  // rad 0-Pi 不能为负
//p y^2 - p y + y
#define _sin(radx)    (f_p *((f_f1*(radx)) + (f_f2*(radx)*(radx)))*((f_f1*(radx)) + (f_f2*(radx)*(radx)))- f_p *((f_f1*(radx)) + (f_f2*(radx)*(radx))) + ((f_f1*(radx)) + (f_f2*(radx)*(radx))))

//#define _cos(x) _sin(halfPi - (x))
////////////////////////////////////////////////////////////////////////////////////
#define FloatOffsetVal            ((DataTypeMf)0.000001)




//a = A-B set为误差    判断浮点A == B
#define EQfloat(a,set)         (((a)>-(set) && (a)<(set)) ? 1:0)

#define  C_VminVal    VsinaddToRads(MinSinAddVal)
#define  C_VmaxVal    VsinaddToRads(MaxSinAddVal)

//----------------------------------------------------------------------------------------


extern const u16 Sin2PiData[];                                //180度的正弦数据
extern s32 BackOffsetPos[MaxNumMotorVal];                     //电机初始偏移量

//void MotorfDriverInTimerFunc(void);                           //定时器执行
//void InitAllMotorfFunc(u16 num, MotorIn_type *pSetin)                             //电机参数初始化
//u16 ResetMotorFunc(void);                                     //电机复位函数  返回0 则复位完成
//void MotorPwnDutyCycle(u16 num, TimeA_type *pPwm);            //PWM OUT PUT
//u16 MotorfOpControlFunc(u16 num, s32 pos, u8 vtarget);       //细分控制函数
//u16 MotorfAppControlFunc(u16 num, u16 dmxdata, u16 vtarget);  //应用层位置控制

//void ShowMotorParaFunc(void);    //调试打印函数

#endif




