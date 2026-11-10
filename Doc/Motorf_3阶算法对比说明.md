# Motorf 3 阶（Jerk-limited）算法对比说明

> **对比对象**：`HY-MOTOR-F407-S/Src/Motorf`（当前产品代码） ↔ `Motorf_V2`（新版规划器）
> **日期**：2026-10-31　**适用**：STM32F407VET6 / TIM1 300µs 时基 / 2 轴步进
> **文档目的**：①现有 3 阶算法有没有错？②它和 Motorf_V2 的 3 阶差在哪？

---

## 0. 一句话结论

> **数学内核没错，而且两边是同一套式子。**
> 差别不在公式，在 **骨架**：`F407` 是「3 阶运动学 + 反应式判断 + 增量积分」，
> `Motorf_V2` 是「3 阶运动学 + 闭式规划 + 段表解析求值」。
>
> **两者的共同点**（都是 3 阶的本质）：
> - 位置 / 速度 / 加速度 **三级连续**，运行中 **加速度不会突变**；
> - 都支持 **运动中任意时刻改目标位置**；
> - jerk 分段常数、段间允许跳变（这是 3 阶的定义），幅值受 J1/J2 限幅。
>
> **差别只在两处**：①改目标时"怎么重规划"（就地续算 vs 整条重算）；
> ②到位末端"怎么保证精度"（清加速度 vs 规划到 0）。

---

## 1. 先看两张图

### 1.1 F407 现状（就地续算）

```mermaid
flowchart LR
    A1["DMX / RXDData[]"] --> A2["TestMotorFucn()<br/>任务上下文"]
    A2 --> A3["ControlData / VMaxControl"]
    A3 --> A4["TIM1 每 300µs 中断"]
    A4 --> A5{"够不够减速？<br/>s32PosBrake vs userPosGap"}
    A5 -- 不够 --> A6["切 jerk 段 / 反转标志"]
    A5 -- 够 --> A7["acc += J·dt<br/>v += acc·dt<br/>pos += v·dt"]
    A6 --> A7
    A7 --> A8["VRpsTosinadd()<br/>变细分 sinadd"]
    A8 --> A9["查正弦表 → PWM"]
    style A5 fill:#ffe6cc,stroke:#d79b00,stroke-width:2px
    style A7 fill:#dae8fc,stroke:#6c8ebf,stroke-width:2px
```

**橙色节点是"决策方式"（反应式），蓝色节点是"推进方式"（增量积分）。**
目标位置每个 tick 都用 `ControlData` 重算一次 → 天然支持连续改目标。

### 1.2 Motorf_V2（整条重算）

```mermaid
flowchart LR
    B1["SetTarget()<br/>只投递请求"] --> B2["ControlLoop()<br/>1ms"]
    B2 --> B3["ConsumeRequests<br/>临界区保护"]
    B3 --> B4["Jerk7_Plan()<br/>一次算完整条轨迹"]
    B4 --> B5["SolvePeakVel<br/>二分求峰值速度 vp"]
    B5 --> B6["段表 seg0..seg7<br/>Tj/Ta/Tv 已确定"]
    B6 --> B7["Planner_Update<br/>查段 + 三次多项式"]
    B7 --> B8["PID + 前馈"]
    B8 --> B9["Motor_OutputCallback"]
    style B4 fill:#d5e8d4,stroke:#82b366,stroke-width:2px
    style B7 fill:#dae8fc,stroke:#6c8ebf,stroke-width:2px
```

规划只在"目标改变/重规划"时做一次；**每周期只查表 + 求三次多项式，无 sqrt、无积分**。

---

## 2. 3 阶运动学基础（双方共用）

jerk（加加速度）分段常数，段内解析积分：

```
a(t) = a0 + j·t
v(t) = v0 + a0·t + ½·j·t²
p(t) = p0 + v0·t + ½·a0·t² + ⅙·j·t³
```

### 2.1 标准 7 段结构

```
 j :      +J ────┐              ┌──── -J
                 │              │
 a :   0 ↗  ap   │  ap    0     │ 0  ↘ -ap  ↗ 0
 v :   0 ───↗────┴── vp ────────┴───↘────── 0
        seg1   seg2  seg3   seg4   seg5  seg6  seg7
       (jerk+) (匀加) (jerk-) (匀速) (jerk-) (匀减) (jerk+)
```

`Ta`、`Tv` 允许为 0 → 自动退化为 **5 段**（无匀速）或 **3 段**（无匀速、无匀加速）。

### 2.2 连续性：加速度不会突变（3 阶的核心性质）

| 量 | 连续性 | F407 的代码依据 |
|---|---|---|
| 位置 p | C¹（连续可导） | `pos += v0*dt`（`Motorf3.c:1439`） |
| 速度 v | C⁰ 连续 | `v0 += acc*dt`（`Motorf3.c:1438`） |
| **加速度 a** | **C⁰ 连续；段内线性、段间不跳变** | `acc += J*dt`（`Motorf3.c:1437`），且每 tick 由 `(pMf+num)->a` 承接（`Motorf3.c:1183 / 1504`） |
| jerk j | 分段常数，**段间允许跳变**（3 阶的定义） | md1..md7 的 `J = +Jerk1In / 0 / -Jerk2In`（`Motorf3.c:1321-1391`） |

**结论：运行过程中加速度是连续的，不会突变。** 目标位置改变时，代码只切换 `mdt`
（即改变"下一段用哪个 jerk 斜率"），`acc` 仍然从当前值继续积分 → **a 不跳**。

> **唯一的例外是末端精度处理**：到位/停止时 `StopFlag` 置位，代码直接执行 `acc = 0`
> （`Motorf3.c:1446-1450`）。
> 这是一次**有意的、幅度很小**的加速度突变，目的是"停得准、停得干净"；
> 突变幅度 = 停止瞬间的残余加速度，正常轨迹到位时它已接近 0。

### 2.3 核心公式：三角形（无匀加速段）时的 `Tj`

单段速度过渡（0 → Δv，加速用 J、减速用 |J₂|）：

```
Δv = ½·J·Tj² + ½·|J₂|·t3²  ,  t3 = J·Tj/|J₂|
   = ½·J·Tj² · (1 + J/|J₂|)
```

⇒ **通用式**：

```
Tj = √( 2·Δv / ( J·(1 + J/|J₂|) ) )
```

⇒ 当 `J == |J₂|`（对称 S 曲线）时：

```
Tj = √(Δv / J)        a_peak = J·Tj = √(J·Δv)
```

> **本工程 `C_Jerk2Val == C_Jerk1Val`（`motor.h:177`、`Motor3Config.c:310-311`），
> 所以 F407 的 `sqrt((V3-V0)/J1)` 是精确解，不是近似。**

### 2.4 两边的公式对照（同一套）

| F407（现有） | Motorf_V2（Jerk7） | 关系 |
|---|---|---|
| `t1 = sqrt((V3-V0)/J1)`<br>`Algorithm2.c:368` | `a_tmp = sqrtf(jmax*dv); tj = a_tmp/jmax`<br>`motor_planner_jerk7.c:48-50` | **完全等价**：√(Δv/J) = √(J·Δv)/J |
| `t3 = t1*J1/J2`<br>`Algorithm2.c:385` | 减速段同为 `Tj`<br>`motor_planner_jerk7.c:149` | 一致 |
| `it.t2 = JerkV3FindT2Func(it)`<br>`Algorithm2.c:377` | `ta = dv/amax - tj`<br>`motor_planner_jerk7.c:55` | 同一含义：匀加速段时长 |
| `JerkCalcPos1/3/567Func`（三次积分） | `s1+s2+s3`（`motor_planner_jerk7.c:69-79`） | 一致的位移解析式 |

**结论：3 阶算法本身没有错。**

---

## 3. 逐维度对比

| # | 维度 | F407（现有） | Motorf_V2（Jerk7） | 影响 |
|---|---|---|---|---|
| 1 | 运动学阶数 | 3 阶，jerk 分段常数 | 3 阶（另有 4 阶 Snap8） | 相同 |
| 2 | 数学内核 | ✅ 与 V2 同源 | ✅ | 相同 |
| 3 | **加速度连续性** | ✅ **连续**（`acc += J·dt` 积分） | ✅ 连续（段0 归零后按段表） | **相同，都不会突变** |
| 4 | **动态改目标** | ✅ 支持（每 300µs 用 `ControlData` 重算 `userPos`） | ✅ 支持（`SetTarget` 投递 → 循环内重规划） | 都支持，见 3.1 |
| 5 | **位置来源** | `pos += v·dt` 增量积分（`Motorf3.c:1439`） | `p0+v0τ+½a0τ²+⅙j0τ³`（`motor_seg.c:43`） | ⚠️ 累积误差 vs 无误差 |
| 6 | **重规划方式** | 就地续算：只切 `mdt`/`WillBackFlag`，`acc` 续算 | 整条重算：以当前 p/v/a/j 为起点重新规划 | 见 3.1 |
| 7 | **峰值速度** | 无此概念（靠状态机逼近） | `SolvePeakVel()` 二分 24 次 | V2 能一次算准"该跑多快" |
| 8 | 段时长 | `t1..t7` 字段未参与控制（常量），段切换由状态机就地判断 | 解析算出 Tj/Ta/Tv 并写入段表 | F407 段长不可预约；V2 可预知总时长 |
| 9 | 终点速度 | `C_VminVal`（最小细分速度）后清 acc | 规划到 0 | F407 末端有一次"清 acc"的小突变 |
| 10 | 规划失败处理 | 无判定 | `plan_overflow` → FAULT | 参数异常时 F407 行为未定义 |
| 11 | 时基 | `dt = TimerVal` 宏写死 | `Motor_SetDt(dt)` 可配 | 改周期要动算法文件 |
| 12 | ISR 负载 | 每 tick 全量重算（含 15 次迭代求根） | 每 tick 只查表 + 多项式 | **实测：78µs → 58µs**（2 轴 / 300µs 时基，26% → 19%） |
| 13 | 多轴 | 全局 `pMf` + `static` 共用 | `MAX_MOTORS` 结构体数组 | 扩展性 |
| 14 | 可测试性 | 依赖 HAL，不能脱板 | 纯 C，PC 可跑 + 23 项自检 | 回归效率 |
| 15 | 组织方式 | 单文件 2400 行 | 5 文件分层 + 函数表 | 可维护性 |

### 3.1 动态改目标机制对比（两者都支持）

| 项目 | F407（现有） | Motorf_V2 |
|---|---|---|
| 接口 | `MotorfAppControlFunc(num, dmxdata, vtarget)` | `Motor_SetTarget(id, pos_rev)` |
| 生效时机 | 下一个 300µs 中断（≈0.3ms） | 下一个 ControlLoop（1ms） |
| 生效方式 | 每 tick 用 `ControlData` 重算 `userPos`（**连续刷新**） | 请求位 → 循环内**整条重规划一次** |
| 重规划起点 | 当前 `pos` / `v0` / `a`（就地续算） | `p_cmd / v_cmd / a_cmd / j_cmd` 全取当前（`Planner_ArmFromCurrent`） |
| **加速度处理** | **不中断积分，a 连续** | 段0 用 jerk 把 a 收回 0，再走 7 段（a 同样连续） |
| 反向目标 | 先减速到 0 再反转（`WillBackFlag` 置/清） | `SolvePeakVel` 允许 vp 为负，**一次**规划"减速→反转→加速" |
| 连续高频改目标 | 天然适配（每帧刷新）；但**目标抖动/噪声会被当真** | 每次 `SetTarget` 都重规划 → 需应用层加死区/节流 |
| 竞态 | `ControlData` 与 `VMaxControl` 两次写不原子 | 临界区投递，循环内消费 |
| 代价 | 无"总时长"概念，段长不可预约 | 每次改目标要重算整条轨迹（1ms 内完成） |

**结论**：两者都支持动态改目标，且都保证加速度不突变。差别是
**F407 = 就地续算（连续跟踪）**、**V2 = 整条重算（点到点）**。
DMX 这类 25~40Hz 连续流用 F407 的方式更自然；定位/复位这类点到点动作 V2 更准。

> **给两侧的共同建议**：应用层加一层"目标整形"——死区（±1~2 LSB 不响应）+ 最小重规划间隔（≥20ms）。
> 对 F407 能直接减轻末端蹭位；对 V2 能避免 40Hz 连续改目标导致段表被反复重置。

---

## 4. F407 的问题清单（按严重度）

### P0-① 位置靠积分累加，误差不可逆

```1437:1439:Src/Motorf/Motorf3.c
            acc += J*dt;        //三角形 OR 梯形加速度
            v0  += acc*dt;      //rad/s v0+dv
            pos += v0*dt;       //速度的积分==位移
```

- **现象**：长时间运行后指令位置漂移；丢一拍中断 → 永久位置偏差。
- **根因**：float 累加 + 依赖上一 tick 状态。
- **对比**：V2 每周期从"段首状态 + τ"重算，误差不累积。
- **注**：这是**精度/可复现性**问题，与"加速度连续性"无关——a 依然连续。

### P0-② 决策是反应式，不是规划式

`MotorStartBrakeFunc`（`Motorf3.c:316~875`，560 行）每 tick 只回答"现在刹车会不会冲过头"：

```508:520:Src/Motorf/Motorf3.c
                    s32PosBrakeOffset = s32PosBrake - (pMf+num)->userPosGap;
                    if (s32PosBrakeOffset > 0)
                    {
                        (pMf+num)->insufficient = 1;    //不够减速了
```

- **现象**：到位前反复"减速→不够→再加速"，即"蹭位"；换负载要重调 `+= SinAddVm*3` 这类手工补偿。
- **根因**：没有"从当前 (p,v,a) 到目标 p"的一次性解算。
- **对比**：V2 `SolvePeakVel()` 直接解 `g(vp)=dx`，一次确定加速/匀速/减速三段时长。
- **注**：反应式决策改变的是"什么时候切换 jerk 段"，不影响 a 的连续性。

### P1-③ 末端精度处理会引入一次小加速度突变（设计取舍）

- **运行中 a 连续**：`acc += J·dt` 积分、`(pMf+num)->a` 跨 tick 承接、段间只换 jerk 斜率。
- **突变点只有一处**：到位/停止时 `StopFlag` 置位后直接 `acc = 0`（`Motorf3.c:1446-1450`），
  把残余加速度一次清掉——目的是"停得准"。
- **影响**：停止瞬间有一次小幅冲击，幅度 = 残余加速度；正常轨迹到位时残余已接近 0。
- **可选改进**：把清零点提前到 `|acc| ≤ J·dt` 时再清，或停前加一小段 jerk 回归段，
  可把这次突变压到可忽略。
- **结论**：这是**精度优先的取舍**，不是缺陷；写在这里是为了让后来人知道"这一下为什么会有冲击"。

### P1-④ 段长不可预约，`t1..t7` 字段是常量

```854:860:Src/Motorf/Motorf3.c
    //只用赋最大值
    (pMf+num)->t1 = (DataTypeMf)MaxTimeVal;
    ...
    (pMf+num)->t7 = (DataTypeMf)MaxTimeVal;
```

- 7 段结构**是真实存在的**（md1..md7 各有自己的 jerk），但**每段多长**由状态机
  在运行中"就地看着速度/加速度/位置余量"决定，不是预先规划出来的。
- 后果：总运动时长、峰值加速度、峰值速度都**不可预约**，只能事后观察。
- `t1..t7` 这些字段目前不参与控制，容易让调参的人误以为"改它就能改曲线"。

### P2-⑤ 规划失败无判定

`Jerk1In = 0`、`Journey = 0` 等异常参数下会除零/发散，没有 FAULT 出口。

### P2-⑥ 时基与算法耦合

`dt = TimerVal` 是宏，改 TIM1 周期必须改 `motor.h`；而 TIM1 的 4 个通道（200/300/500/1000µs）承担不同任务，`dt` 与通道周期必须人工保持一致（代码注释已提醒"不能直接代替有误差"）。

### P2-⑦ 过流保护未接入（顺带）

`ErrorCheckFunc()` 已实现但调用被注释（`Motorf3.c:2272`），`OverCurr / OverCurrThreshold / iOverCurr` 目前是死字段。

### P2-⑧ `sinadd` 整数化带来的速度台阶

`angleSinAdd = VRpsTosinadd(...)` 是 `s32`，低速段相邻两个 sinadd 对应的速度差较大
→ 表现为速度微台阶（**不是加速度突变**，积分后仍是连续的），观察上偶有"顿一下"。

---

## 5. Motorf_V2 对应解法

| F407 问题 | V2 的解法 | 代码位置 |
|---|---|---|
| ① 积分累积误差 | 段内解析解求值 | `motor_seg.c:26-45` `SegEval()` |
| ② 反应式决策 | 闭式规划 + 二分求峰值速度 | `motor_planner_jerk7.c:103-155`、`motor_seg.c:182-212` |
| ③ 末端 acc 归零 | 段0 归零 + `Jerk7_StopDisp` 平滑停车落点 | `motor_planner_jerk7.c:116-122 / 164-170` |
| ④ 段长不可预约 | Tj/Ta/Tv 解析计算写入段表，支持退化 5/3 段 | `motor_planner_jerk7.c:35-85` |
| ⑤ 无失败判定 | `plan_overflow` → Plan 返回 false → FAULT | `motor_seg.c:96-99` |
| ⑥ 时基耦合 | `Motor_SetDt()` + `Motor_TimerInit()` | `motor_control.c` |
| ⑦ 无保护 | 软限位 / 跟随误差 / 到位窗口 | `Motor_UpdateState()` |
| — 单文件 2400 行 | 5 文件分层 + 规划器函数表 | `motor_internal.h:70-84` |

---

## 6. 改造路线（二选一）

### 路线 A：小改（约 1 天，风险低）

**目标**：不动架构，把"不可预约"变成"可预约"。

1. 用 `Jerk7_SolveSeg()` 的公式在 `MotorStartBrakeFunc()` 里算出真实的 `Tj / Ta / Tv`，
   让段切换按"时间到"而不是"就地看着余量"。
2. `DriverSpeedCurvesFunc()` 从"积分推进"改为"按段时长推进 + 段内解析求值"（可保留 `acc` 积分作为过渡）。
3. 验收：峰值加速度 ≤ `maxAcc`，运行段单周期 Δa ≤ `jmax·dt`（末端清 acc 的那一下除外）。

**收益**：段长可预约、无累积误差。
**代价**：仍是反应式决策（问题②不解决）。

### 路线 B：换芯（约 3~5 天，收益最大）

**目标**：用 V2 的规划器替换 F407 的规划部分，**驱动层不动**。

1. 引入 3 个文件（纯 C，无 HAL 依赖）：

   ```
   motor_seg.c            段表底座
   motor_planner_jerk7.c  3 阶规划器
   motor_internal.h / motor_control.h   （按需裁剪）
   ```

2. 在 TIM1 中断里：

   ```
   Planner_Update(&pl, dt)  →  v_cmd (rev/s)
   sinadd = VRpsTosinadd(v_cmd * 2π)   // 单位换算只做一次
   MotorPwmOutFunc(num)                // 变细分驱动保持原样
   ```

3. `MotorPwmOutFunc()` 的正弦表/相位累加全部保留 → 电机手感不变，只换"速度从哪来"。
4. 应用层：`MotorfAppControlFunc()` → `Motor_SetTarget()` + 目标死区（见 3.1 建议）。

**收益**：段长可预约、精确到位、任意时刻改目标、失败保护、可 PC 回归。
**代价**：一次单位制对齐（V2 内部 rev/s，F407 是 rad/s + sinadd）。

> ⚠️ 单位换算是这条路唯一的坑：V2 `代码结构说明.txt` 明确写了"换算只在 API 边界发生一次"，F407 侧必须在 `v_cmd → sinadd` 这一处一次换完。

---

## 7. 验收与回归方法

| 指标 | 方法 | 合格线 |
|---|---|---|
| **加速度连续性** | 单周期 `maxΔa` | 运行段 ≤ `jmax·dt`；**仅停止瞬间允许一次 `acc→0`** |
| 停止位置误差 | 目标 vs 编码器读数（FreeMASTER 记录） | ≤ 1 微步 |
| 峰值加速度 | 抓 `Acc` 曲线 | ≤ `maxAcc` |
| 中断占用 | `TIM1->CNT` 进出打点 | 实测 **58µs / 300µs = 19%**（优化前 78µs = 26%） |
| 丢步 | `LostStepFlag` / `LostPosGap` | 不触发 |
| 抖动 | 到位后 2s 内位置波动 | < 1 微步 |

**影子对拍（推荐先做）**：把"迭代解"和"解析解"同时编进去（`Iter_` / `Fast_` 前缀），每 100 tick 比较一次刹车距离，把最大偏差丢到全局变量，用 FreeMASTER 看曲线。偏差 ≈ 0 再切换。

---

## 8. 名词表

| 名词 | 含义 |
|---|---|
| jerk（加加速度） | 加速度的变化率，J = da/dt，单位 rad/s³。3 阶 = jerk 分段常数、a 连续 |
| snap（加加加速度） | jerk 的变化率，S = dj/dt。V2 的 4 阶规划器用到 |
| 段表 | 把轨迹切成若干时间片，每片记 (p0,v0,a0,j0,T)，运行期只查表求值 |
| 反应式 / 就地续算 | 先动作，靠反馈发现不对再修正；目标变化时只切换下一段的斜率（F407 现状） |
| 闭式 / 整条重算 | 一次解出方程（无迭代），目标变化时以当前状态为起点重算整条轨迹（V2） |
| 峰值速度 vp | 7 段中匀速段的速度，由总位移 dx 反解 |
| 变细分 sinadd | F407 的限速手段：sinadd 越大，每 tick 走的微步越多 |

## 9. 关键参数速查（F407 侧）

| 参数 | 值 | 位置 |
|---|---|---|
| `TimerVal` 时基 | 0.0003 s（300µs） | `motor.h:120` |
| `C_Jerk1Val / C_Jerk2Val` | 10000，且 J2 = J1 | `motor.h:176-177` |
| `MaxMicroStepVal / StepPerRoundVal` | 3000 / 300 | `motor.h:57,61` |
| `MicroStepPiDiv2Val` | `4/6`（浮点上下文才正确） | `motor.h:64` |
| `MaxAccJerkVal` | `daVal*(u32)(MaxAccRadVal/daVal + 1)`（有位量化） | `motor.h:144` |
| `MaxNumMotorVal` | 2 | `motor.h:76` |
| 刹车距离求解 | `JerkCalcPos567Func()`：由 `MOTOR_JERK_SOLVE` 宏切换 —— `KXX`=迭代解(牛顿 15 次) / `FAST`=解析解 `sqrt`（**当前默认**） | `Motorf3.c:498`、`motor.h`、`Algorithm.c:380` |

## 10. 变更记录

| 日期 | 内容 |
|---|---|
| 2026-10-31 | 首版：确认 3 阶内核正确性；列出问题与两条改造路线 |
| 2026-10-31 | 修正：`sqrt(Δv/J)` 在 `J1==J2` 下是**精确解**，不存在"缺少系数 2" |
| 2026-10-31 | 修正：**运行中加速度连续、不突变**（`acc += J·dt` 积分保证）；原"a 有台阶"结论作废。唯一突变是到位瞬间 `acc=0`（末端精度取舍） |
| 2026-10-31 | 补充：**F407 与 V2 都支持动态改目标**，差异在"就地续算 vs 整条重算"（新增 3.1 节） |
| 2026-11-01 | `Algorithm.c` 加 `MOTOR_JERK_SOLVE` 宏：可在「迭代解(15 次)」与「解析解(sqrt)」间切换，**默认解析解**；`t2` 增加负值保护。两种模式均 0 Error 0 Warning（MDK 代码量：解析解 39932 B / 迭代解 40160 B） |
| 2026-11-01 | **实测确认**：切到解析解后 `MotorfDriverInTimerFunc` 执行时间 **78µs → 58µs**（2 轴，300µs 时基占 26% → 19%），单次刹车距离求解省约 10µs，远大于原估算（5~6µs） |
| 2026-11-01 | IAR 固件（ST-Link，`STLINK_ID`）已烧录验证：Device ID 0x413 / 512KB / Verify OK / Checksum 0x009C468D |
