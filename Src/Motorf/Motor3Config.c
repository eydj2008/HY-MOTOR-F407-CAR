#include "main.h"    //单片机选这个
//#include "stm32f4xx_hal.h"
#include "motor.h"
#include "motor3.h"
#include "hardware.h"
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
                set.Vtarget = MOTOR_PROFILE_VMAX_RADS;  //1200rpm/9.55=rad  MaxVtargetVal; //30 rad/s  = 286 RPM    最高速度设置   MaxVtargetVal==35.0
                set.Jerk1   = C_Jerk1Val;    //C_Jerk1Val;    //rad/s^3    冲击力1段设置
                set.Jerk2   = C_Jerk2Val;    //C_Jerk2Val;    //rad/s^3    冲击力2段设置
                set.Journey = (s32)(200*10.0F);  //250; //200*20-150;     //step 300*10-150;    行程设置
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
                set.Vtarget = MOTOR_PROFILE_VMAX_RADS;   //rad/s
                set.Jerk1   = C_Jerk1Val;   //rad/s^3
                set.Jerk2   = C_Jerk2Val;   //rad/s^3
                set.Journey = (s32)(300*20);  //step = 300step pr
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
      static u16 iTimeTask0 = 0; 
      static  u16   runTimesVal= 5000;   
      static u16 PositionInc  = 10;
      
      iTimeTask0++;
      
      

      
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


