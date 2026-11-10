/* =============================================================================
 * motorf_algo_if.c -- 速度算法层适配（MOTORF 就地续算 <-> Motorf_V2 规划器）
 * -----------------------------------------------------------------------------
 * 切换开关: Src/Motorf/motor.h 的 MOTOR_ALGO_SEL
 *
 *   MOTOR_ALGO_MOTORF (=1, 默认)
 *       本文件全部为空实现；速度曲线仍由 Motorf3.c 的
 *       MotorStartBrakeFunc()/DriverSpeedCurvesFunc() 就地续算，
 *       刹车距离数学来自 MOTORF_Algo_CM4F 库。
 *
 *   MOTOR_ALGO_V2 (=2)
 *       本文件用 V2Motor_CM4F 库接管"速度指令"：
 *       目标(微步) -> rev -> Motor_SetTarget() -> Jerk7 规划器 -> v_cmd
 *       -> 反算 angleSinAdd，交给原有的变细分 PWM 层 MotorPwmOutFunc()。
 *       ★ 新增路径，需上机验证后再作为量产选择；默认不启用。
 *
 * 单位约定: V2 库内部为 rev / rev·s^-1 / rev·s^-2 / rev·s^-3，
 *           本文件负责与 MOTORF 的 微步 / rad·s^-1 体系换算（只在此处换算一次）。
 * =============================================================================
 */
#include "main.h"
#include "motorf.h"
#include "motorf_algo_if.h"

/* =============================================================================
 * MOTORF_Core 库的调试导出量
 * -----------------------------------------------------------------------------
 * 库内 Motorf3.c::MotorStartBrakeFunc() 以
 *     extern DataTypeMf MotorfDbg[8];
 * 写入刹车距离相关的中间量。PC 仿真由 sim/motorf_adapter.c 提供定义，
 * MCU 工程必须在此提供，否则链接报 L6218E(Keil) / Li005(IAR):
 *     Undefined symbol MotorfDbg (referred from Motorf3.o)
 *   [0] s32PosBrake  [1] userPosGap  [2] s32PosBrakeOffset  [3] SinAddVm
 * 库只写不读，供调试器 / FreeMASTER 观察，不参与控制逻辑。
 * 必须放在所有 #if (MOTOR_ALGO_SEL ...) 之外，保证两种算法配置下都有定义。
 * =============================================================================
 */
DataTypeMf MotorfDbg[8] = { 0 };

/* 由 MOTORF_Core / V2Motor 库提供 */
void MotorPwmOutFunc(u16 num);
void MotorfLegacy_TimerTick(void);

/* =============================================================================
 * 时基入口（tim.c 的 TIM1 回调调用它）—— 算法切换点
 * -----------------------------------------------------------------------------
 * MOTORF_Algo / MOTORF_Core 库内部不再包含 MOTOR_ALGO_SEL 分支（宏会被编死），
 * 因此把"选哪套算法"放在应用侧这里，改 motor.h 的宏即可切换。
 * =============================================================================
 */
void MotorfDriverInTimerFunc(void)
{
#if (MOTOR_ALGO_SEL == MOTOR_ALGO_V2)
    u16 num;

    MotorfAlgo_Step();                  /* 投目标 + 推进 V2 规划器（每 tick 一次） */

    for (num = 0; num < MaxNumMotorVal; num++)
    {
        MotorfAlgo_Apply(num);          /* v_cmd -> angleSinAdd / currDir / status */
        MotorPwmOutFunc(num);           /* 变细分 PWM 输出（原样复用） */
    }
#else
    MotorfLegacy_TimerTick();           /* MOTORF 核心库：原地续算 + PWM 输出 */
#endif
}

#if (MOTOR_ALGO_SEL == MOTOR_ALGO_V2)

#include "motor_control.h"

/* 目标语义（比例/绝对）由 Motor3Config.c 维护，这里只读 */
extern volatile u8  MotorPosMode[MaxNumMotorVal];
extern volatile s32 MotorAbsPos[MaxNumMotorVal];
extern volatile u8  MotorCtrlSource;                 /* 0=TestMotorFucn 统一 / 1=Pan / 2=Tilt */
#ifndef MOTOR_POS_ABS
#define MOTOR_POS_ABS    1u
#endif
#ifndef MOTOR_CTRL_TEST
#define MOTOR_CTRL_TEST  0u
#endif

/* ---- 现场参数（3 相步进电机，1.2°/步，300 整步/转） --------------------
 * 与 MOTORF 对齐：最高 300 RPM，加减速柔和（0.25s 到全速）。
 *   VMAX 300 RPM   -> 5 rev/s = 900 sinadd (< MaxSinAddVal 1800)
 *   AMAX 1200 RPM/s-> 300RPM 用 0.25s 到位
 *   JMAX 6000 RPM/s^2 -> jerk 柔和，恰好略大于 AMAX^2/VMAX(=4800) 出现短匀加速段
 * 调参方向：更跟手 -> 加大 AMAX/JMAX；更柔和 -> 减小。
 */
/* 三个参数统一取自 motor.h 的 MOTOR_PROFILE_*（MOTORF 与 V2 共用一份）。
 * 以后只改 motor.h 里的 RPM 基准值，两套算法同步变化，便于 A/B 对比。 */
#define MOTOR_V2_VMAX_RPM        MOTOR_PROFILE_VMAX_RPM
#define MOTOR_V2_AMAX_RPMS       MOTOR_PROFILE_AMAX_RPMS
#define MOTOR_V2_JMAX_RPMS2      MOTOR_PROFILE_JMAX_RPMS2

/* 4 阶 snap 上限 [RPM/s^3]（仅 SNAP8 用）。
 * 4 阶的加速相是 4 段，相位时长 t1 = sqrt(amax/S)，加速相总时长 = 4*t1：
 *   S = jmax^2/amax = 30000 -> t1 = 0.2s  加速相 0.8s （比 JERK7 慢一倍，感觉迟钝）
 *   S = 120000              -> t1 = 0.1s  加速相 0.4s （与 JERK7 对齐）
 * 调大 = 更跟手；调小 = 更柔和。 */
#define MOTOR_V2_SMAX_RPMS3      120000.0f

/* ---- 项目侧运行参数 ----
 * 库内只给"安全的默认值"，实际取值一律由本文件下发（与 MOTORF 的 InitAllMotorfFunc
 * 用 set.* 配置的思路一致）。改这里不需要重新生成库。 */
#define MOTOR_V2_MODE            MOTOR_MODE_OPEN   /* OPEN=开环只出规划速度 / CLOSED=闭环加 PID */
#define MOTOR_V2_KP              50.0f              /* 位置环 比例 */
#define MOTOR_V2_KI              5.0f               /* 位置环 积分 */
#define MOTOR_V2_KD              0.05f              /* 位置环 微分 */
#define MOTOR_V2_KVFF            1.0f               /* 速度前馈系数(1.0=全量) */
#define MOTOR_V2_KAFF            0.0f               /* 加速度前馈 [s]，取≈执行机构时间常数 */
#define MOTOR_V2_FOLLOW_ERR_REV  10000.0f           /* 跟随误差门限 [rev]，超限置 FOLLOWING 故障 */
#define MOTOR_V2_INPOS_WIN_REV   0.01f              /* 到位窗口 [rev] */
#define MOTOR_V2_INPOS_DELAY_MS  50                 /* 到位保持时间 [ms] */

/* ---- 行程（微步）----
 * 0  = 沿用 Motor3Config.c 里 set.Journey 的值（与 MOTORF 共用一份，推荐）
 * 非0 = 强制覆盖，便于 V2 单独调试
 * 换算：posStep = MicroStepVal(2000) × Journey × ControlData/65535
 *       默认 Journey=300*20=6000 → 全行程 12,000,000 微步 = 20 转 */
#define MOTOR_V2_JOURNEY         0

/* 兜底行程：Journey 为 0 时用它，防止"目标恒为 0、电机不动" */
#define MOTOR_V2_JOURNEY_DEF     (300 * 20)

/* ---- 单位换算（只在边界做一次） ---------------------------------------- */
/* 1 圈对应的微步数 = MicroStepVal * StepPerRoundVal * (2/3) */
#define V2_STEP_PER_REV   ((DataTypeMf)MaxMicroStepVal * (DataTypeMf)StepPerRoundVal * (4.0f / 6.0f))
#define V2_STEP2REV       (1.0f / V2_STEP_PER_REV)
/* sinadd 的真实语义：每个时基周期(300us)推进的微步数
 *   MotorPwmOutFunc 每 tick 执行 Pointer += angleSinAdd
 *   => sinadd = v[rev/s] * V2_STEP_PER_REV[微步/rev] * TimerVal[s]
 * 注意：Algorithm.c 的 VRpsTosinadd 用 timermsVal/1000 做系数（相当于"每 30ms 的
 * 微步数"），与实际每 tick 推进差 100 倍，此处按 PWM 层的真实语义换算。 */
#define V2_SINADD_GAIN    (V2_STEP_PER_REV * (DataTypeMf)TimerVal)     /* = 600000*0.0003 = 180 */
#define V2_SINADD2REV(s)  ((DataTypeMf)(s) / V2_SINADD_GAIN)           /* sinadd -> rev/s */
#define V2_SINADD2RPM(s)  (V2_SINADD2REV(s) * 60.0f)                   /* sinadd -> RPM  */
/* rad/s -> RPM */
#define V2_RAD2RPM        (60.0f / (2.0f * CV_PI))

/* 注：速度/加速度约束见文件上方 "现场参数" 段 */

/* ---- 目标整形：V2 的 SetTarget 是"事件"，不能每 tick 调用 ----
 * 每 tick 调一次会让 Planner_Run 把轨迹时间 t 归零、起点取当前(≈0)速度，
 * 结果速度永远建不起来（电机不转）。这里做两件事：
 *   1) 死区：目标变化 > V2_TARGET_DEADBAND 微步才算有效变化（滤 DMX 抖动）
 *   2) 节流：两次真正重规划之间至少间隔 V2_REPLAN_MIN_TICKS 个时基
 */
#define V2_TARGET_DEADBAND_PCT  2.0f    /* 目标变化超过行程的 2% 才重规划（≈0.4 转） */
#define V2_REPLAN_MIN_TICKS     167u    /* 运动中两次重规划至少 ≈50ms @300µs */

static u8  s_v2_inited = 0;
static u16 s_v2_tick = 0;
static u16 s_v2_rr = 0;                                 /* 分轴错拍轮转索引 */
static s32 s_v2_last[MaxNumMotorVal];                   /* 最近一次收到的目标(微步) */
static u16 s_v2_plan_tick[MaxNumMotorVal];              /* 上次真正重规划的 tick */
static u8  s_v2_pending[MaxNumMotorVal];                /* 有变化待重规划 */

void MotorfAlgo_Init(void)
{
    u16 i;

    if (s_v2_inited)  return;

#if   (MOTOR_V2_FOLLOW_MODE == 1)
    Motor_InitEx(MOTOR_PLANNER_FOLLOW);     /* 速度跟随：误差->速度，加速度限幅（连续跟随最快） */
#elif (MOTOR_V2_STREAM_EN == 1)
    Motor_InitEx(MOTOR_PLANNER_STREAM);     /* 7 相位状态机：每拍重算（同 MOTORF 结构） */
#elif (MOTOR_V2_PLANNER == MOTOR_V2_SNAP8)
    Motor_InitEx(MOTOR_PLANNER_SNAP8);      /* 4 阶 Snap-limited 8/9 段 */
#else
    Motor_InitEx(MOTOR_PLANNER_JERK7);      /* 3 阶 Jerk-limited 7 段 */
#endif
    Motor_SetDt((float)TimerVal);           /* 与 TIM1 时基一致 (300us) */

    for (i = 0; i < MaxNumMotorVal; i++)
    {
        const float vmax_rpm = MOTOR_V2_VMAX_RPM;
        const float amax_rpm = MOTOR_V2_AMAX_RPMS;
        const float jmax_rpm = MOTOR_V2_JMAX_RPMS2;

        /* 行程：默认沿用 Motor3Config.c 的 set.Journey（与 MOTORF 共用一份）；
           需要单独调试时用 MOTOR_V2_JOURNEY 覆盖；为 0 时用兜底值防止电机不动 */
        if (MOTOR_V2_JOURNEY > 0)
            (pMf + i)->Journey = (s32)MOTOR_V2_JOURNEY;
        if ((pMf + i)->Journey <= 0)
            (pMf + i)->Journey = (s32)MOTOR_V2_JOURNEY_DEF;

        Motor_SetEncoderResolution(i, (float)EncoderPerCircleVal);
        Motor_SetMode(i, MOTOR_V2_MODE);    /* 开环/闭环由项目宏决定 */
        /* vmax/amax/jmax 三种规划器通用 */
        Motor_SetProfile(i, vmax_rpm, amax_rpm, jmax_rpm);

        /* 4 阶（SNAP8 或 STREAM_ORDER>=4）需要额外的 snap 上限 */
#if ((MOTOR_V2_STREAM_EN == 1) && (MOTOR_STREAM_ORDER >= 4)) || \
    ((MOTOR_V2_STREAM_EN != 1) && (MOTOR_V2_PLANNER == MOTOR_V2_SNAP8))
        Motor_SetProfileSnap(i, vmax_rpm, amax_rpm, jmax_rpm, MOTOR_V2_SMAX_RPMS3);
#endif
        Motor_SetTarget(i, 0.0f);
        Motor_Enable(i);

        s_v2_last[i]      = 0;
        s_v2_plan_tick[i] = (u16)(0u - V2_REPLAN_MIN_TICKS);  /* 首次变化立即规划 */
        s_v2_pending[i]   = 0;
    }

    /* ---- 项目侧参数下发：覆盖库内默认值（PID / 前馈 / 保护 / 到位判据）----
     * 这些量全部来自本文件顶部的 MOTOR_V2_* 宏，改参数无需重建库。 */
    for (i = 0; i < MaxNumMotorVal; i++)
    {
        Motor_SetPID(i, MOTOR_V2_KP, MOTOR_V2_KI, MOTOR_V2_KD);
        Motor_SetFeedforward(i, MOTOR_V2_KVFF, MOTOR_V2_KAFF);
        Motor_SetFollowingErrorLimit(i, MOTOR_V2_FOLLOW_ERR_REV);
        Motor_SetInPositionWindow(i, MOTOR_V2_INPOS_WIN_REV, MOTOR_V2_INPOS_DELAY_MS);
    }

    s_v2_inited = 1;
}

/* =============================================================================
 * 中断上下文：只做采样 + 推进 + 输出（每轴约 1~2µs，无规划、无二分）
 * =============================================================================
 */
void MotorfAlgo_Step(void)
{
    u16 i;

    if (!s_v2_inited)  MotorfAlgo_Init();

    s_v2_tick++;

    for (i = 0; i < MaxNumMotorVal; i++)
    {
        Motorf_type *m = pMf + i;
        Motor_SetEncoderCnt(i, (s32)((DataTypeMf)m->Encoder * 0.25f));  /* 4 倍频 -> 单相计数 */
    }

    Motor_ControlLoop();          /* 请求若已在任务侧消费，这里只剩 Update + 输出 */
}

/* =============================================================================
 * 任务上下文：目标整形 + 规划（重计算全部在这里，不进中断）
 * =============================================================================
 */
void MotorfAlgo_PlanTargets(void)
{
    u16 i, axis;

    if (!s_v2_inited)  MotorfAlgo_Init();

    /* ---- 分轴错拍 ----
     * Snap8 一次规划约 120us/轴，两轴在同一中断里就是 245us（占满 300us 的 82%）。
     * 这里每拍只处理一个轴，规划因此在时间上错开，单拍峰值减半；
     * 另一个轴下一拍（约 1ms 后）再处理，对运动没有可见影响。
     * 注意：只影响"何时重规划"，不影响轨迹精度与段表求值。 */
    axis   = s_v2_rr;
    s_v2_rr = (u16)((s_v2_rr + 1u) % MaxNumMotorVal);

    for (i = axis; i < (u16)(axis + 1u); i++)
    {
        Motorf_type *m = pMf + i;
        s32 posStep, d, deadband;
        u8  moving;

        /* 目标语义：ABS = 直接给微步；RATIO = 0..0xFFFF 等分行程 */
        if (MotorPosMode[i] == MOTOR_POS_ABS)
        {
            posStep = MotorAbsPos[i];
        }
        else
        {
            posStep = (s32)((DataTypeMf)MicroStepVal * (DataTypeMf)m->Journey
                            * (DataTypeMf)m->ControlData / 65535.0f);
        }

        /* 死区按行程比例算，至少 50 微步；手动模式(菜单/上位机)用更小的死区保证跟手 */
        {
            const DataTypeMf pct = (MotorCtrlSource == MOTOR_CTRL_TEST)
                                   ? V2_TARGET_DEADBAND_PCT : 0.4f;
            deadband = (s32)((DataTypeMf)MicroStepVal * (DataTypeMf)m->Journey
                             * (pct / 100.0f));
        }
        if (deadband < 50)  deadband = 50;

        moving = Motor_IsMoving(i) ? 1 : 0;
        d = posStep - s_v2_last[i];

        /* 只认"大变化"：连续斜坡/抖动目标不会触发重规划（否则速度永建不起来） */
        if ((d > deadband) || (d < -deadband))
        {
            s_v2_last[i]    = posStep;
            s_v2_pending[i] = 1;
        }

        if (s_v2_pending[i] &&
            (((u16)(s_v2_tick - s_v2_plan_tick[i]) >= V2_REPLAN_MIN_TICKS) || (!moving)))
        {
            s_v2_pending[i]   = 0;
            s_v2_plan_tick[i] = s_v2_tick;
            Motor_SetTarget(i, (DataTypeMf)s_v2_last[i] * V2_STEP2REV);
        }
    }

#if (MOTOR_PLAN_IN_LOOP == 0)
    /* 规划放在任务侧（Snap8 等重规划器用）；JERK7 不需要，中断里 300µs 内就消费了 */
    Motor_PlanPending();
#endif
}

void MotorfAlgo_Apply(u16 num)
{
    Motorf_type *m = pMf + num;
    DataTypeMf   v_rps, sinadd;

    if (num >= MaxNumMotorVal)  return;

    /* 规划器已结束（到位/未启动）：必须真正停住。
       否则 v_cmd=0 会被下面钳到 MinSinAddVal -> 电机以最低速一直"爬"，
       位置漂移后下次重规划又往回拉 -> 表现为抖动。 */
    if (!Motor_IsMoving(num))
    {
        m->angleSinAdd = 0;
        m->status      = stop;
        m->StopFlag    = 1;
        return;                  /* 不推进 Pointer / currPos */
    }

    v_rps  = Motor_GetSpeed(num) * (1.0f / 60.0f);   /* RPM -> rev/s */
    sinadd = v_rps * V2_SINADD_GAIN;

    if (sinadd < 0.0f)
    {
        m->currDir = ccw;
        sinadd = -sinadd;
    }
    else
    {
        m->currDir = cw;
    }

    /* 低速段：不再套用 MinSinAddVal 下限（那是旧 PWM 层的"防失步"经验值，
       会把末端误差留在 sqrt(2a·v_min²)≈2.7° 量级）。
       V2 的规划速度可以低到 1 微步/拍，残留误差由规划器的停止窗口保证（1/32 步）。
       只有整数化后不足 1 微步/拍时才真正停住。 */
    if (sinadd < 1.0f)
    {
        m->angleSinAdd = 0;
        m->status      = stop;
        m->StopFlag    = 1;
        return;
    }
    if (sinadd > (DataTypeMf)MaxSinAddVal)  sinadd = (DataTypeMf)MaxSinAddVal;

    m->angleSinAdd = (s32)sinadd;
    m->status      = add;          /* 让 MotorPwmOutFunc 走"运行"分支 */
    m->StopFlag    = 0;

    /* ---- 相位/位置推进（原在 DriverSpeedCurvesFunc() 末尾 Motorf3.c:1602-1637）----
     * MotorPwmOutFunc() 只读取 Pointer 生成三相占空比，不会推进它；
     * MOTORF 模式下由 DriverSpeedCurvesFunc 推进，V2 模式必须在这里补上，
     * 否则 Pointer 恒定 -> 电流矢量静止 -> 电机不转。 */
    if (m->currDir == cw)
    {
        m->currPos   += m->angleSinAdd;
        m->Pointer   += m->angleSinAdd;
        m->microStep += m->angleSinAdd;
    }
    else if (m->currDir == ccw)
    {
        m->currPos   -= m->angleSinAdd;
        m->microStep -= m->angleSinAdd;

        if (m->Pointer < (u32)m->angleSinAdd)
            m->Pointer += MaxMicroStepVal * 4 - (u32)m->angleSinAdd;
        else
            m->Pointer -= (u32)m->angleSinAdd;
    }

    m->Pointer %= MaxMicroStepVal * 4;
    m->posstep  = m->microStep / MaxMicroStepVal;   /* 微步 -> 整步计数 */
}

/* 菜单手动给单轴目标：跳过死区/节流，按一次键就规划一次 */
void MotorfAlgo_SetAxisTarget(u16 num, u16 controlData)
{
    DataTypeMf posStep;

    if (num >= MaxNumMotorVal)  return;
    if (!s_v2_inited)  MotorfAlgo_Init();

    posStep = (DataTypeMf)MicroStepVal * (DataTypeMf)(pMf + num)->Journey
              * (DataTypeMf)controlData / 65535.0f;

    s_v2_last[num]    = (s32)posStep;      /* 同步整形状态，避免下次被误判为"大变化" */
    s_v2_pending[num] = 0;

    Motor_SetTarget(num, posStep * V2_STEP2REV);

#if (MOTOR_PLAN_IN_LOOP == 0)
    Motor_PlanPending();                   /* 任务侧规划：立即算完，不等下个任务周期 */
#endif
}

/* 绝对位置（微步）：1 微步分辨率，绕过 0..65535 的等分量化 */
void MotorfAlgo_SetAxisTargetAbs(u16 num, s32 posStep)
{
    if (num >= MaxNumMotorVal)  return;
    if (!s_v2_inited)  MotorfAlgo_Init();

    s_v2_last[num]    = posStep;
    s_v2_pending[num] = 0;

    Motor_SetTarget(num, (DataTypeMf)posStep * V2_STEP2REV);

#if (MOTOR_PLAN_IN_LOOP == 0)
    Motor_PlanPending();
#endif
}

const char *MotorfAlgo_Name(void) { return "V2 (Jerk7 planner, lib)"; }

#else  /* ---------------- MOTOR_ALGO_MOTORF ---------------- */

void MotorfAlgo_Init(void)                { }
void MotorfAlgo_Step(void)                { }
void MotorfAlgo_PlanTargets(void)         { }
void MotorfAlgo_Apply(u16 num)            { (void)num; }
/* MOTORF 模式下每 tick 自己读 ControlData / MotorAbsPos，这里无需动作 */
void MotorfAlgo_SetAxisTarget(u16 num, u16 controlData) { (void)num; (void)controlData; }
void MotorfAlgo_SetAxisTargetAbs(u16 num, s32 posStep)  { (void)num; (void)posStep; }
const char *MotorfAlgo_Name(void)         { return "MOTORF (in-place, lib algo)"; }

#endif
