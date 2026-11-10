/* =============================================================================
 * motor_control.h -- 多轴位置闭环电机驱动 (STM32G4 / 可移植 pure-C 算法层)
 * =============================================================================
 *
 * 【单位制】—— 全模块唯一标准，任何跨单位换算只允许发生在 API 边界
 *
 *   内部量        单位          对外 API 单位
 *   ---------------------------------------------------------------
 *   位置 p        rev (转)      rev            (SetTarget/GetPosition)
 *   速度 v        rev/s         RPM            (SetProfile/GetSpeed)
 *   加速度 a      rev/s^2       RPM/s          (SetProfile)
 *   加加速度 j    rev/s^3       RPM/s^2        (SetProfile)
 *   snap          rev/s^4       RPM/s^3        (SetProfileSnap/GetSnap)
 *   时间 t        s             ms             (Motor_SetDt 用秒)
 *
 *   换算常数: RPM_TO_RPS = 1/60,  RPS_TO_RPM = 60
 *   编码器:   actual_rev = encoder_cnt / pulses_per_rev
 *
 *   注意：旧版本把"脉冲位置"与"RPM 速度"混在同一个加法里，导致量纲错误。
 *        本版本内部一律 rev/s 体系，脉冲只在编码器读取处转换一次。
 *
 * 【两种轨迹规划器】—— 初始化时用 Motor_InitEx() 二选一, 不做运行时切换
 *
 *   MOTOR_PLANNER_JERK7 (默认): 3 阶 Jerk-limited, 7 段
 *     seg0 (可选) 加速度归零段：运动中重规划时把当前 a 平滑收回 0
 *     seg1..3     加速段: j=+J, j=0, j=-J   (a: 0 -> ap -> 0)
 *     seg4        匀速段: j=0, a=0, v=vp
 *     seg5..7     减速段: j=-J, j=0, j=+J   (a: 0 -> -ap -> 0)
 *     参数受限时 Ta 或 Tv 可为 0，自动降级为 5/3 段。
 *
 *   MOTOR_PLANNER_SNAP8: 4 阶 Snap-limited, 8 段 (snap 分段常数)
 *     加速相 (4 段): snap = +S, -S, -S, +S  -> 加速度 0 -> A -> 0
 *     匀速段 (1 段, 仅在峰值速度达 vmax 时出现, 故长行程必然有匀速段)
 *     减速相 (4 段): snap = -S, +S, +S, -S  -> 加速度 0 -> -A -> 0
 *     短行程不达 vmax 时为 8 段, 长行程达 vmax 时为 9 段。
 *
 * 【实时性】每周期只做 1 次查段 + 多项式求值 (3 阶为 3 次, 4 阶为 4 次),
 *          无累积误差、无 sqrt。sqrtf / 二分求解只出现在规划阶段
 *          (SetTarget 触发), 不在中断关键路径。
 *
 * 【可移植】本文件不依赖任何 HAL。移植到 STM32G4 只需：
 *   1) 实现 Motor_TimerInit() 里的定时器配置（示例在 .c 中，默认弱实现为空）
 *   2) 在 1ms 定时器中断里调用 Motor_ControlLoop()
 *   3) 实现 Motor_OutputCallback() 把速度送到 PWM/DAC/CAN
 *   4) 确认编译选项开启硬浮点: -mfpu=fpv4-sp-d16 -mfloat-abi=hard
 * =============================================================================
 */

#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ==================== 可配置宏 ==================== */

#ifndef MAX_MOTORS
#define MAX_MOTORS              4       /* 电机数量 */
#endif

/* 单条轨迹最大段数:
 *   3 阶 Jerk   : 1(加速度归零) + 7(标准 S 曲线)                  = 8
 *   4 阶 Snap   : 3(状态归零) + 4(加速相) + 1(匀速) + 4(减速相)    = 12
 * 旧值 12 恰好等于最坏情况, 段表一旦多一段就会被静默丢弃 -> 轨迹被截断
 * -> 末段加速度非零却被强置为 0, 表现为"加速度突变"。故留出余量取 16。 */
#define MOTOR_MAX_SEG           16
#if MOTOR_MAX_SEG < 12
#error "MOTOR_MAX_SEG must be >= 12 (4阶 Snap 规划器最坏情况)"
#endif

#ifndef MOTOR_DEFAULT_DT
#define MOTOR_DEFAULT_DT        0.001f  /* 默认控制周期 1ms (秒) */
#endif

/* 是否允许在 Motor_ControlLoop()（通常在中断里）内做规划。
 * 0 = 规划只由任务侧 Motor_PlanPending() 完成，中断内零规划（产品默认）
 * 1 = 传统方式：中断里消费请求并规划（JERK7 约 10us 尚可，SNAP8 会到 120us+）
 *
 * 产品配置取 0：中断实测 12us（SNAP8），规划在 StartDefaultTask 里做，
 * 代价是重规划延迟约 1 个任务周期（~1ms）。
 * ★ 该宏必须与库编译选项一致（build_libs.ps1 里 -D MOTOR_PLAN_IN_LOOP=0）。 */
#ifndef MOTOR_PLAN_IN_LOOP
#define MOTOR_PLAN_IN_LOOP      0
#endif

/* 单位换算 */
#define MOTOR_RPM_TO_RPS        (1.0f / 60.0f)
#define MOTOR_RPS_TO_RPM        (60.0f)

/* 默认参数 */
#define MOTOR_DEF_VMAX_RPM      3000.0f     /* 最大速度   [RPM]      */
#define MOTOR_DEF_AMAX_RPMS     30000.0f    /* 最大加速度 [RPM/s]    */
/* Jmax > Amax^2 / Vmax 时才会出现"匀加速段", 即完整的 7 段曲线。
 * 此处 Amax^2/Vmax = 30000^2/3000 = 300000, 故默认取 600000 以呈现标准 7 段。 */
#define MOTOR_DEF_JMAX_RPMS2    600000.0f   /* 最大加加速度 [RPM/s^2] */
/* 4 阶 snap 默认值: 使 Jmax/Amax 恰好对应 tr = Amax/Jmax = 0.05s 且 S=Jmax/tr。
 * (Amax=30000, Jmax=600000 -> S = Jmax^2/Amax = 1.2e7 时可同时打满 a 与 j) */
#define MOTOR_DEF_SMAX_RPMS3    12000000.0f /* 最大 snap [RPM/s^3] (4 阶用) */
#define MOTOR_DEF_PPR           1000.0f     /* 编码器每转脉冲数      */

/* 规划器求解二分迭代次数。
 * 24 次过于保守：区间 2*vmax 上 12 次即收敛到 0.05% 以内（float 已经到精度极限）。
 * 该值直接决定规划耗时（线性），降低它是最有效的实时性优化。
 * 4 阶 Snap8 是"嵌套二分"，代价 ≈ ITER^2，故默认取 10。 */
#ifndef MOTOR_BISECT_ITER
#define MOTOR_BISECT_ITER       10
#endif

/* ==================== 临界区 ====================
 * 规划器结构体由主循环(SetTarget)写、中断(ControlLoop)读，必须保护。
 * STM32 下默认开关中断；如使用 RTOS 请在编译选项里覆盖这两个宏。
 */
#if defined(MOTOR_PC_SIM)
#  define MOTOR_ENTER_CRITICAL()
#  define MOTOR_EXIT_CRITICAL()
#elif !defined(MOTOR_ENTER_CRITICAL)
#  if defined(__GNUC__) || defined(__clang__)
     /* 直接内联 CPSID/CPSIE, 不依赖 CMSIS, 通用性更好 */
#    define MOTOR_ENTER_CRITICAL()  __asm__ volatile ("cpsid i" : : : "memory")
#    define MOTOR_EXIT_CRITICAL()   __asm__ volatile ("cpsie i" : : : "memory")
#  elif defined(_MSC_VER)
     /* MSVC: 仅用于 PC/DLL 仿真, 单线程无需保护 */
#    define MOTOR_ENTER_CRITICAL()
#    define MOTOR_EXIT_CRITICAL()
#  else
#    define MOTOR_ENTER_CRITICAL()  __disable_irq()
#    define MOTOR_EXIT_CRITICAL()   __enable_irq()
#  endif
#endif

/* ==================== 枚举 ==================== */

typedef enum {
    MOTOR_MODE_OPEN = 0,        /* 开环: 直接输出规划速度 */
    MOTOR_MODE_CLOSED           /* 闭环: 规划速度 + PID 位置修正 */
} MotorMode_t;

typedef enum {
    MOTOR_ST_DISABLED = 0,      /* 未使能 */
    MOTOR_ST_IDLE,              /* 使能, 静止 */
    MOTOR_ST_MOVING,            /* 运动中 */
    MOTOR_ST_STOPPING,          /* 平滑停车中 */
    MOTOR_ST_FAULT              /* 故障 */
} MotorState_t;

typedef enum {
    MOTOR_FAULT_NONE        = 0x00,
    MOTOR_FAULT_FOLLOWING   = 0x01, /* 跟随误差超限 */
    MOTOR_FAULT_SOFT_LIMIT  = 0x02, /* 软限位 */
    MOTOR_FAULT_PLAN_FAILED = 0x04  /* 轨迹规划失败 */
} MotorFault_t;

/* 规划器种类: 初始化时选择 (Motor_InitEx), 之后不再改变 */
typedef enum {
    MOTOR_PLANNER_JERK7 = 0,    /* 3 阶 Jerk-limited, 7 段 (默认) */
    MOTOR_PLANNER_SNAP8,        /* 4 阶 Snap-limited, 8 段 */
    MOTOR_PLANNER_STREAM,       /* 增量式：7 相位状态机，每拍重算，最跟手 */
    MOTOR_PLANNER_FOLLOW        /* 速度跟随：位置误差 -> 期望速度，加速度限幅（连续跟随最快） */
} MotorPlannerKind_t;

/* ==================== S 型规划器 (3 阶 / 4 阶共用段表) ====================
 * 段内解析解统一为 4 次多项式:
 *   snap(tau) = s0
 *   jerk(tau) = j0 + s0*tau
 *   a(tau)    = a0 + j0*tau + 0.5*s0*tau^2
 *   v(tau)    = v0 + a0*tau + 0.5*j0*tau^2 + (1/6)*s0*tau^3
 *   p(tau)    = p0 + v0*tau + 0.5*a0*tau^2 + (1/6)*j0*tau^3 + (1/24)*s0*tau^4
 * 3 阶规划器所有段 s0 恒为 0, 退化为原三次形式 (逐位一致)。
 */
typedef struct {
    /* --- 段表 (最多 MOTOR_MAX_SEG 段) --- */
    uint8_t nseg;                   /* 有效段数 */
    float   T[MOTOR_MAX_SEG];       /* 各段时长           [s]      */
    float   j[MOTOR_MAX_SEG];       /* 各段起点 jerk(有符号)[rev/s^3] (3阶=段内常数) */
    float   s0[MOTOR_MAX_SEG];      /* 各段起点 snap       [rev/s^4] (3阶恒 0) */
    float   p0[MOTOR_MAX_SEG];      /* 各段起点位置       [rev]    */
    float   v0[MOTOR_MAX_SEG];      /* 各段起点速度       [rev/s]  */
    float   a0[MOTOR_MAX_SEG];      /* 各段起点加速度     [rev/s^2]*/
    float   te[MOTOR_MAX_SEG];      /* 各段结束时刻(绝对) [s]      */

    /* --- 轨迹全局 --- */
    float   T_total;                /* 总时长 */
    float   t;                      /* 轨迹内已运行时间 */
    uint8_t seg_idx;                /* 当前段索引(缓存, 加速查表) */

    /* --- 轨迹起点(规划时的快照) ---
     * 运动中改目标时, 新轨迹必须以当前 (p,v,a,j) 为起点, 否则高阶导数会突变:
     *   3 阶要求 a 连续 -> 用到 a_start
     *   4 阶要求 jerk 连续 -> 还必须用到 j_start
     * 旧版 4 阶把 j 硬编码为 0(假设只在轨迹结束后才改目标), 运动中改目标时
     * 会造成 jerk 由 j_cmd 突跳到 0, 表现为 jerk / snap 尖峰。 */
    float   p_start, v_start, a_start, j_start;

    /* --- 输出指令(每个控制周期刷新) --- */
    float   p_cmd;                  /* 指令位置 [rev]   */
    float   v_cmd;                  /* 指令速度 [rev/s] */
    float   a_cmd;                  /* 指令加速度 [rev/s^2] */
    float   j_cmd;                  /* 指令 jerk  [rev/s^3] */
    float   snap_cmd;               /* 指令 snap  [rev/s^4] (4阶) */

    /* --- 目标与约束 --- */
    float   p_target;               /* 目标位置 [rev] */
    float   p_end;                  /* 轨迹理论终点 [rev] */
    float   vmax;                   /* [rev/s]    */
    float   amax;                   /* [rev/s^2]  */
    float   jmax;                   /* [rev/s^3]  */
    float   smax;                   /* [rev/s^4]  (4阶用) */

    MotorPlannerKind_t kind;        /* 本轴规划器种类 (初始化时定) */

    /* --- 增量式 STREAM 的运行时参数 (0 = 用编译期默认值) ---
     * 有了这几个字段, 上位机/工程可以在运行时改增益、阶数、停止窗口,
     * 不必为每个参数组合重新出一版库。 */
    uint8_t sorder;                 /* 3 / 4 阶 */
    float   skv, ska, sks;          /* 内环增益 [1/s] */
    float   swin;                   /* 停止窗口 [rev] */
    float   svel;                   /* 停止速度门限 [rev/s] */

    bool    plan_overflow;          /* 段表溢出标志: 任一 Add 被丢弃即置位 (禁止静默截断) */
    bool    active;                 /* 轨迹运行中 */
} SPlanner_t;

/* ==================== PID 控制器 ==================== */
typedef struct {
    float Kp, Ki, Kd;
    float integral;
    float prev_error;
    float prev_measure;         /* 微分先行, 抑制设定值阶跃冲击 */
    float d_filtered;           /* 一阶低通后的微分项 */
    float d_alpha;              /* 低通系数 0..1 */
    float integral_limit;       /* 积分限幅 (rev) */
    float output_limit;         /* 输出限幅 (RPM) */
    float out;
} PID_t;

/* ==================== 电机对象 ==================== */
typedef struct {
    uint8_t         id;
    MotorMode_t     mode;
    MotorState_t    state;
    MotorFault_t    fault;
    bool            enable;

    SPlanner_t      planner;

    /* --- 约束 (内部单位) --- */
    float           vmax, amax, jmax;
    float           smax;                   /* 4 阶: 最大 snap [rev/s^4] */

    /* --- 编码器 --- */
    volatile int32_t encoder_cnt;   /* 累计脉冲计数 */
    float           ppr;            /* 每转脉冲数 */
    float           actual_pos;     /* 实际位置 [rev] */
    float           actual_vel;     /* 实际速度 [rev/s] (差分估计) */
    int32_t         prev_cnt;

    /* --- PID --- */
    PID_t           pid;

    /* --- 前馈 (仅用于提升闭环跟随性能, 开环时等价于直接前馈输出) ---
     * kvff: 速度前馈增益, 通常 1.0
     * kaff: 加速度前馈 [s], 用于补偿执行机构的一阶滞后时间常数,
     *       取 0 时退化为纯速度前馈; 取执行机构 tau 时跟随误差显著减小
     */
    float           kvff;
    float           kaff;

    /* --- 保护 --- */
    float           pos_min, pos_max;       /* 软限位 [rev] */
    bool            soft_limit_en;
    float           following_err_limit;    /* 跟随误差上限 [rev] */
    float           following_err;          /* 当前跟随误差 [rev] */
    float           in_pos_window;          /* 到位窗口 [rev] */
    uint32_t        in_pos_delay_ms;        /* 到位需保持时长 */
    uint32_t        in_pos_timer_ms;

    /* --- 输出 --- */
    float           output_speed;           /* 最终输出 [RPM] */

    /* --- 标志 ---
     * 主循环只投递请求, Motor_ControlLoop() 在中断上下文消费并真正规划,
     * 以此规避"主循环写 planner / 中断读 planner"的竞态。
     * volatile 确保编译器不会把两次写合并或缓存到寄存器。
     */
    bool            in_position;
    volatile bool   target_request;         /* 新目标待规划 */
    volatile float  pending_target;
    volatile bool   stop_request;           /* 平滑停车请求 */
} Motor_t;

/* ==================== 动态库导出 ====================
 * 编译 Windows DLL 时定义 MOTOR_BUILD_DLL; 使用 DLL 时定义 MOTOR_USE_DLL。
 * 嵌入式工程下两者都不定义, MOTOR_API 展开为空, 零开销。
 */
#if defined(MOTOR_BUILD_DLL)
#  if defined(_WIN32) || defined(_WIN64)
#    define MOTOR_API  __declspec(dllexport)
#  else
#    define MOTOR_API  __attribute__((visibility("default")))
#  endif
#elif defined(MOTOR_USE_DLL) && (defined(_WIN32) || defined(_WIN64))
#  define MOTOR_API  __declspec(dllimport)
#else
#  define MOTOR_API
#endif

/* ==================== 生命周期 ==================== */
MOTOR_API void Motor_Init(void);                      /* 默认 3 阶 Jerk-7 段 */
MOTOR_API void Motor_InitEx(MotorPlannerKind_t kind); /* 初始化时二选一(仅一次) */
MOTOR_API void Motor_ControlLoop(void);     /* 每时基调用一次 */
MOTOR_API void Motor_SetDt(float dt_s);
MOTOR_API void Motor_TimerInit(float dt_s); /* 硬件定时器, 弱实现 */

/* ==================== 用户接口 ==================== */
MOTOR_API void Motor_Enable(uint8_t id);
MOTOR_API void Motor_Disable(uint8_t id);
/* 在【任务上下文】完成所有轴的待处理规划（SetTarget 之后调用一次）。
 * 规划含二分/sqrt，耗时可达数百 µs；放在中断里会造成 ms 级抖动。
 * 用法：任务里 SetTarget() 后调用；中断里的 ControlLoop 会发现请求已清空，
 *       只做 Planner_Update + 输出（每轴约 1~2µs）。 */
MOTOR_API void Motor_PlanPending(void);

MOTOR_API void Motor_SetTarget(uint8_t id, float pos_rev);
/* 3 阶约束: 最大速度/加速度/加加速度 */
MOTOR_API void Motor_SetProfile(uint8_t id, float vmax_rpm, float amax_rpmps, float jmax_rpmps2);
/* 4 阶约束: 在 3 阶基础上追加最大 snap */
MOTOR_API void Motor_SetProfileSnap(uint8_t id, float vmax_rpm, float amax_rpmps,
                                    float jmax_rpmps2, float smax_rpmps3);
/* 增量式(STREAM)运行时参数: 阶数 3/4, 内环增益 KV/KA/KS, 停止窗口/速度
 * 传 0 表示沿用编译期默认值。仅对 MOTOR_PLANNER_STREAM 生效。 */
MOTOR_API void Motor_SetStreamParams(uint8_t id, uint8_t order,
                                     float kv, float ka, float ks,
                                     float win_rev, float vel_rev_s);

MOTOR_API void Motor_SetMode(uint8_t id, MotorMode_t mode);
MOTOR_API void Motor_SetPID(uint8_t id, float kp, float ki, float kd);
MOTOR_API void Motor_SetFeedforward(uint8_t id, float kvff, float kaff);
MOTOR_API void Motor_SetEncoderCnt(uint8_t id, int32_t cnt);
MOTOR_API void Motor_SetEncoderResolution(uint8_t id, float pulses_per_rev);
MOTOR_API void Motor_SetPosition(uint8_t id, float pos_rev);   /* 令指令位置=实际位置 */
MOTOR_API void Motor_SetSoftLimit(uint8_t id, float min_rev, float max_rev);
MOTOR_API void Motor_SetFollowingErrorLimit(uint8_t id, float err_rev);
MOTOR_API void Motor_SetInPositionWindow(uint8_t id, float window_rev, uint32_t hold_ms);
MOTOR_API void Motor_Stop(uint8_t id);                  /* 按 jerk/snap 平滑停车 */
MOTOR_API void Motor_QuickStop(uint8_t id);             /* 急停(直接零输出) */
MOTOR_API void Motor_ClearFault(uint8_t id);

/* ==================== 查询接口 ==================== */
MOTOR_API float           Motor_GetSpeed(uint8_t id);           /* RPM   */
MOTOR_API float           Motor_GetPosition(uint8_t id);        /* rev(指令) */
MOTOR_API float           Motor_GetActualPosition(uint8_t id);  /* rev(编码器) */
MOTOR_API float           Motor_GetAccel(uint8_t id);           /* rev/s^2 */
MOTOR_API float           Motor_GetJerk(uint8_t id);            /* rev/s^3 */
MOTOR_API float           Motor_GetSnap(uint8_t id);            /* rev/s^4 (4阶) */
MOTOR_API float           Motor_GetFollowingError(uint8_t id);  /* rev */
MOTOR_API MotorState_t    Motor_GetState(uint8_t id);
MOTOR_API MotorFault_t    Motor_GetFault(uint8_t id);
MOTOR_API MotorPlannerKind_t Motor_GetPlannerKind(uint8_t id);  /* 规划器种类 */
MOTOR_API bool            Motor_IsTargetReached(uint8_t id);
MOTOR_API bool            Motor_IsMoving(uint8_t id);

/* 调试: 一次取回规划器四通道, 供上位机画曲线 */
MOTOR_API void Motor_GetPlannerState(uint8_t id, float *p, float *v, float *a, float *j);

/* 调试: 取回规划器段结构信息 (nseg=段数, T_total=轨迹总时长, t_cur=轨迹内已运行时间) */
MOTOR_API void Motor_GetPlannerInfo(uint8_t id, int32_t *nseg, float *T_total, float *t_cur);

/* ==================== 输出钩子 (用户实现) ====================
 * 在 Motor_ControlLoop() 末尾被调用, 参数为该轴最终速度指令 [RPM]。
 * 默认弱实现为空; 请在应用代码中实现(写 PWM 比较值 / DAC / CAN 报文)。
 */
MOTOR_API void Motor_OutputCallback(uint8_t id, float speed_rpm);

#ifdef __cplusplus
}
#endif

#endif /* MOTOR_CONTROL_H */
