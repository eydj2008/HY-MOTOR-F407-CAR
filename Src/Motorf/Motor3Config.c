#include "main.h"    //单片机选这个
//#include "stm32f4xx_hal.h"
#include "motor.h"
#include "motor3.h"
#include "algorithm.h"
#include "hardware.h"
#include "ppm_ctrl.h"
//#include "extern.h"

/*
//================================================================================================
配置说明:  注意当前为试用限制版本 (仅限制时间和次数 功能无限制) 
           1. 配置电机需要的PWM  二相电机四路PWM或是二路PWM(加反向器或是IO模拟), 三相电机三路PWM或是6路PWM
           2. 设置电机输入参数         MotorInitFunc();  ,复位时电机偏移量
           3. 设置一个定时器 默认为1ms 中断时间调用函数: MotorfDriverInTimerFunc();//主要电机驱动函数
           4. 配置编码器 IO 默认为最高级优先外部中断
           5. 最后使用 调用应用层函数  MotorfAppControlFunc(0, 255, 100);

//================================================================================================
*/
#if DEBUG >= 5
u16 g_EnShowData = 0;
DataTypeMf   TstData[MaxNumTstData];   //4k
DataTypeMf   g_ShowData = 0.0f;
#endif

static u16 iTimeTask0 = 0; 

s32 BackOffsetPos[MaxNumMotorVal] =           //复位时电机偏移量
{
    MicroStepVal*1,  //1
    //MicroStepVal*5,  //2
    //MicroStepVal*5,
    //MicroStepVal*5,
    //MicroStepVal*5
};

MotorIn_type    MotorIn[MaxNumMotorVal];
MotorOut_type   MotorOut[MaxNumMotorVal];
Flag_type       Flag;

//================================================================================================
u16 CheckAllMotorStopFunc(void)
{
    u16 num = 0, flag = 0;

    for (num=0; num< MaxNumMotorVal; num++)
    {
        GetMotorParaFunc(num, (MotorOut_type *)MotorOut);
        if ( MotorOut[num].status == stop)
        {
            flag += 1;
        }
        else   //只要有一个电机未停 返回假 0
        {
            flag = 0;
        }
    }

    if (flag == MaxNumMotorVal)
    {
        return 1;      //所有电机停止了
    }
    else
    {
        return 0;     //有一电机正在运行
    }
}

//========================================================================================
//使用最高优先级外部中断 保证位置正确
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    u16  num = 0;

#if PPM_CTRL_ENABLE
    /* PPM1/PPM2 双边沿：交给解码器，不能落进下面的编码器分支 */
    if (GPIO_Pin == PPM_TH_PIN || GPIO_Pin == PPM_ST_PIN)
    {
        PPM_OnEdge(GPIO_Pin);
        return;
    }
#endif

    switch (GPIO_Pin)
    {
    case MOTOR1A_GPIO_PIN:          //MOTOR1
    case MOTOR1B_GPIO_PIN:
        num = Motor1;
        break;
    case MOTOR2A_GPIO_PIN:         //MOTOR2
    case MOTOR2B_GPIO_PIN:
        num = Motor2;
        break;
//    case MOTOR3A_GPIO_PIN:         //MOTOR3  
//    case MOTOR3B_GPIO_PIN:
//        num = Motor3;
//        break;
//    case MOTOR4A_GPIO_PIN:         //MOTOR4
//    case MOTOR4B_GPIO_PIN:
//        num = Motor4;
//        break;
//    case MOTOR5A_GPIO_PIN:         //MOTOR5
//    case MOTOR5B_GPIO_PIN:         
//        num = Motor5;
//        break;
    default:
        break;
    }

    MotorEncoder2Func(num);   //不要改动

}

//========================================================================================
void MotorEncoderIoFunc(u16 num, u16 *pData)
{

    switch (num)
    {
    case Motor1:
        if (IO_M1A)  *pData |= BIT1;   //*pData += 2;  //
        if (IO_M1B)  *pData |= BIT0;   //*pData += 1;  //
        break;
    case Motor2:
//        if (IO_M2A)  *pData |= BIT1;
//        if (IO_M2B)  *pData |= BIT0;
        break;
    case Motor3:
//        if (IO_M3A)  *pData |= BIT1;
//        if (IO_M3B)  *pData |= BIT0;
        break;
    case Motor4:
        //if (IO_M4A)  *pData |= BIT1;
        //if (IO_M4B)  *pData |= BIT0;
        break;
    case Motor5:
        //if (IO_M5A)  *pData |= BIT1;
        //if (IO_M5B)  *pData |= BIT0;
        break;

    default:
        break;
    }
}

//================================================================================================
/* 库输出的 PWM 占空比以 CyclePWMVal(period_pulse_val = 5760) 为满量程，
   方向位=1 时用 "CyclePWMVal - duty" 做反向映射；但 TIM2/TIM3 的实际 PWM
   周期是 ARR+1 = 3529 / 3001。未缩放时反向象限的 CCR 会 >= ARR，PWM1
   模式下输出恒高 -> 该相整个半周期没有驱动电流 -> 电流矢量塌陷 -> 抖动。
   这里按各轴定时器的真实周期做一次线性映射，两轴电流幅值也自动一致。
   注意：调大 set.Tao 解决不了，只会让 "5760 - duty" 更大、更接近恒高。 */
static u16 PwmScaleToTimer(u16 duty, TIM_TypeDef *tim)
{
    u32 period = (u32)tim->ARR + 1u;
    u32 scaled = ((u32)duty * period) / CyclePWMVal;
    if (scaled > period)  scaled = period;
    return (u16)scaled;
}

void MotorPwnDutyCycle(u16 num, TimeA_type *pPwm)
{
    TIM_TypeDef *tim = (num == Motor1) ? TIM2 : TIM3;

    /* CCR1 / CCR3 是两相的相电流占空比，按硬件周期缩放 */
    pPwm->DutyCCR1 = PwmScaleToTimer(pPwm->DutyCCR1, tim);
    pPwm->DutyCCR3 = PwmScaleToTimer(pPwm->DutyCCR3, tim);
#if (PH_CONTROL != 0x01)
    /* 4PWM 模式：CCR2 / CCR4 也是占空比 */
    pPwm->DutyCCR2 = PwmScaleToTimer(pPwm->DutyCCR2, tim);
    pPwm->DutyCCR4 = PwmScaleToTimer(pPwm->DutyCCR4, tim);
#else
    /* 2PWM+DIR 模式：CCR2 / CCR4 是 0/1 方向标志，不能缩放。
       三相驱动输出的 4 路都是占空比，需要一并缩放。 */
    if ((pMf+num)->MotorType == 3)
    {
        pPwm->DutyCCR2 = PwmScaleToTimer(pPwm->DutyCCR2, tim);
        pPwm->DutyCCR4 = PwmScaleToTimer(pPwm->DutyCCR4, tim);
    }
#endif
    if ((pMf+num)->MotorType == 2)
    {     
        switch (num)
        {
        case Motor5:

            break;
        case Motor4:

            break;
        case Motor3:

            break;
        case Motor2:
            
        #if  PH_CONTROL==0x01     //PH_CONTROL
            TIM3->CCR1 = pPwm->DutyCCR1;  //2相电机PWM驱动
            //TIM3->CCR2 = pPwm->DutyCCR2;
            TIM3->CCR3 = pPwm->DutyCCR3;
            //TIM3->CCR4 = pPwm->DutyCCR4;
        
            if (pPwm->DutyCCR2)
                TIM3->CCR2 = CyclePWMVal;   
            else
                TIM3->CCR2 = 0;
            if (pPwm->DutyCCR4)
                TIM3->CCR4 = CyclePWMVal;   
            else
                TIM3->CCR4 = 0;
        #else
        TIM3->CCR1 = pPwm->DutyCCR1; 
        TIM3->CCR2 = pPwm->DutyCCR2; 
        TIM3->CCR3 = pPwm->DutyCCR3; 
        TIM3->CCR4 = pPwm->DutyCCR4; 
        
        #endif
        
    //        TIMER_CH2CV(TIMER2) = (uint32_t)pPwm->DutyCCR1;
    //        TIMER_CH3CV(TIMER2) = (uint32_t)pPwm->DutyCCR3;

            break;
        case Motor1:   //period_pulse_val*
        #if  PH_CONTROL==0x01     //PH_CONTROL
            TIM2->CCR1 = pPwm->DutyCCR1;  //二相电机PWM驱动
            //TIM2->CCR2 = pPwm->DutyCCR2;
            TIM2->CCR3 = pPwm->DutyCCR3;
            //TIM2->CCR4 = pPwm->DutyCCR4;
        
            if (pPwm->DutyCCR2)
                TIM2->CCR2 = CyclePWMVal;   
            else
                TIM2->CCR2 = 0;
            if (pPwm->DutyCCR4)
                TIM2->CCR4 = CyclePWMVal;   
            else
                TIM2->CCR4 = 0;
        
    //        TIMER_CH0CV(TIMER0) = (uint32_t)pPwm->DutyCCR1;
    //        TIMER_CH1CV(TIMER0) = (uint32_t)pPwm->DutyCCR3;
        #else
        TIM2->CCR1 = pPwm->DutyCCR1;
        TIM2->CCR2 = pPwm->DutyCCR2;
        TIM2->CCR3 = pPwm->DutyCCR3;
        TIM2->CCR4 = pPwm->DutyCCR4;
        
        #endif
        
            break;
        default:
            break;
        }
    }
    else if ((pMf+num)->MotorType == 3)
    {
        switch (num)
        {
        case Motor5:

            break;
        case Motor4:

            break;
        case Motor3:

            break;
        case Motor2:
            TIM3->CCR1 = pPwm->DutyCCR1;  //三相电机PWM驱动
            TIM3->CCR2 = pPwm->DutyCCR2;
            TIM3->CCR3 = pPwm->DutyCCR3;
            TIM3->CCR4 = pPwm->DutyCCR4;


            break;
        case Motor1:   //period_pulse_val*
            TIM2->CCR1 = pPwm->DutyCCR1;  //二相电机PWM驱动
            TIM2->CCR2 = pPwm->DutyCCR2;
            TIM2->CCR3 = pPwm->DutyCCR3;
            TIM2->CCR4 = pPwm->DutyCCR4;

           
            break;
        default:
            break;
        }
    }
}

////========================================================================================
//void GpioInitFunc(void)
//{
//    rcu_periph_clock_enable(RCC_M1_P1);      //PH
//    gpio_init(GPIO_M1_P1, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, M1_P1_PIN);
//    rcu_periph_clock_enable(RCC_M1_P2);      //PH
//    gpio_init(GPIO_M1_P2, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, M1_P2_PIN);
//    
//    rcu_periph_clock_enable(RCC_M2_P1);      //PH
//    gpio_init(GPIO_M2_P1, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, M2_P1_PIN);
//    rcu_periph_clock_enable(RCC_M2_P2);      //PH
//    gpio_init(GPIO_M2_P2, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, M2_P2_PIN);
//    
//    rcu_periph_clock_enable(RCC_M3_P1);      //PH
//    gpio_init(GPIO_M3_P1, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, M3_P1_PIN);
//    rcu_periph_clock_enable(RCC_M3_P2);      //PH
//    gpio_init(GPIO_M3_P2, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, M3_P2_PIN);

//}

//========================================================================================
//1. MaxSinAddVal                 角度增量 
//2. C_Jerk1Val    C_Jerk2Val     应用层冲击力最大值
//3. Tao  及其它 结构相关参数定义  InertiaVal ==> MaxAccVal
//4. TimerVal 时基  150us = 0.00015s
void MotorInitFunc(void)
{
    static MotorIn_type set;
    u16 num=0;
    
    //GpioInitFunc();

    //--------------------------------------------------------------------------
    Flag.RstMotor = 0;                 //需要电机复位 1 
    
    for (num=0; num<MaxNumMotorVal; num++)
    {
        //如果电机配置不相同 则配置不同参数
        switch (num)
        {
        	case Motor1:
                set.MotorType = 2UL;   //2相步进电机
//                set.HTorque = 1.2f;  //N.M 力矩 1.0f*N 变速省力 增大力矩
                set.MaxAcc  = MOTOR_PROFILE_AMAX_RADS2; //1200;  //1800.00f;  //rad/s^2  最大加速度
                /* 注意：PPM 模式下这个值会被 PPM_Init() 用 PPM_MAX_RPM 覆盖，
                   只有 PPM_CTRL_ENABLE=0（TestMotorFucn 测试路径）时才真正生效。
                   两处都保留是有意的：共享 profile 不动，PPM 用自己的最高速。 */
                set.Vtarget = MOTOR_PROFILE_VMAX_RADS;  //共享 profile 100 RPM = 10.47 rad/s
                set.Jerk1   = C_Jerk1Val;    //C_Jerk1Val;    //rad/s^3    冲击力1段设置
                set.Jerk2   = C_Jerk2Val;    //C_Jerk2Val;    //rad/s^3    冲击力2段设置
                set.Journey = (s32)(200*50);  //250; //200*20-150;     //step 300*10-150;    行程设置
                set.EncoderFlag = 0U;         // 0 编码器功能关闭  1打开
                //set.OverCurrThreshold = 8.7f; //过流电流A
                set.EnPosMode = 1;        //POS MODE on
                set.Tao   = 50;   //  1--100% 转矩百分比
            
//                EN_PHA();        // MOTOR1 A B
//                EN_PHB();
            
            //     //M1 U6
            //     HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
            //     HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2);
            //     HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_3);
        		break;
        	case Motor2:
                set.MotorType = 2UL;
//                set.HTorque = 1.2f;  //N.M 力矩
                set.MaxAcc  = MOTOR_PROFILE_AMAX_RADS2;   //rad/s^2
                set.Vtarget = MOTOR_PROFILE_VMAX_RADS;   //rad/s（PPM 模式下同 Motor1，被 PPM_MAX_RPM 覆盖）
                set.Jerk1   = C_Jerk1Val;   //rad/s^3
                set.Jerk2   = C_Jerk2Val;   //rad/s^3
                set.Journey = (s32)(200*50);  //step = 300step pr
                set.EncoderFlag = 0;
                set.EnPosMode = 1;        //POS MODE on
                set.Tao   = 50;   //  1--100%
            
            //
            //     //M2 U7
            //     HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
            //     HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
            //     HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_3);
        		break;
            case Motor3:
//                set.MotorType = 2;
//                set.HTorque = 0.2f;  //N.M 力矩
//                set.MaxAcc  = 30;   //rad/s^2
//                set.Vtarget = 30;   //rad/s
//                set.Jerk1   = 15;   //rad/s^3
//                set.Jerk2   = 15;   //rad/s^3
//                set.Journey = 200*10-150;  //step
//                set.EncoderFlag = 0; 
                break;
        	default:
        		break;
        }
        
        InitAllMotorfFunc( num, &set);              //初始化所有电机参数
        //RXDData[num] = 127;                  //初始化DMX 数据 让电机 运行到中间位置
    }

//
//     //M3 U8
//     HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
//     HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
//     HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
//
//     //M4 U10
//     HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);
//     HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);
//     HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_4);
//
//     //M5 U9
//     HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
//     HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
//     HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
//
//     EN_MOTOR();                       //打开电机
//     //DIS_MOTOR();

    HAL_TIM_Base_Start(&htim1);        //启动定时器
    
    //--------------------------------------------------------------------------
}



//================================================================================================================
static void Show_Msg1(void)
{
#if DebugA >= 5

    u16 num = 0;

    num = Motor2;
    //for (num=0; num<MaxNumMotorVal; num++)
    {
        if ((pMf+num)->status != stop)
        {
            //Debug_printf("======================================>\r\n");
            Debug_printf("===>Motor->%d,", num);
            Debug_printf("it=%03d,status=%01d,mdt=%01d,",   (pMf+num)->it, (pMf+num)->status, (pMf+num)->mdt);
            Debug_printf("WillBack=%01d,", (pMf+num)->WillBackFlag);
            Debug_printf("dir=%01d,userPos=%08d,currPos=%08d,", (pMf+num)->currDir, (pMf+num)->userPos, (pMf+num)->currPos);
            Debug_printf("Encoder=%06d,", (pMf+num)->Encoder);
            Debug_printf("Vtrue(rpm)=%03d,sinadd=%04d, StopFlag=%01d,", (u16)(pMf+num)->Vtrue, (pMf+num)->angleSinAdd, (pMf+num)->StopFlag);   //(pMf+num)->SinAddVm
            //Debug_printf("t=%1.6f,t1=%1.6f,t4=%1.6f,", (pMf+num)->t, (pMf+num)->t1, (pMf+num)->t4);
            //(pMf+num)->Vtrue

            Debug_printf("\r\n");
        }
    }


#endif
}

//================================================================================================================
#if 0   //调试打印备用函数，当前未被调用
static void Show_Msg2(void)
{
#if DebugA >= 3

    u16 i;

    i = 0;
    Debug_printf ("Encoder: ");
    Debug_printf ("%05d:",(pMf+i++)->Encoder);
    Debug_printf ("%05d:",(pMf+i++)->Encoder);
    Debug_printf ("%05d:",(pMf+i++)->Encoder);
    Debug_printf ("%05d:",(pMf+i++)->Encoder);
    Debug_printf ("%05d", (pMf+i++)->Encoder);
    Debug_printf ("\r\n");


//     i = 0;
//     Debug_printf (" Out SinAdd: ");
//     Debug_printf ("%05d:",(pMf+i++)->angleSinAdd);
//     Debug_printf ("\r\n");

//     i = 0;
//     Debug_printf (" PosGap: ");
//     Debug_printf ("%05d:",(pMf+i++)->targetPosGap);  //(pMf+num)->targetPosGap
//     Debug_printf ("%05d:",(pMf+i++)->targetPosGap);
//     Debug_printf ("%05d:",(pMf+i++)->targetPosGap);
//     Debug_printf ("%05d:",(pMf+i++)->targetPosGap);
//     Debug_printf ("%05d", (pMf+i++)->targetPosGap);
//     Debug_printf ("\r\n");


#endif
}
#endif  //#if 0

//====================================================================================================
//参数显示 打印
void ShowMotorParaFunc(void)
{

    Show_Msg1();

    //Show_Msg2();

}

extern u8 RXDData[];

//===============================================================================
/* =============================================================================
 * 控制源切换
 * -----------------------------------------------------------------------------
 * 默认 MOTOR_CTRL_TEST：TestMotorFucn 统一给两轴下发目标（DMX / 测试斜坡）。
 * 进入菜单 Pan / Tilt 后，改为单独控制某一轴，TestMotorFucn 不再覆盖。
 * =============================================================================
 */
extern void MotorfAlgo_SetAxisTarget(u16 num, u16 controlData);
extern void MotorfAlgo_SetAxisTargetAbs(u16 num, s32 posStep);

volatile u8 MotorCtrlSource = MOTOR_CTRL_TEST;

void MotorSetCtrlSource(u8 src)
{
    MotorCtrlSource = src;
}



/* 退出菜单时把电机状态机清回干净停机态。
 * 只清运动积分量与标志；currPos / userPos / ControlData / Pointer / Journey
 * 以及 Vtarget / Jerk / maxAcc 等配置参数一概不动，测试激励保持不变。
 * 目的：消除菜单目标跳变留下的速度、加速度、各段时间量与反转标志残留，
 * 让退出后从 stop 态按正常七段曲线重新起步，而不是掉进自持振荡环。 */
void MotorClearMotionState(u8 num)
{
    Motorf_type *p;

    if (num >= MaxNumMotorVal)  return;
    p = pMf + num;

    p->status       = stop;
    p->mdt          = md0;
    p->StopFlag     = 1;
    p->StartFlag    = 0;
    p->WillBackFlag = 0;
    p->insufficient = 0;
    p->dir          = stop;
    p->currDir      = stop;
    p->currPosVzero = p->currPos;

    p->it           = 0;
    p->iStopTime    = 0;
    p->t            = 0;
    p->t1 = p->t2 = p->t3 = p->t4 = 0;
    p->t5 = p->t6 = p->t7 = 0;
    p->ft           = 0;

    p->angleSinAdd  = 0;
    p->lastSinAdd   = 0;
    p->posstep      = 0;
    p->incAdd       = 0;

    p->cc = 0; p->a = 0; p->Acc = 0; p->AccTrue = 0;
    p->v = 0;  p->v0 = 0; p->v1 = 0; p->v2 = 0; p->v3 = 0;
    p->Vtrue = 0; p->Vlast = 0;

    p->PosBrake     = 0;
    p->dynaPosGap   = 0;
    p->targetPosGap = p->userPos - p->currPos;
    p->userPosGap   = (p->targetPosGap >= 0) ? p->targetPosGap : -p->targetPosGap;
    p->lastPosGap   = p->targetPosGap;
    p->incPosGap    = 0;
    p->lastUserPos  = p->userPos;
    p->incUserPos   = 0;

    p->steplast = 0; p->stepadd = 0; p->stepdec = 0;
    p->LeadAngle = 0;
}
/* 取某轴当前目标，换算成菜单用的 0..255（进入菜单时用来对齐，避免跑到 0 位） */
u8 MotorGetManualPos(u8 num)
{
    if (num >= MaxNumMotorVal)  return 0;
    return (u8)(((u32)(pMf + num)->ControlData * 255u) / 65535u);
}

/* ---- 目标位置两种语义 ---- */
volatile u8  MotorPosMode[MaxNumMotorVal] = { MOTOR_POS_RATIO, MOTOR_POS_RATIO };
volatile s32 MotorAbsPos[MaxNumMotorVal];

/* 比例位置：不重复实现，直接转调既有的 MotorfAppControlFunc(num, dmxdata, vtarget)，
 * 只额外把语义切回 RATIO（0..65535 等分行程，量化约 183 微步） */
void MotorSetPosRatio(u16 num, u16 ratio, u16 vtarget)
{
    if (num >= MaxNumMotorVal)  return;

    MotorPosMode[num] = MOTOR_POS_RATIO;
    MotorfAppControlFunc(num, ratio, vtarget);
}

/* 绝对位置：直接给微步，1 微步分辨率 */
void MotorSetPosAbs(u16 num, s32 posStep)
{
    if (num >= MaxNumMotorVal)  return;

    MotorPosMode[num] = MOTOR_POS_ABS;
    MotorAbsPos[num]  = posStep;

    /* V2：立即规划该轴；MOTORF：中断里读 MotorAbsPos，这里无需动作 */
    MotorfAlgo_SetAxisTargetAbs(num, posStep);
}

s32 MotorGetPosAbs(u16 num)
{
    if (num >= MaxNumMotorVal)  return 0;
    return MotorAbsPos[num];
}

/* 菜单手动设定某轴目标：0..65535 直接对应 ControlData 全行程 */
void MotorManualSet(u8 num, u16 controlData)
{
    static u16 lastData[MaxNumMotorVal];

    if (num >= MaxNumMotorVal)  return;

    /* 注意：不要用 currPos 做"绝对位置"参考 —— 它是上电后的累积计数，
       不是绝对坐标，用它钳位会把目标一路带着走（松手也不停）。 */
    /* 与 TestMotorFucn 统一下发入口：两条路径都写 (pMf+num)->ControlData，
       MOTORF 模式下由 TIM1 中断里的 MotorfDmxControlFunc 消费。 */
    MotorfAppControlFunc(num, controlData, 1);

    /* 目标没变就不重复规划（否则菜单循环里每圈都会重算一次轨迹） */
    if (lastData[num] == controlData)  return;
    lastData[num] = controlData;

    /* 必须在这里立即规划：菜单 PanFunc/TiltFunc 是阻塞式 while 循环，
     * 会占住任务，MotorfAlgo_PlanTargets() 在菜单期间根本不会执行。
     * 只在目标真正变化时触发（上面的 lastData 已去重）。 */
    MotorfAlgo_SetAxisTarget(num, controlData);
}

#if 1

//--------------------------------------------------------
/* 诊断：本文件没有包含 LCD/菜单/RTOS 头文件，TEST_TiltFunc 里用到的这几个
   函数此前是隐式声明。为避免和 Inc/menu.h、Src/Menu/menu.h 同名冲突，
   这里就地声明，只补齐原型。 */
extern u8   ReadKey(void);
extern void Display255(u16 x, u16 y, u8 data);
extern void LCD_Clear(uint16_t Color);
extern void DisplayMenu(void);
extern void osDelay(uint32_t ticks);
#ifndef TEST_HOLD_MS
#define TEST_HOLD_MS     3000      /* 诊断：菜单停留 3 秒 */
#endif

void TEST_TiltFunc(void)
{
  #define Black          0x0000
    static u8  PanData=0;
    static u16 hold = 0;      /* 诊断：菜单停留计时，0 表示刚进入 */
	  u8 index = 0, KeyState = 0;
    //GUI_Text(8,100,"    TiltFunc OK     ",Red,Blue);
    MotorSetCtrlSource(MOTOR_CTRL_TILT);     /* 进入 Tilt：单独控制 1 轴 */
//    PanData = MotorGetManualPos(1);          /* 用当前位置对齐，避免一进菜单就跑到 0 位 */
//    MotorfAppControlFunc(1, (u16)PanData * 257u, 1);   /* 进菜单先对齐轴 1 目标 */

  while(index < 14)
  {
    KeyState = ReadKey();  //DelayJoyStick(DelayTiming[index]);
    (void)KeyState;   /* 诊断版不处理按键 */
    
    
	//TXDData[SendAddress] = PanData;   ////SendAddress = 1	 == TXDData[0];
   //MotorManualSet(1, (u16)PanData * 257u);   /* 0..255 -> 0..65535，驱动 1 轴 */
//   MotorfAppControlFunc(1, (u16)PanData * 257u, 1);  /* Tilt = 轴 1；0..255 -> 0..65535 用 257 */
	 Display255(180,20,PanData);
     osDelay(1);
     /* 诊断：原来这里无条件 index=15 只跑一圈(~30ms)。
        改成停留 TEST_HOLD_MS 毫秒，用来验证"噪声是否只在长时间占住任务时出现"。 */
     if (++hold >= TEST_HOLD_MS)
     {
         hold  = 0;
         index = 15;
     }
 
  }
	
	LCD_Clear(Black); //LCD_Clear(White);
    DisplayMenu();

  //* Nothing to execute: return 
  MotorSetCtrlSource(MOTOR_CTRL_TEST);     /* 退出 Tilt：恢复 TestMotorFucn 统一下发 */
  return;
}

/* ============================================================================
 * DDF350 PPM 解码 + 差速混控 + 低速平方限流
 * 放在本文件是为了不改动 Keil/IAR 工程文件（本 .c 已在两个工程里）。
 * ==========================================================================*/
#if PPM_CTRL_ENABLE

extern TIM_HandleTypeDef htim8;

typedef struct
{
    volatile u16 riseCnt;      /* 上升沿时刻 TIM8->CNT */
    volatile u16 widthUs;      /* 最近一次有效高电平脉宽 */
    volatile u16 periodUs;     /* 相邻两个上升沿的间隔，用于核对帧率 */
    volatile u32 edges;        /* 累计边沿数（任何一个边沿都算），用来判定中断是否进 */
    volatile u8  started;      /* 已收到过上升沿 */
    volatile u32 lastMs;       /* 最近一次有效脉宽时间 */
    volatile u16 w1;           /* 中值滤波：前 1 帧有效脉宽 */
    volatile u16 w2;           /* 中值滤波：前 2 帧有效脉宽 */
    volatile u8  wN;           /* 已累计的有效样本数(0..2) */
} PpmCh_t;

static PpmCh_t s_ppm[2];
#if !PPM_VELOCITY_CTRL
static s32     s_pos[2];
#endif
#if !PPM_VELOCITY_CTRL
static u16     s_idleCnt[2];    /* 停止保持计数，用于停稳后归零位置基准 */
#endif
static u16     s_tao[2];
static u8      s_ppmInited;

/* FreeMASTER 观察量：定义在文件作用域，确保进入 ELF 符号表 */
volatile float g_ppmThPct;
volatile float g_ppmStPct;
volatile float g_ppmLpct;
volatile float g_ppmRpct;
volatile float g_ppmTaoL;
volatile float g_ppmTaoR;
volatile u16   g_ppmUs1;
volatile u16   g_ppmUs2;
volatile u16   g_ppmPer1;    /* PPM1 上升沿间隔 us（核对帧周期用） */
volatile u16   g_ppmPer2;    /* PPM2 上升沿间隔 us */
volatile u8    g_ppmLink;
/* ---- 自检量：中断不触发时用来分清「配置没生效 / 引脚没信号」 ---- */
volatile u16   g_ppmCfg;     /* 0x03FF = EXTI+NVIC+SYSCFG 全部就位 */
volatile u16   g_ppmDuty1;   /* 轮询法测得的高电平占空比（千分比），不依赖中断 */
volatile u16   g_ppmDuty2;
volatile u32   g_ppmEdges1;  /* 中断里统计的边沿数 */
volatile u32   g_ppmEdges2;
/* ---- 位置环自检 ---- */
volatile u16   g_ppmStat0;
volatile u16   g_ppmStat1;
volatile s32   g_ppmCur0;
volatile s32   g_ppmCur1;
volatile s32   g_ppmJny0;
volatile float g_ppmVtg0;
volatile float g_ppmVtrue0;
volatile u16   g_ppmTrace[512];
volatile u16   g_ppmTraceIdx;
/* 调试直驱：非 0 时无视遥控器，用该值(-1000..+1000)当油门、转向固定 0。
   仅用于台架自检，正常使用保持 0。用 s32 独立成字，避免被相邻变量的
   32 位合并写入清掉（调试器只能按 32 位字写）。 */
volatile s32   g_ppmTestCmd;
/* 位置回绕次数：跑一会儿就"不受控"时，看这个数是否在涨 */
volatile u16   g_ppmWrap0;
volatile u16   g_ppmWrap1;

/* 把 EXTI/NVIC/SYSCFG 的实际配置读回来：全 1(0x03FF) 才说明中断链路真的就位。
   每一项对应一位，方便在 FreeMASTER 里直接看是哪一环掉了。 */
static u16 PPM_CfgSnapshot(void)
{
    u16 f = 0;

    if (EXTI->IMR  & 0x0004u)  f |= 1u << 0;                    /* line2 未屏蔽 */
    if (EXTI->IMR  & 0x0008u)  f |= 1u << 1;                    /* line3 未屏蔽 */
    if (EXTI->RTSR & 0x0004u)  f |= 1u << 2;                    /* line2 上升沿 */
    if (EXTI->FTSR & 0x0004u)  f |= 1u << 3;                    /* line2 下降沿 */
    if (EXTI->RTSR & 0x0008u)  f |= 1u << 4;                    /* line3 上升沿 */
    if (EXTI->FTSR & 0x0008u)  f |= 1u << 5;                    /* line3 下降沿 */
    if (NVIC->ISER[0] & (1u << EXTI2_IRQn)) f |= 1u << 6;       /* NVIC EXTI2 */
    if (NVIC->ISER[0] & (1u << EXTI3_IRQn)) f |= 1u << 7;       /* NVIC EXTI3 */
    if ((SYSCFG->EXTICR[0] & 0x00000F00u) == 0x00000200u) f |= 1u << 8;  /* line2 -> PC2 */
    if ((SYSCFG->EXTICR[0] & 0x0000F000u) == 0x00002000u) f |= 1u << 9;  /* line3 -> PC3 */

    return f;
}

void PPM_Init(void)
{
    GPIO_InitTypeDef gi = {0};
    u8 i;

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_TIM8_CLK_ENABLE();

    /* TIM8 已在 MX_TIM8_Init 配好 (1MHz / ARR=0xffff)，这里只确保计数在跑 */
    if (!(TIM8->CR1 & TIM_CR1_CEN))  HAL_TIM_Base_Start(&htim8);

    gi.Pin   = PPM_TH_PIN | PPM_ST_PIN;
    gi.Mode  = GPIO_MODE_IT_RISING_FALLING;
    gi.Pull  = GPIO_PULLUP;
    gi.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(PPM_GPIO_PORT, &gi);

    /* 优先级 0（最高，高于 SysTick 的 1）：ISR 入口用 TIM8->CNT 读时间戳，
       若被 SysTick/串口等抢占，读到的 now 会晚几~十几 us，脉宽就带上抖动，
       解码后的杆量跟着跳（转向时表现为内侧轮跑一下停一下）。ISR 内不调用
       任何 RTOS API，可以放在最高优先级。 */
    HAL_NVIC_SetPriority(EXTI2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI2_IRQn);
    HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);

    /* ---- PPM 轴初始化 ---------------------------------------------------
       公共部分：Journey / 最高速 / ACC / JERK；
       控制方式由 PPM_VELOCITY_CTRL 选：
         1 = 速度模式（EnPosMode=0，库内 SpeedMode 接管，只给 Vtarget）
         0 = 绝对位置模式（基准点设在 PPM_POS_START，目标与当前位置重合） */
    for (i = 0; i < MaxNumMotorVal; i++)
    {
        s_tao[i] = PPM_TAO_MIN;
#if !PPM_VELOCITY_CTRL
        s_pos[i] = PPM_POS_START;
#endif

        /* 连续旋转不需要真实行程：Journey 放大到 PPM_VIRT_JOURNEY(200000)，
           坐标范围 = MicroStepVal(2000)*200000 = 4e8 微步，270 RPM 下约 74 秒
           才碰到边界，正常试车触发不到回绕（回绕仅作安全网）。 */
        (pMf + i)->Journey     = PPM_VIRT_JOURNEY;

        /* PPM 模式的最高轮速：直接改库的目标速度，不动 set.Vtarget，
           免得连带改掉 TestMotorFucn 的测试斜坡（共享 profile 保持 100 RPM）。 */
        (pMf + i)->VSetTarget = (DataTypeMf)(PPM_MAX_RPM * MOTOR_PROFILE_RPM2RADS);

        /* ACC / JERK 也做成 PPM 专用（默认值与共享 profile 相同，行为不变）。
           注意 maxAccHard 必须跟着一起设：刹车距离判据用的是它，
           只改 maxAcc 会让"来不来得及减速"的判断和实际加减速能力不一致。 */
        (pMf + i)->maxAcc     = (DataTypeMf)(PPM_ACC_RPMS  * MOTOR_PROFILE_RPM2RADS);
        (pMf + i)->maxAccHard = (pMf + i)->maxAcc;
        (pMf + i)->Jerk1Max   = (DataTypeMf)(PPM_JERK_RPMS2 * MOTOR_PROFILE_RPM2RADS);
        (pMf + i)->Jerk2Max   = (pMf + i)->Jerk1Max;
        (pMf + i)->Jerk1In    = (pMf + i)->Jerk1Max;
        (pMf + i)->Jerk2In    = (pMf + i)->Jerk2Max;

        /* Vtrue 显示符号：乘上安装方向后，前进时左右轮 Vtrue 同为正、后退同为负
           （背对背电机电气方向本来相反，不映射的话前进会一正一负） */
        (pMf + i)->VtrueSign = (i == 0) ? (DataTypeMf)PPM_DIR_M1 : (DataTypeMf)PPM_DIR_M2;

#if PPM_VELOCITY_CTRL
        /* 速度模式：EnPosMode=0，初始目标速度 0，由库 SpeedMode 接管 */
        MotorfSpeedControlFunc(i, 0.0f);
#else
        (pMf + i)->currPos    = s_pos[i];
        (pMf + i)->userPos    = s_pos[i];
        (pMf + i)->lastUserPos = s_pos[i];
        (pMf + i)->userPosGap = 0;

        /* 绝对位置模式会跳过 MotorfDmxControlFunc()，那里才把 VSetTarget /
           Jerk*Max 拷进 Vtarget / Jerk*In。不补种的话 Vtarget 恒为 0，
           速度曲线输出 0 —— 目标在变但电机不动。这里无条件种一次。 */
        (pMf + i)->Vtarget = (pMf + i)->VSetTarget;

        MotorfControlFunc(i, s_pos[i]);
#endif
    }
    s_ppmInited = 1;
}

/* ============================ 速度模式控制接口 ============================
   把指定轴切到速度模式（EnPosMode=0）并给目标速度 vtarget（rad/s，正=cw，负=ccw）。
   库内（SpeedMode.c + MotorfLegacy_TimerTick）每拍：
       Vcurr/Accel 从 v/a 回填 → MotorSpeedStartBrakeFunc 算状态与 t1..t7
       → DriverSpeedCurvesFunc 推进 7 段速度曲线 → angleSinAdd → PWM。
   ACC/JERK 用 PPM_Init 设好的 maxAccHard / Jerk*Max。 */
u16 MotorfSpeedControlFunc(u16 num, float vtarget)
{
    Motorf_type *p = pMf + num;

    if (p->EnPosMode)                  /* 位置模式 -> 速度模式：清掉位置环状态 */
    {
        p->EnPosMode = 0;
        p->userPos   = p->currPos;
        p->status    = stop;
        p->mdt       = md0;
        p->a         = 0.0f;
        p->v0        = C_VminVal;
        p->Vcurr     = 0.0f;
        p->Accel     = 0.0f;
        p->WillBackFlag   = 0;
        p->s32lastVtarget = 0;
    }

    p->Vtarget = (DataTypeMf)vtarget;
    p->Jerk1In = p->Jerk1Max;
    p->Jerk2In = p->Jerk2Max;

    return 0;
}

void PPM_OnEdge(uint16_t pin)
{
    PpmCh_t *c;
    u16 now = (u16)TIM8->CNT;

    if (pin == PPM_TH_PIN)      c = &s_ppm[0];
    else if (pin == PPM_ST_PIN) c = &s_ppm[1];
    else return;

    c->edges++;                                 /* 只要中断进来就先记一笔 */

    if (HAL_GPIO_ReadPin(PPM_GPIO_PORT, pin) != GPIO_PIN_RESET)
    {
        /* 上升沿：先算与上一个上升沿的间隔（帧周期），再记录本次时刻 */
        if (c->started)  c->periodUs = (u16)(now - c->riseCnt);
        else             c->started = 1;
        c->riseCnt = now;
    }
    else
    {
        u16 w = (u16)(now - c->riseCnt);        /* u16 减法自动处理 65.5ms 回绕 */
        if (w >= (PPM_US_MIN - PPM_US_MARGIN) &&
            w <= (PPM_US_MAX + PPM_US_MARGIN))
        {
            /* 3 帧中值滤波：剔除单帧脉宽尖峰（边沿竞争/抢占造成的错读），
               真实摇杆变化延迟最多 1 帧(15ms)，手感无感。 */
            u16 med = w;
            if (c->wN == 0u)
            {
                c->w1 = w;  c->w2 = w;  c->wN = 1u;
            }
            else if (c->wN == 1u)
            {
                c->w2 = w;  c->wN = 2u;  med = c->w1;
            }
            else
            {
                u16 a = c->w1, b = c->w2;
                if ((a <= b && b <= w) || (w <= b && b <= a))        med = b;
                else if ((b <= a && a <= w) || (w <= a && a <= b))   med = a;
                else                                                  med = w;
                c->w1 = b;
                c->w2 = w;
            }
            c->widthUs = med;
            c->lastMs  = HAL_GetTick();
        }
    }
}

u16 PPM_GetRawUs(u8 ch)
{
    return (ch < 2) ? s_ppm[ch].widthUs : PPM_US_MID;
}

u8 PPM_IsLinked(void)
{
    u32 t = HAL_GetTick();
    return (u8)((t - s_ppm[0].lastMs <= PPM_TIMEOUT_MS) &&
                (t - s_ppm[1].lastMs <= PPM_TIMEOUT_MS));
}

/* 脉宽 -> -1000..+1000，带中位死区 */
static s16 PPM_Normalise(u16 us)
{
    s32 d = (s32)us - PPM_US_MID;
    if (d > -PPM_DEADBAND_US && d < PPM_DEADBAND_US) return 0;
    if (d >  500) d =  500;
    if (d < -500) d = -500;
    return (s16)(d * 2);                        /* +-500us -> +-1000 */
}

/* 单轮指令死区 + 滞环：打舵时内侧轮指令可能沿混控斜坡在 0 附近抖动/反复过零，
   SpeedMode 每过一次零都要减速到 0 再反向启动，表现为「跑一下停一下」。
   这里对小指令做个带滞环的死区：
     - 从 0 起步，或从 + 翻到 - 时，|cmd| 必须 >= PPM_WHEEL_START_CMD 才放行
     - 已经在转，只要 |cmd| >= PPM_WHEEL_STOP_CMD 就保持（允许低速细调）
   信号彻底回中就立即归 0，不影响松杆停机。 */
static s16 s_lastWheelCmd[2];

static s16 PPM_WheelDeadband(s16 cmd, u8 i)
{
    s16 mag  = (cmd < 0) ? (s16)(-cmd) : cmd;
    s16 prev = s_lastWheelCmd[i];
    s16 need = PPM_WHEEL_STOP_CMD;

    if (prev == 0 || ((cmd > 0) != (prev > 0)))   /* 静止起步 / 过零换向 */
        need = PPM_WHEEL_START_CMD;

    if (mag < need)  cmd = 0;
    s_lastWheelCmd[i] = cmd;
    return cmd;
}

/* 把一段行程归零：所有绝对位置量一起搬到基准点，正弦相位 Pointer 不动
   （Pointer 是库自己按 angleSinAdd 累加的，跟 currPos 无关）。
   效果等价于「停车时把当前位置和目标位置清 0」，但位置环看不到一次大跳变，
   不会像直接写 0 那样被判成"操作者突然反向打满"而刹车。 */
#if !PPM_VELOCITY_CTRL
static void PPM_ResetPos(u8 i)
{
    Motorf_type *p = pMf + i;

    s_pos[i]        = PPM_POS_START;
    p->currPos      = PPM_POS_START;
    p->userPos      = PPM_POS_START;
    p->lastUserPos  = PPM_POS_START;
    p->currPosVzero = PPM_POS_START;
    p->userPosGap   = 0;
    p->lastPosGap   = 0;
}
#endif

/* 目标位置接近窗口边界时整体平移坐标系（等价于「行程快满就清零」，但位置环
   看不到跳变）。
   要点：凡是「绝对位置量」都必须一起平移，否则节拍里的 incUserPos = userPos -
   lastUserPos 会看到 2e8 的假跳变，把它当成人突然反向打满 → 刹车/反转，
   表现就是「跑一会儿就不受控」。userPosGap / lastPosGap 是差值，不用动。 */
#if !PPM_VELOCITY_CTRL
static void PPM_WrapIfNeeded(u8 i)
{
    Motorf_type *p = pMf + i;
    s32 d = 0;

    if      (s_pos[i] > PPM_POS_WRAP_HI) d =  PPM_POS_WRAP_SPAN;
    else if (s_pos[i] < PPM_POS_WRAP_LO) d = -PPM_POS_WRAP_SPAN;
    if (d == 0) return;

    s_pos[i]        -= d;
    p->currPos      -= d;
    p->userPos      -= d;          /* 目标位置一起搬，不能只改 s_pos */
    p->currPosVzero -= d;
    p->lastUserPos  -= d;          /* 关键：别让 incUserPos 跳变 */
    p->userPosGap    = p->userPos - p->currPos;

    if (i == 0)  g_ppmWrap0++;
    else         g_ppmWrap1++;
}
#endif

/* 低速平方降流：I = MIN + (MAX-MIN)*(v/VREF)^2 ；停机用独立保持电流 */
static void PPM_UpdateCurrent(void)
{
    u8 i;
    for (i = 0; i < MaxNumMotorVal; i++)
    {
        Motorf_type *p = pMf + i;
        s32  v = p->angleSinAdd;
        u16  target;
        float r;

        if (v < 0) v = -v;
        r = (float)v / (float)PPM_TAO_VREF;
        if (r > 1.0f) r = 1.0f;

        if (p->status == stop)
            target = PPM_TAO_HOLD;
        else
        {
            target = (u16)(PPM_TAO_MIN +
                    (PPM_TAO_MAX - PPM_TAO_MIN) * r * r);
            /* 地板：运行电流不低于保持电流。平方曲线在低速段只剩 20~30%，
               比静止时的 HOLD(45%) 还小 —— 起步/转向内侧轮/原地转刚一动就
               掉电流，扭矩反而比停着时低，表现为低速不走、转向堵转。 */
            if (target < PPM_TAO_HOLD)  target = PPM_TAO_HOLD;
        }

        s_tao[i] = (u16)(((u32)s_tao[i] * (PPM_TAO_SMOOTH - 1) + target)
                         / PPM_TAO_SMOOTH);
        p->taoPercent = s_tao[i];

        if (i == 0)  g_ppmTaoL = (float)s_tao[i];
        else         g_ppmTaoR = (float)s_tao[i];
    }
}



//==============================================================================
void PPM_CtrlTask1ms(void)
{
    s16 th, st, l, r;
    u8  i;
    static u16 hiCnt[2];
    static u16 smpCnt;
    
    
    if (++iTimeTask0 > 100)  iTimeTask0 = 0;

    if (!s_ppmInited)  PPM_Init();

    /* 配置自检 + 轮询法占空比：不依赖中断，用来判断信号到底有没有到引脚。
       若 g_ppmEdges 一直是 0 但 g_ppmDuty 在 100 上下跳动 —— 信号到了、中断没进；
       若 g_ppmDuty 恒为 0 或 1000 —— 引脚上没有信号（查接线/引脚）。 */
    g_ppmCfg = PPM_CfgSnapshot();
    if (HAL_GPIO_ReadPin(PPM_GPIO_PORT, PPM_TH_PIN) != GPIO_PIN_RESET) hiCnt[0]++;
    if (HAL_GPIO_ReadPin(PPM_GPIO_PORT, PPM_ST_PIN) != GPIO_PIN_RESET) hiCnt[1]++;
    if (++smpCnt >= 500)
    {
        g_ppmDuty1 = (u16)(((u32)hiCnt[0] * 1000u) / smpCnt);
        g_ppmDuty2 = (u16)(((u32)hiCnt[1] * 1000u) / smpCnt);
        hiCnt[0] = hiCnt[1] = 0;
        smpCnt = 0;
    }

    /* FreeMASTER 观察量：原始脉宽、帧周期、边沿数与链路状态 */
    g_ppmEdges1 = s_ppm[0].edges;
    g_ppmEdges2 = s_ppm[1].edges;
    g_ppmUs1  = s_ppm[0].widthUs;
    g_ppmUs2  = s_ppm[1].widthUs;
    g_ppmPer1 = s_ppm[0].periodUs;
    g_ppmPer2 = s_ppm[1].periodUs;
    g_ppmLink = PPM_IsLinked() ? 1u : 0u;

    if (!g_ppmLink)
    {
        th = 0; st = 0;                 /* 失控保护：目标不再前进，电机自然减速停 */
    }
    else
    {
        th = PPM_Normalise(s_ppm[0].widthUs);   /* PPM1 油门 */
        st = PPM_Normalise(s_ppm[1].widthUs);   /* PPM2 转向 */
    }

    /* 台架直驱注入：非 0 时改用该值当油门，转向 0（仅调试用） */
    if (g_ppmTestCmd != 0)
    {
        th = (s16)g_ppmTestCmd;
        st = 0;
    }

#if PPM_STEER_ONLY_BOOST
    /* 转向混控：原地一正一反，行驶中只加速外侧 -------------------------------
       两种行为按油门大小连续过渡，切换点不顿：
         |th| 很小（原地打舵）-> 对称差速，一正一反，绕车体中心原地转
         |th| 够大（行驶中）  -> 只加速外侧，内侧保持基础速度，车不减速
       drag 是「内侧要让出多少」：原地时 = |st|（让到反方向，形成一正一反），
       油门越大让得越少，|th| ≥ PPM_PIVOT_RAMP 时完全不让。

       ★ 关键：外侧轮的叠加方向必须跟「油门方向」走，不能跟 st 的符号走。
         前进(th>0)时外侧更快 = th + |st|；倒车(th<0)时外侧更负 = th - |st|。
         这里用 dirTh 统一，th=0 时按前进处理。
         否则 st>0 和 st<0 会算出同一组 l/r（左右舵效果相同），
         表现就是「左右转两台电机始终一个方向」。 */
    {
        s16 stMag = (st < 0) ? (s16)(-st) : st;
        s16 ath   = (th < 0) ? (s16)(-th) : th;
        s32 dirTh = (th < 0) ? -1 : 1;      /* 油门方向，th=0 时算前进 */
        s32 drag  = 0;
        s32 out, inn;
        s32 stEff;

        /* 转向差速增益：只加速外侧时差速量只有对称差速的一半，乘 PPM_STEER_GAIN%
           把打舵力度补回来（上限仍是满量程 1000，原地转两侧对称）。 */
        stEff = (s32)stMag * (s32)PPM_STEER_GAIN / 100;
        if (stEff > 1000)  stEff = 1000;

        if (ath < (s16)PPM_PIVOT_RAMP)
            drag = stEff * (s32)((s16)PPM_PIVOT_RAMP - ath) / (s32)PPM_PIVOT_RAMP;

        out = (s32)th + dirTh * stEff;          /* 外侧轮：在油门方向上再加一档 */
        inn = (s32)th - drag;                   /* 内侧轮：原地时让到反方向 */

        if (out > 1000)                         /* 前进方向顶到满速 */
        {
            inn -= (out - 1000);                /* 溢出量从内侧扣，差速不丢 */
            out  = 1000;
        }
        else if (out < -1000)                   /* 倒车方向顶到满速 */
        {
            inn -= (out + 1000);
            out  = -1000;
        }

        /* st>0 = 右转 -> 左轮是外侧；st<0 = 左转 -> 右轮是外侧 */
        if (st >= 0) { l = (s16)out; r = (s16)inn; }
        else         { l = (s16)inn; r = (s16)out; }
    }
#else
    /* 传统对称差速：左轮 = 油门+转向，右轮 = 油门-转向，打舵必然减速 */
    l = th + st;
    r = th - st;
#endif

    /* 等比缩放限幅（对称差速时才会触发）：超出 100% 按最大轴整体缩回，
       保证 |l|、|r| 都不超 100%，又不破坏左右轮速度比例。 */
    {
        s16 aL = (l < 0) ? (s16)(-l) : l;
        s16 aR = (r < 0) ? (s16)(-r) : r;
        s16 aM = (aL > aR) ? aL : aR;
        if (aM > 1000)
        {
            l = (s16)((s32)l * 1000 / aM);
            r = (s16)((s32)r * 1000 / aM);
        }
    }

    /* 单轮指令滞环：抑制转向时内侧轮在 0 附近抖动导致的跑停抖动 */
    l = PPM_WheelDeadband(l, 0);
    r = PPM_WheelDeadband(r, 1);

    /* 归一化量 -1000..+1000 -> 百分比 -100.0%..+100.0% */
    g_ppmThPct = (float)th / 10.0f;
    g_ppmStPct = (float)st / 10.0f;
    g_ppmLpct  = (float)l  / 10.0f;
    g_ppmRpct  = (float)r  / 10.0f;

#if PPM_VELOCITY_CTRL
    /* ---- 速度模式：l/r(-1000..+1000) -> 目标速度 rad/s -> MotorfSpeedControlFunc ----
       前进/后退 = 目标速度符号；转向 = 左右速度差（由上面混控算好）。
       库内 SpeedMode 只控速度：不再需要位置目标 / LEAD / 停车归零。 */
    for (i = 0; i < MaxNumMotorVal; i++)
    {
        s32   cmd = (i == 0) ? (s32)(PPM_DIR_M1 * (s32)l)
                             : (s32)(PPM_DIR_M2 * (s32)r);
        float vtg = (float)cmd / 1000.0f
                  * (float)(PPM_MAX_RPM * MOTOR_PROFILE_RPM2RADS);

        MotorfSpeedControlFunc(i, vtg);
    }
#else
    for (i = 0; i < MaxNumMotorVal; i++)
    {
        Motorf_type *p   = pMf + i;
        /* 左右电机背对背安装：前进时一台正转、一台反转。
           l/r 是「轮子前进方向」的速度，这里再乘安装方向得到电机指令。 */
        s32   cmd = (i == 0) ? (s32)(PPM_DIR_M1 * (s32)l)
                             : (s32)(PPM_DIR_M2 * (s32)r);
        s8    sgn = (cmd > 0) ? 1 : ((cmd < 0) ? -1 : 0);

        if (sgn == 0)
        {
            /* 松杆/停止：目标 = 当前位置，库按 maxAcc 自己刹车 */
            s_pos[i] = p->currPos;

            /* 停稳后把整段行程归零，等于每次停车都重新开一段循环：
               绝对位置不会越跑越大，位置环也从干净状态起步。这就是
               「停止时把当前位置和目标位置清 0」的等效实现 —— 但不直接
               写 0，而是把 currPos/userPos/lastUserPos 一起搬到基准点，
               基准点是 MicroStepVal 的整数倍，正弦相位不受影响
               （Pointer 由库自己按 angleSinAdd 累加，本来就不看 currPos）。 */
            if (p->status == stop)
            {
                if (++s_idleCnt[i] >= PPM_IDLE_RESET_MS)
                {
                    s_idleCnt[i] = 0;
                    PPM_ResetPos(i);
                }
            }
            else
            {
                s_idleCnt[i] = 0;
            }
        }
        else
        {
            s_idleCnt[i] = 0;

            /* 目标位置始终跟住「当前位置 + LEAD」，而不是每拍累加 dpos：
               小杆量时 dpos 很小，攒不够 LEAD 库会判「已到位」而走走停停；
               直接跟住就不会有这个问题，车速完全由 Vtarget 决定。 */
            s_pos[i] = p->currPos + (s32)sgn * (s32)PPM_LEAD;
        }

        /* 位置模式里车速由 Vtarget 决定：按杆量线性给期望速度。
           Vtarget / Jerk*In 库只在 MotorfDmxControlFunc() 里赋值，而绝对位置
           模式会跳过它，所以必须在这里自己维护。 */
        if (sgn != 0)
        {
            float s = (float)((cmd < 0) ? -cmd : cmd) / 1000.0f;
            if (s < 0.05f)  s = 0.05f;              /* 起步别给 0，否则不加速 */
            p->Vtarget = p->VSetTarget * s;
            p->Jerk1In = p->Jerk1Max;
            p->Jerk2In = p->Jerk2Max;
        }
        else if (p->status == stop)
        {
            p->Vtarget = p->VSetTarget;
            p->Jerk1In = p->Jerk1Max;
            p->Jerk2In = p->Jerk2Max;
        }

        PPM_WrapIfNeeded(i);
        MotorfControlFunc(i, s_pos[i]);
    }
#endif

    /* 位置环自检：电机不动时先看 status 是否卡在非 stop、currPos 有没有变化 */
    g_ppmStat0 = (u16)(pMf + 0)->status;
    g_ppmStat1 = (u16)(pMf + 1)->status;
    g_ppmCur0  = (pMf + 0)->currPos;
    g_ppmCur1  = (pMf + 1)->currPos;
    g_ppmJny0  = (pMf + 0)->Journey;
    g_ppmVtg0  = (float)(pMf + 0)->Vtarget;
    g_ppmVtrue0 = (float)(pMf + 0)->Vtrue;
    {
        /* 调试波形：油门从非零回到 0 的那一刻起，线性记录 512 点 @2ms（1.024s），
           录满冻结（不再覆盖），方便 ST-LINK 事后读回看减速曲线。 */
        static u8  s_trDiv, s_rec, s_wasGo;
        static u16 s_recN;
        if (g_ppmTestCmd != 0)
        {
            s_wasGo = 1; s_rec = 0; s_recN = 0;
        }
        else if (s_wasGo)
        {
            s_wasGo = 0; s_rec = 1; s_recN = 0;
        }
        if (s_rec && ((++s_trDiv & 1u) == 0u))
        {
            u16 val = (u16)(s16)(g_ppmVtrue0 * 10.0f);   /* 有符号 s16 (Vtrue×10)，正=cw 负=ccw */
            g_ppmTrace[s_recN] = val;
            if (++s_recN >= 512u) { s_rec = 0; }
            g_ppmTraceIdx = s_recN;
        }
    }

    PPM_UpdateCurrent();
}
#endif  /* PPM_CTRL_ENABLE */

void TestMotorFucn(void)   //test?
{
     static u16 iTimes = 0; 
     static u16 PositionRun;

     /* ---- 目标去重（关键修复）------------------------------------------
        本函数由 StartDefaultTask 每 osDelay(1) ≈ 1ms 调用一次，而 PositionRun
        在 runTimesVal(5000) 拍内保持不变；默认 MOTOR_ALGO_SEL = MOTOR_ALGO_MOTORF
        时 MotorfAlgo_PlanTargets() 是空实现，没有任何节流。
        每拍都调 MotorfAppControlFunc() 会把同一个目标反复重新规划，轨迹时间
        被反复归零、起点速度取 0，速度永远建不起来 —— 两轴表现为原地抖动。
        依据：MotorManualSet() 里的 lastData[] 去重注释，以及 motorf_algo_if.c
        中 V2_TARGET_DEADBAND / V2_REPLAN_MIN_TICKS 对同一问题的说明。
        只在目标真正变化时下发，让电机有完整时间跑完加减速曲线。 */
     static u16 lastTarget[MaxNumMotorVal];
     static u8  needRefresh = 1;      /* 上电 / 退出菜单后强制重发一次 */

     /* 菜单正在手动控制某个轴时，不要用统一目标把它覆盖掉 */
     if (MotorCtrlSource != MOTOR_CTRL_TEST)
     {
         needRefresh = 1;              /* 恢复 TEST 后两轴重新对齐统一目标 */
         return;
     }
     static  u16 RunMotorMode = 1;      
     static  u8  menuDone = 0;   /* 诊断：菜单只自动进一次，用来区分"只在菜单里响"和"退出后一直响" */
     
        
      //delayms(100);
#if 1  
      static u16 i = 0; 
      
      static  u16   runTimesVal= 5000;   
      static u16 PositionInc  = 10;
      
      
      
      
      
      if (++iTimeTask0 > 100)  iTimeTask0 = 0;
      
      

      
      if (needRefresh || PositionRun != lastTarget[0])
      {
          MotorfAppControlFunc(0, PositionRun, 1);
          lastTarget[0] = PositionRun;
      }
      if (needRefresh || PositionRun != lastTarget[1])
      {
          MotorfAppControlFunc(1, PositionRun, 1);
          lastTarget[1] = PositionRun;
      }
      needRefresh = 0;
      
     if (RunMotorMode)
    {
      if (++i == 1)
      {
         PositionRun = 0xffff;
      }
      else if (i == runTimesVal)
      {
         PositionRun = 0;
      }
      else if (i == runTimesVal*2)
      {
         i = 0;
         if (!menuDone)      /* 诊断：只跑第一次 */
         {
             menuDone = 1;
//             TEST_TiltFunc();
         }
      }
    }
    else
    {      
        PositionRun += PositionInc;
    }
#else    

      PositionRun = (RXDData[0]<<8) | RXDData[1];
      
      MotorfAppControlFunc(0, PositionRun, 210);   //0-300
      MotorfAppControlFunc(1, PositionRun, 210); 
      
#endif
      
      
      if (++iTimes >= 1000)  //1000ms
      {
          iTimes = 0;
          
          //ShowMotorParaFunc();
          
          
//          
//          if (!(pMf+Motor2)->EnPosMode)
//          {             
//              if ((pMf+Motor2)->currPos/MicroStepVal/StepPerRoundVal > 10)   //speed mode
//              {
//                (pMf+Motor2)->currPos = 0;
//              }
//          }
      }
}
#endif




//====================================================================================================


