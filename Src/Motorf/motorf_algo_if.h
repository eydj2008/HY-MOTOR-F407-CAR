/* =============================================================================
 * motorf_algo_if.h -- 速度算法层统一接口（算法库切换点）
 * -----------------------------------------------------------------------------
 * 上层（Motorf3.c 的时基中断）只调用本接口，不直接依赖任何一套算法的内部结构。
 *
 *   MOTOR_ALGO_SEL == MOTOR_ALGO_V2   -> motorf_algo_if.c 走 V2Motor_CM4F 库
 *   MOTOR_ALGO_SEL == MOTOR_ALGO_MOTORF-> 本接口是空实现，实际逻辑仍在 Motorf3.c
 *                                        （MOTORF_Algo_CM4F 库提供数学函数）
 *
 * 这样切换算法只需改 motor.h 里的 MOTOR_ALGO_SEL，不动业务代码。
 * =============================================================================
 */
#ifndef __MOTORF_ALGO_IF_H_
#define __MOTORF_ALGO_IF_H_

#include "motor.h"

/* MOTORF_Core 库写入的调试量，定义在 motorf_algo_if.c；
 * 调试器 / FreeMASTER 可直接观察，勿在应用逻辑中依赖其内容。 */
extern DataTypeMf MotorfDbg[8];

/* 初始化（V2 模式下配置规划器/参数并使能；MOTORF 模式下空实现） */
void MotorfAlgo_Init(void);

/* 每个时基周期调用一次（中断）：采样 + 推进 + 输出，不含规划 */
void MotorfAlgo_Step(void);

/* 任务循环里调用：目标整形 + 完成重规划（重计算在任务上下文，避免中断抖动）
 * MOTORF 模式下为空实现 */
void MotorfAlgo_PlanTargets(void);

/* 每个电机调用一次：把规划结果落到 (pMf+num) 的 angleSinAdd / currDir / status
 * 供 MotorPwmOutFunc() 使用（仅 V2 模式有实质内容） */
void MotorfAlgo_Apply(u16 num);

/* 单轴手动给目标（菜单 Pan/Tilt 用）：按 ControlData 直接规划该轴，
 * 跳过"死区+节流"整形，保证按一次键就动一次。MOTORF 模式下为空操作
 * （MOTORF 每 tick 自己读 ControlData）。 */
void MotorfAlgo_SetAxisTarget(u16 num, u16 controlData);

/* 单轴绝对目标（微步，1 微步分辨率）：跳过行程等分量化 */
void MotorfAlgo_SetAxisTargetAbs(u16 num, s32 posStep);

/* 当前生效的算法名，便于 FreeMASTER / 串口打印确认 */
const char *MotorfAlgo_Name(void);

#endif /* __MOTORF_ALGO_IF_H_ */
