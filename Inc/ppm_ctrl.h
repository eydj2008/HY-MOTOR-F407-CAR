#ifndef __PPM_CTRL_H_
#define __PPM_CTRL_H_

#include "main.h"

/* ============================================================================
 * DDF350 (X10FG 接收机) PPM 输入 + 双 42 步进差速转向
 *
 * 硬件：PPM1 -> PC2、PPM2 -> PC3（用户改线，复用原编码器 M2A/M2B 脚）
 *       两路都是独立舵机 PWM：高电平 1000~2000us，占空比形式编码。
 *       2026-11-11 示波器实测（5ms/div，2V/div）：每根线一个帧周期只有 1 个脉冲，
 *       高电平约 1.6ms、帧周期约 14.5ms（≈69Hz）、幅度 ≈3.3V，帧内没有密集多脉冲，
 *       因此是「单通道 PWM」，不是多通道汇总 PPM 帧 —— 直接测高电平即可取到通道值。
 *       帧周期只影响更新率，不影响解码方式；PPM_TIMEOUT_MS 用 100ms 绰绰有余。
 *       注意 PC2/PC3 在 gpio.c 里原本配成编码器 EXTI 上升沿，
 *       PPM_Init() 会重新配置成双边沿+上拉；HAL_GPIO_EXTI_Callback()
 *       里的 PPM 分支在编码器 switch 之前 return，二者不会互相干扰。
 * 时基：TIM8 (PSC=167 @168MHz -> 1MHz, 1us/tick, ARR=0xffff 自由运行)
 * 算法：仍用现有 MOTORF 库，走 MotorfControlFunc() 绝对位置模式，
 *       摇杆 = 轮速，目标位置按速度积分并在有界窗口内整体回绕。
 * ==========================================================================*/

/* 0 = 沿用 TestMotorFucn 测试斜坡；1 = 由 PPM 接管 */
#ifndef PPM_CTRL_ENABLE
#define PPM_CTRL_ENABLE          1
#endif

/* 通道映射：默认 PPM1=油门(CH2)，PPM2=转向(CH1)。若实际相反，对调下面两个宏 */
#define PPM_TH_PIN               GPIO_PIN_2   /* PPM1 -> PC2 (原 M2A) */
#define PPM_ST_PIN               GPIO_PIN_3   /* PPM2 -> PC3 (原 M2B) */
#define PPM_GPIO_PORT            GPIOC

#define PPM_US_MIN               1000
#define PPM_US_MID               1500
#define PPM_US_MAX               2000
#define PPM_US_MARGIN            300          /* 有效脉宽 700..2300us */
#define PPM_DEADBAND_US          25           /* 中位死区，防抖 */
#define PPM_TIMEOUT_MS           100          /* 丢信号 >100ms -> 停车 */

/* 满杆轮速（微步/秒）。这里只表示「目标位置的推进速率上限」，
   必须比电机实际最高速大，否则引导距离涨不满。实际车速由 Vtarget 决定。 */
#define PPM_MAX_USTEP_PER_S      2000000L

/* 引导距离（微步）：目标位置始终领先当前位置这么多。
   必须大于该速度下的刹车距离，否则库会一直判"该减速了"→ 低速爬行/一顿一顿；
   满速刹车距离约 17 万微步（v=1e6 微步/s，a=3e6 微步/s²），取 60 万留足余量。 */
#define PPM_LEAD                 600000L

/* 低速限流：I = MIN + (MAX-MIN) * (v/VREF)^2，停机时给独立保持电流 */
#define PPM_TAO_MIN              20
#define PPM_TAO_MAX              50
#define PPM_TAO_HOLD             45
#define PPM_TAO_VREF             300          /* angleSinAdd 归一化基准 */
#define PPM_TAO_SMOOTH           4            /* 一阶平滑分母，越大越缓 */

/* 电机安装方向：左右电机背对背，前进时一台正转一台反转。
   这里定义「前进」时每台电机相对轮速指令的符号，实测反了就把 +1/-1 对调。 */
#define PPM_DIR_M1               (+1)         /* 左电机 */
#define PPM_DIR_M2               (-1)         /* 右电机（背对背，取反） */

/* 绝对位置的虚拟行程：连续旋转不需要真实行程，把 Journey 放大到 100000，
   坐标范围 = MicroStepVal(2000)*100000 = 2e8 微步。
   跑满速约 200 秒才会碰到一次边界，正常使用根本触发不到回绕（仅作安全网）。 */
#define PPM_VIRT_JOURNEY         100000L

/* 回绕窗口：LO/HI 是 MicroStepVal 的整数倍，平移时正弦相位不变 */
#define PPM_POS_WRAP_LO          50000000L
#define PPM_POS_WRAP_HI          150000000L
#define PPM_POS_WRAP_SPAN        100000000L
#define PPM_POS_START            100000000L   /* 上电基准，两侧各留 1e8 余量 */

void PPM_Init(void);
void PPM_OnEdge(uint16_t pin);
void PPM_CtrlTask1ms(void);
u16  PPM_GetRawUs(u8 ch);
u8   PPM_IsLinked(void);

/* ---- FreeMASTER 观察量（全局 volatile，FMSTR_USE_TSA=0 时靠 ELF 符号表访问）
   百分比量都是 -100.0 .. +100.0，方便直接在变量表/示波器里看。 ---- */
extern volatile float g_ppmThPct;    /* PPM1 油门 % */
extern volatile float g_ppmStPct;    /* PPM2 转向 % */
extern volatile float g_ppmLpct;     /* 左轮输出 % */
extern volatile float g_ppmRpct;     /* 右轮输出 % */
extern volatile float g_ppmTaoL;     /* 左轮电流 % */
extern volatile float g_ppmTaoR;     /* 右轮电流 % */
extern volatile u16   g_ppmUs1;      /* PPM1 原始脉宽 us */
extern volatile u16   g_ppmUs2;      /* PPM2 原始脉宽 us */
extern volatile u16   g_ppmPer1;     /* PPM1 上升沿间隔 us（应约等于帧周期） */
extern volatile u16   g_ppmPer2;     /* PPM2 上升沿间隔 us */
extern volatile u8    g_ppmLink;     /* 1=信号正常 0=失控保护 */

/* ---- 中断不进时的自检量 ----
   g_ppmCfg   应为 0x03FF（EXTI IMR/RTSR/FTSR + NVIC + SYSCFG 全部就位）
   g_ppmDuty  轮询法占空比（千分比），15ms 帧下正常约 110；恒 0/1000 = 引脚无信号
   g_ppmEdges 中断里统计的边沿累计数，应持续增长 */
extern volatile u16   g_ppmCfg;
extern volatile u16   g_ppmDuty1;
extern volatile u16   g_ppmDuty2;
extern volatile u32   g_ppmEdges1;
extern volatile u32   g_ppmEdges2;

/* ---- 位置环自检：status / currPos / Journey / Vtarget ----
   status: 0=stop 1=add 2=dec ...（沿用库内枚举），电机不动时先看它是否停在 stop
   currPos 应随轮速持续变化；Journey=0 会让 MotorfControlFunc 直接返回 */
extern volatile u16   g_ppmStat0;
extern volatile u16   g_ppmStat1;
extern volatile s32   g_ppmCur0;
extern volatile s32   g_ppmCur1;
extern volatile s32   g_ppmJny0;
extern volatile float g_ppmVtg0;

/* 位置回绕次数（窗口 1e8 微步，满速约 200 秒一次，正常试车应恒为 0）。
   若"跑一会儿不受控"时它在涨，说明回绕还没处理干净。 */
extern volatile u16   g_ppmWrap0;
extern volatile u16   g_ppmWrap1;

/* 调试直驱：非 0 时无视遥控器，用该值(-1000..+1000)当油门、转向固定 0。
   仅用于台架自检，正常使用保持 0。 */
extern volatile s32   g_ppmTestCmd;

/* 由 MOTORF_Core 库提供（绝对位置，1 微步分辨率） */
extern u16 MotorfControlFunc(u16 num, s32 posStep);

#endif
