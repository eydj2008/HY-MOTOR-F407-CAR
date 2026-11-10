
#ifndef __MOTOR3_H_
#define __MOTOR3_H_

#include "motor.h"
#include "motorf.h"

#define  DataTypeMf   float

//电机初始化参数
typedef struct tMotorIn   //init
{
    DataTypeMf HTorque;               //Motor Static Torque   N.M
    DataTypeMf Inertia;               //转动惯量
    DataTypeMf MaxAcc;                //MaxAcc =   HTorque/Inertia;   rad/s^2
    DataTypeMf Vtarget;               //目标最大速度  rad/s
    DataTypeMf RunMaxTime;            //每阶段运行最大时间
    DataTypeMf Jerk1;                 //第一段加加速度
    DataTypeMf Jerk2;                 //第二段加加速度
    DataTypeMf Current;               //运行时电机电流大小
    DataTypeMf StaticCurrent;         //Holding Torque /StaticCurrent
    DataTypeMf OverCurrThreshold;     //过流阀值
    s32        Journey;               //电机行程 单位:步 step
    u16        EncoderFlag;           //设置编码器功能 开关
    u16        MotorType;             //二相或是三相电机
    u16        EnPosMode;             //位置模式
    u16        Tao;                   //电机转矩控制
    DataTypeMf TimerValS;             //定时器周期 单位:秒 (TimerVal 是产品宏, 不能同名)
    //-----------------------------------------------------

} MotorIn_type;

extern MotorIn_type   MotorIn[MaxNumMotorVal];

//电机初始化参数
typedef struct tMotorOut   //out
{
    M_type       status;    //电机当前状态
    Mtime_type   mdt;       //时间段

    u32 iStopTime;          //停止时衰减电流时间
    s32 it;	                //时间累加值 1ms/times ++
    //Flag-------------------------------------------------
    u16 RstFlag;           //电机复位标志 BIT0-BIT4
    u16 StopFlag;          //位置未到 电机也可以停止 并反转
    u16 WillBackFlag;      //欲反向  ACC不能突变 速度为0 才能反相
    u16 EncoderFlag;       //是否打开 ENCODER
    u16 LostStepFlag;      //是否丢步 丢步后必须 重置后才能被控制 不然乱撞

    s32 currDir;           //当前电机运行方向
    s32 Journey;           //电机行程 单位:步 step
    s32 currPos;           //current  0-1280000
    s32 userPos;           //目标位置 0-1280000
    s32 Encoder;           //编码器位置
    //-----------------------------------------------------
    DataTypeMf JerkOut;  //输出显示
    DataTypeMf Vtrue;    //真实速度 RPM
    DataTypeMf Vtarget;  //目标最大速度  rad/s

} MotorOut_type;

extern MotorOut_type   MotorOut[MaxNumMotorVal];



extern s32 BackOffsetPos[MaxNumMotorVal];                     //电机初始偏移量

extern void MotorfDriverInTimerFunc(void);                           //定时器执行
extern void InitAllMotorfFunc(u16 num, MotorIn_type *pSetin);        //电机参数初始化
extern u16 ResetMotorFunc(void);                                     //电机复位函数  返回0 则复位完成
extern void MotorPwnDutyCycle(u16 num, TimeA_type *pPwm);            //PWM OUT PUT
extern u16 MotorfOpControlFunc(u16 num, s32 pos, u8 vtarget);       //细分控制函数
extern u16 MotorfAppControlFunc(u16 num, u16 dmxdata, u16 vtarget);  //应用层位置控制

extern u16 GetMotorParaFunc(u16 num, MotorOut_type *pOut);           //获得电机参数
extern u16 CheckAllMotorStopFunc(void);                              //检测电机停止函数
extern void MotorEncoderIoFunc(u16 num, u16 *pData);

extern void MotorInitFunc(void);
extern void MotorEncoder2Func(u16 num);
extern void TestMotorFucn(void);
extern void MotorfLegacy_TimerTick(void);   /* MOTORF 核心库：就地续算本体 */
extern void MotorfResetAxisState(u16 num);       /* 菜单退出时复位库内静态状态 */

/* ---- 控制源切换：默认 TestMotorFucn 统一驱动两轴，进菜单后单独控制某一轴 ---- */
#define  MOTOR_CTRL_TEST        0u      /* TestMotorFucn 统一下发（默认） */
#define  MOTOR_CTRL_PAN         1u      /* 菜单 PanFunc 单独控制 0 轴 */
#define  MOTOR_CTRL_TILT        2u      /* 菜单 TiltFunc 单独控制 1 轴 */
#define  MOTOR_MANUAL_STEP      1000    /* 菜单每按一次键的目标增量（ControlData 计数） */

extern volatile u8 MotorCtrlSource;                  /* 当前控制源 */
extern void MotorSetCtrlSource(u8 src);              /* 切换控制源 */
extern void MotorClearMotionState(u8 num);           /* 退出菜单时清状态机（不动位置） */
extern void MotorManualSet(u8 num, u16 controlData); /* 手动设定某轴目标(0..65535，会立即规划) */
extern u8   MotorGetManualPos(u8 num);               /* 取当前目标(0..255)，进菜单时对齐用 */

/* ---- 目标位置两种语义 ----
 * 比例：0..65535 表示"把行程等分成 65536 份"的相对位置（DMX / 菜单 / 测试用）
 *       量化误差 = MicroStepVal*Journey/65535 ≈ 183 微步（本机）
 * 绝对：直接给微步数，1 微步分辨率，用于精确定位
 */
#define  MOTOR_POS_RATIO        0u
#define  MOTOR_POS_ABS          1u

extern volatile u8  MotorPosMode[MaxNumMotorVal];   /* 当前语义：RATIO / ABS */
extern volatile s32 MotorAbsPos[MaxNumMotorVal];    /* ABS 模式下的目标（微步） */

/* 比例位置：内部转调 MotorfAppControlFunc(num, ratio=0..65535, vtarget=0..300) */
extern void MotorSetPosRatio(u16 num, u16 ratio, u16 vtarget);
extern void MotorSetPosAbs  (u16 num, s32 posStep); /* 绝对位置：微步 */
extern s32  MotorGetPosAbs  (u16 num);              /* 读当前绝对目标（微步） */

#endif

