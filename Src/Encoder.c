/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"
#include "hardware.h"
#include "motorf.h"


void MotorEncoder2Func(u16 num);

//========================================================================================
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    u16  num = 0;

    switch (GPIO_Pin)
    {
    case GPIO_PIN_6:          //MOTOR2
    case GPIO_PIN_7:
        num = Motor2;
        break;
    case GPIO_PIN_8:          //MOTOR3
    case GPIO_PIN_9:
        num = Motor3;
        break;
    case GPIO_PIN_10:         //MOTOR4      //HD150  PD10 PD11
    case GPIO_PIN_11:
        num = Motor5;
        break;
    case GPIO_PIN_12:         //MOTOR1
    case GPIO_PIN_13:
        num = Motor1;
        break;
    case GPIO_PIN_14:         //MOTOR5  二个IO 共用了外部中断  不能同时使用 NG  暂时只用MOTOR5有用
    case GPIO_PIN_15:         //PC14 PC15
        num = Motor4;
        break;
    default:
        break;
    }

    MotorEncoder2Func(num);

}


////========================================================================================
//void MotorEncoderIoFunc(u16 num, u16 *pData)
//{
//     switch (num)
//     {
//     	case Motor1:
//               if (IO_M1A)  *pData |= BIT1;   //*pData += 2;  //
//               if (IO_M1B)  *pData |= BIT0;   //*pData += 1;  //
//     		break;
//     	case Motor2:
//               if (IO_M2A)  *pData |= BIT1;
//               if (IO_M2B)  *pData |= BIT0;
//     		break;
//          case Motor3:
//               if (IO_M3A)  *pData |= BIT1;
//               if (IO_M3B)  *pData |= BIT0;
//     		break;
//     	case Motor4:
//               if (IO_M4A)  *pData |= BIT1;
//               if (IO_M4B)  *pData |= BIT0;
//     		break;
//          case Motor5:
//               if (IO_M5A)  *pData |= BIT1;
//               if (IO_M5B)  *pData |= BIT0;
//     		break;

//     	default:
//     		break;
//     }
//}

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
        if (IO_M2A)  *pData |= BIT1;
        if (IO_M2B)  *pData |= BIT0;
        break;
    case Motor3:
        if (IO_M3A)  *pData |= BIT1;
        if (IO_M3B)  *pData |= BIT0;
        break;
    case Motor4:
        if (IO_M4A)  *pData |= BIT1;
        if (IO_M4B)  *pData |= BIT0;
        break;
    case Motor5:
        if (IO_M5A)  *pData |= BIT1;
        if (IO_M5B)  *pData |= BIT0;
        break;

    default:
        break;
    }
}

//     switch (i)
//     {
//     	case Motor1:
//               if (IO_M1A)  encoder_now[i] |= BIT1;   //*pData += 2;  //
//               if (IO_M1B)  encoder_now[i] |= BIT0;   //*pData += 1;  //
//     		break;
//     	case Motor2:
//               if (IO_M2A)  encoder_now[i] |= BIT1;
//               if (IO_M2B)  encoder_now[i] |= BIT0;
//     		break;
//          case Motor3:
//               if (IO_M3A)  encoder_now[i] |= BIT1;
//               if (IO_M3B)  encoder_now[i] |= BIT0;
//     		break;
//     	case Motor4:
//               if (IO_M4A)  encoder_now[i] |= BIT1;
//               if (IO_M4B)  encoder_now[i] |= BIT0;
//     		break;
//          case Motor5:
//               if (IO_M5A)  encoder_now[i] |= BIT1;
//               if (IO_M5B)  encoder_now[i] |= BIT0;
//     		break;

//     	default:
//     		break;
//     }


//正交编码器 原理    volatile
//核心:  A B 必须是相差90度的 脉冲波形
//如果A B单独变化 则为干扰
#if  1
void MotorEncoder2Func(u16 num)                //可以将四倍频原理 的二个状态 改成四个状态 来散转 提高可靠性
{
    static u16   encoder_now[MaxNumMotorVal];
    //static u16   encoder_filter[MaxNumMotorVal];
    //volatile u16 iGPIO[MaxNumMotorVal]={0,0,0,0,0};


    {
        encoder_now[num] <<= 2;                                //左移二位 用于保存上一次的状态  二进制比较好理解 0x0000 0011B

#if   1
        MotorEncoderIoFunc(num, &encoder_now[num]);      //简单滤波算法
#else
        while(iGPIO[num] < 2)                            //如果一直干扰 会死循环
        {
            MotorEncoderIoFunc(num, &encoder_now[num]);

            if (encoder_now[num] == encoder_filter[num])
                iGPIO[num]++;
            else
                iGPIO[num] = 0;

            encoder_filter[num] = encoder_now[num];
        }
#endif
        {
            switch (encoder_now[num]&0x0f)
            {
            case 2:
            case 4:
            case 11:
            case 13:
                (pMf+num)->Encoder ++;                        //脉冲数增加
                break;
            case 1:
            case 7:
            case 8:
            case 14:
                (pMf+num)->Encoder --;                        //脉冲数减少
                break;
            default:     //其他状态为错误，或抖动， 计数值不加减
                break;
            }
        }
    }
}


//========================================================================================
//本程序  采用 AAA编码器四倍频电路的单片机高速算法设计_王子博.pdf 理论
// volatile
void MotorEncoderFunc(void)
{
    static          u16 i,
                    encoder_now[MaxNumMotorVal],
                    encoder_filter[MaxNumMotorVal];

    volatile u16 iGPIO[MaxNumMotorVal];

    for (i=0; i<MaxNumMotorVal; i++)
    {
        encoder_now[i] <<= 2;                        //左称二位 保存上一次 A B 位

        while(iGPIO[i] < 2)                        //如果一直干扰 会死循环
        {
            MotorEncoderIoFunc(i, &encoder_now[i]);

            if (encoder_now[i] == encoder_filter[i])
                iGPIO[i]++;
            else
                iGPIO[i] = 0;

            encoder_filter[i] = encoder_now[i];
        }

        //MotorEncoderIoFunc(i, &encoder_now[i]);

        switch (encoder_now[i]&0x0f)
        {
        case 2:
        case 4:
        case 11:
        case 13:
            (pMf+i)->Encoder ++;                        //脉冲数增加
            break;
        case 1:
        case 7:
        case 8:
        case 14:
            (pMf+i)->Encoder --;                        //脉冲数减少
            break;
        default:     //其他状态为错误，或抖动， 计数值不加减
            break;
        }

    }
}
#else
//单独的
void MotorEncoderFunc(void)
{
    static u16 temp[MaxNumMotorVal];


    //1------------------------------------------------------------
    temp[0] <<= 2;
    if (IO_M1A)  temp[0] += 2;
    if (IO_M1B)  temp[0] += 1;

    switch (temp[1]&0x0f)
    {
    case 2:
    case 4:
    case 11:
    case 13:
        (pMf+0)->Encoder ++;                        //脉冲数增加
        break;
    case 1:
    case 7:
    case 8:
    case 14:
        (pMf+0)->Encoder --;                        //脉冲数减少
        break;
    default:     //其他状态为错误，或抖动， 计数值不加减
        break;
    }

    //2------------------------------------------------------------
    temp[1] <<= 2;
    if (IO_M2A)  temp[1] += 2;
    if (IO_M2B)  temp[1] += 1;

    switch (temp[1]&0x0f)
    {
    case 2:
    case 4:
    case 11:
    case 13:
        (pMf+1)->Encoder ++;                        //脉冲数增加
        break;
    case 1:
    case 7:
    case 8:
    case 14:
        (pMf+1)->Encoder --;                        //脉冲数减少
        break;
    default:     //其他状态为错误，或抖动， 计数值不加减
        break;
    }
    //3------------------------------------------------------------
    temp[2] <<= 2;
    if (IO_M3A)  temp[2] += 2;
    if (IO_M3B)  temp[2] += 1;

    switch (temp[2]&0x0f)
    {
    case 2:
    case 4:
    case 11:
    case 13:
        (pMf+2)->Encoder ++;                        //脉冲数增加
        break;
    case 1:
    case 7:
    case 8:
    case 14:
        (pMf+2)->Encoder --;                        //脉冲数减少
        break;
    default:     //其他状态为错误，或抖动， 计数值不加减
        break;
    }
    //4------------------------------------------------------------
    temp[3] <<= 2;
    if (IO_M4A)  temp[3] += 2;
    if (IO_M4B)  temp[3] += 1;

    switch (temp[3]&0x0f)
    {
    case 2:
    case 4:
    case 11:
    case 13:
        (pMf+3)->Encoder ++;                        //脉冲数增加
        break;
    case 1:
    case 7:
    case 8:
    case 14:
        (pMf+3)->Encoder --;                        //脉冲数减少
        break;
    default:     //其他状态为错误，或抖动， 计数值不加减
        break;
    }
    //5------------------------------------------------------------
    temp[4] <<= 2;
    if (IO_M5A)  temp[4] += 2;
    if (IO_M5B)  temp[4] += 1;

    switch (temp[4]&0x0f)
    {
    case 2:
    case 4:
    case 11:
    case 13:
        (pMf+4)->Encoder ++;                        //脉冲数增加
        break;
    case 1:
    case 7:
    case 8:
    case 14:
        (pMf+4)->Encoder --;                        //脉冲数减少
        break;
    default:     //其他状态为错误，或抖动， 计数值不加减
        break;
    }
}
#endif

