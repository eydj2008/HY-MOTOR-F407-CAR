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

/* ---- 车速 ----------------------------------------------------------------
   PPM 模式下的最高轮速，直接写入库的 VSetTarget（不走 set.Vtarget，
   免得连带改掉 TestMotorFucn 的测试斜坡）。
   270 RPM 实测满速丢步（4 节锂电满电 16.8V / 标称 14.8V），已在矩频拐点外，
   之后依次调到 180 / 150 / 130，再回到 180。2026-12-20 试车 200 RPM 未丢步。
   再往上提之前先确认同电压下满杆不丢步。 */
#define PPM_MAX_RPM              200.0f

/* ---- 加速度 / 加加速度（PPM 专用）----------------------------------------
   默认值与 motor.h 里的共享 profile 一致（300 RPM/s、1000 RPM/s²），
   这两个可以单独调 PPM 这条路径而不影响 TestMotorFucn 和 V2 库。
   遇到起步丢步、齿轮打滑、车身点头，优先降 PPM_ACC_RPMS（比如 200）；
   觉得起步/停车太"软"，可以适当加大，但同时要看刹车距离够不够 LEAD。
   2026-11-12 用户把 JERK 从 1000 降到 500（起停更柔和）。
   2026-12-20 试车调到 1800（起步响应更快）。 */
#define PPM_ACC_RPMS             300.0f       /* rad/s² = 300*2π/60 = 31.4 */
#define PPM_JERK_RPMS2           1800.0f      /* rad/s³ = 1800*2π/60 = 188.5 */

/* 满杆轮速（微步/秒）。2026-11-12 起位置目标改成直接跟住 currPos+LEAD，
   不再靠它累加，所以这个宏已不参与控制，仅作为"电机能力上限"的记录保留：
   库标尺 1 转 = 60 万微步，130 RPM = 2.17 转/s = 1.3e6 微步/s。 */
#define PPM_MAX_USTEP_PER_S      8000000L

/* 引导距离（微步）：目标位置始终领先当前位置这么多。
   必须大于该速度下的刹车距离，否则库会一直判"该减速了"→ 低速爬行/一顿一顿。
   刹车距离 ≈ v²/(2a)：130 RPM 时 v=1.3e6 微步/s、a=3e6 微步/s²，
   算得约 2.8e5 微步（0.47 转），取 3e6 留 10 倍以上余量。
   松杆时目标会立刻拉回当前位置，所以 LEAD 大不会造成滑行。 */
#define PPM_LEAD                 3000000L

/* 低速限流：I = MIN + (MAX-MIN) * (v/VREF)^2，停机时给独立保持电流。
   VREF 取满速时 angleSinAdd 的量级。sinadd = v/2π × 60万微步 × timermsVal，
   节拍 100us 时系数是 9.55，150 RPM(15.7rad/s) 约 150。
   最高速或节拍一改这里必须跟着改，否则电流曲线整段跑偏
   （VREF 偏大 → 同转速电流偏小，会觉得没劲）。

   2026-11-12 用户要求「电流加大一倍」（原来 MIN20/MAX50/HOLD45）：
   算下来满速相电流翻倍。注意 42 步进额定一般 1.5~2A，100% 已到顶：
   发热会明显上升，且磁路饱和后高速反而更容易丢步 —— 若加了电流仍丢步，
   说明是电压/转速问题而不是电流不足，应把 TAO_MAX 退回 70~80。
   2026-12-20：低速运行电流被平方曲线压到 20~30%，比静止保持电流 HOLD(45) 还小
   （车在"走"的时候比"停着"还没劲），转向内侧轮/低速原地转直接堵转。
   PPM_UpdateCurrent 里加了地板：运行电流不低于 PPM_TAO_HOLD。 */
#define PPM_TAO_MIN              20
#define PPM_TAO_MAX              50
#define PPM_TAO_HOLD             45
#define PPM_TAO_VREF             110          /* angleSinAdd 归一化基准（100us 节拍下 110RPM≈110） */
#define PPM_TAO_SMOOTH           4            /* 一阶平滑分母，越大越缓 */

/* 电机安装方向：左右电机背对背，前进时一台正转一台反转。
   这两个符号整体取反 = 前进/后退互换，**同时转向也会跟着反过来**
   （"左轮外侧"的物理含义随行进方向变了），所以一处改动解决两件事。
   2026-11-12 实测：原来 (+1,-1) 时前后和左右都是反的，整体改到 (-1,+1)。 */
#define PPM_DIR_M1               (-1)         /* 左电机 */
#define PPM_DIR_M2               (+1)         /* 右电机（背对背，与 M1 相反） */

/* 控制方式（2026-12 新增速度模式）：
   1 = 速度模式：库内 SpeedMode（EnPosMode=0），PPM 直接给左右轮目标速度 rad/s，
       不看位置目标；前进/后退=速度符号，转向=左右速度差（混控逻辑不变）。
   0 = 旧的绝对位置模式（Vtarget + 位置目标跟随 LEAD）。 */
#define PPM_VELOCITY_CTRL         1

/* 单轮指令死区/滞环（单位同杆量 1000=100%）：抑制打舵时内侧轮指令在 0 附近
   抖动/反复过零造成的"跑一下停一下"。停机门限对应约 2.75RPM，起步门限约 5.5RPM
   （略大于 MinSinAddVal 的 5RPM 最小刻度）；从 0 起步或反向需要更大指令，
   运行中只要大于停机门限就继续。 */
#define PPM_WHEEL_STOP_CMD        25
#define PPM_WHEEL_START_CMD       50

/* 转向混控方式：
   1 = 原地打舵一正一反，行驶中只加速外侧（不减速）—— 当前使用
   0 = 全程传统对称差速（外侧加速、内侧减速，打舵必然减速） */
#define PPM_STEER_ONLY_BOOST     1

/* 转向差速增益（百分比）：外侧轮叠加量 = |st| * GAIN / 100。
   「只加速外侧」时差速量只有传统对称差速（l=th+st, r=th-st）的一半，
   2026-12-20 试车反馈转向不够转/反应慢 → 默认放大到 150（差速量 1.5 倍），
   调到 200 则与对称差速的差速量等价（内侧仍不减速，直到外侧顶满）。
   嫌转向太贼就往下调回 100。 */
#define PPM_STEER_GAIN           150

/* 原地/行驶的过渡油门：|油门| < 该值时内侧轮按比例让到反方向（形成一正一反
   的原地转），超过该值则完全不让、只加速外侧。
   200 = 20% 油门。取小一点：原地转向更灵敏、行驶中打舵时内侧轮不再反向
   （反向要经历 willInvert 减速到 0 再重启，约 0.3s，就是"转向反应慢"）；
   取大一点：小油门时更容易保持一正一反原地转。2026-12-20 从 200 降到 100。 */
#define PPM_PIVOT_RAMP           100

/* 停稳多少 ms 后把整段行程位置归零（重新开一段循环）。
   太小学刚停车就跳基准，可能和刹车尾段打架；太大则失去了"每次停车都从
   干净状态起步"的意义。300ms 足够库真正停下来（status==stop）。 */
#define PPM_IDLE_RESET_MS        300

/* 绝对位置的虚拟行程：连续旋转不需要真实行程，把 Journey 放大到 200000，
   坐标范围 = MicroStepVal(2000)*200000 = 4e8 微步。
   270 RPM 下从窗口边界跑到边界约 74 秒，正常试车触发不到回绕（仅作安全网）。
   注意不能无限放大：坐标是 s32，且库内部用 float 换算，2e8 量级精度仍有
   十几微步，再往上放大会开始丢精度。 */
#define PPM_VIRT_JOURNEY         200000L

/* 回绕窗口：LO/HI 是 MicroStepVal(2000) 的整数倍，平移时正弦相位不变。
   SPAN=2e8 是 2000 的整数倍（100000），相位不出错。 */
#define PPM_POS_WRAP_LO          100000000L
#define PPM_POS_WRAP_HI          300000000L
#define PPM_POS_WRAP_SPAN        200000000L
#define PPM_POS_START            200000000L   /* 上电基准，两侧各留 1e8 */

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
extern volatile float g_ppmVtrue0;   /* M1 的 Vtrue（RPM，正=cw 负=ccw；停机应=0） */
extern volatile u16   g_ppmTrace[512];   /* 调试波形：M1 Vtrue×10（s16，带符号），每 2ms 一点（512 点=1.024s） */
extern volatile u16   g_ppmTraceIdx;

/* 位置回绕次数（窗口 2e8 微步，满速约 74 秒一次，正常试车应恒为 0）。
   若"跑一会儿不受控"时它在涨，说明回绕还没处理干净。 */
extern volatile u16   g_ppmWrap0;
extern volatile u16   g_ppmWrap1;

/* 调试直驱：非 0 时无视遥控器，用该值(-1000..+1000)当油门、转向固定 0。
   仅用于台架自检，正常使用保持 0。 */
extern volatile s32   g_ppmTestCmd;

/* 由 MOTORF_Core 库提供（绝对位置，1 微步分辨率） */
extern u16 MotorfControlFunc(u16 num, s32 posStep);
/* 速度模式：给目标速度 rad/s（正=cw，负=ccw）。内部把 EnPosMode 清 0 切到速度模式 */
extern u16 MotorfSpeedControlFunc(u16 num, float vtarget);

#endif
