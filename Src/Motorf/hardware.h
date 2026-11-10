

#ifndef  __HARDWARE_H_
#define  __HARDWARE_H_

//#include "hardware.h"

//#define  SEND_LED_USART              USART2         //huart2.Instance

//#define    Timer9cc1                 100                  //us
//#define    Timer9cc2                 5000                 //us

//===============================================================================================
//#define    IO_KEY1                   (GPIOD->IDR & GPIO_PIN_0)
//#define    IO_KEY2                   (GPIOD->IDR & GPIO_PIN_1)
//#define    IO_KEY3                   (GPIOD->IDR & GPIO_PIN_2)
//#define    IO_KEY4                   (GPIOD->IDR & GPIO_PIN_3)

//0x00                无死区控制的
//0x01      DRV8841   有死区控制的

#define    PH_CONTROL_Deadtime       0x00

#define    period_pulse_val             0x1680U  //5760  
#define    duty_cycle_val               period_pulse_val/2

//---------------------------------------修正后的顺序从左至右---------原来SCH上面的顺序-------------
//MOTOR PH CONTROL
//#define    RCC_M1_P1          RCU_GPIOA
//#define    RCC_M1_P2          RCU_GPIOC 
//#define    RCC_M2_P1          RCU_GPIOC
//#define    RCC_M2_P2          RCU_GPIOC
//#define    RCC_M3_P1          RCU_GPIOB
//#define    RCC_M3_P2          RCU_GPIOB

//#define   GPIO_M1_P1          GPIOA  
//#define   GPIO_M1_P2          GPIOC 
//#define   GPIO_M2_P1          GPIOC 
//#define   GPIO_M2_P2          GPIOC 
//#define   GPIO_M3_P1          GPIOB 
//#define   GPIO_M3_P2          GPIOB

//#define    M1_P1_PIN           GPIO_PIN_10
//#define    M1_P2_PIN           GPIO_PIN_15
//#define    M2_P1_PIN           GPIO_PIN_13
//#define    M2_P2_PIN           GPIO_PIN_14
//#define    M3_P1_PIN           GPIO_PIN_2
//#define    M3_P2_PIN           GPIO_PIN_3

//#define    Motor1_P1_PIN(x)            gpio_bit_write(GPIO_M1_P1, M1_P1_PIN, (FlagStatus)x)
//#define    Motor1_P2_PIN(x)            gpio_bit_write(GPIO_M1_P2, M1_P2_PIN, (FlagStatus)x)

//#define    Motor2_P1_PIN(x)            gpio_bit_write(GPIO_M2_P1, M2_P1_PIN, (FlagStatus)x)
//#define    Motor2_P2_PIN(x)            gpio_bit_write(GPIO_M2_P2, M2_P2_PIN, (FlagStatus)x)

//#define    Motor3_P1_PIN(x)            gpio_bit_write(GPIO_M3_P1, M3_P1_PIN, (FlagStatus)x)
//#define    Motor3_P2_PIN(x)            gpio_bit_write(GPIO_M3_P2, M3_P2_PIN, (FlagStatus)x)

//---------------------------------------------------------------------------------------------
#define    M1EncoderGPIO                GPIOC
#define    M2EncoderGPIO                GPIOC

//#define    M3EncoderGPIO                GPIOC

//#define    RCU_M1EncoderGPIO          RCU_GPIOA
//#define    RCU_M2EncoderGPIO          RCU_GPIOB 
//#define    RCU_M3EncoderGPIO          RCU_GPIOB 


#define    H1GPIO                GPIOC
#define    H2GPIO                GPIOC
//#define    H3GPIO                GPIOB

#define    H1_GPIO_PIN           GPIO_PIN_4
#define    H2_GPIO_PIN           GPIO_PIN_5
//#define    H3_GPIO_PIN           GPIO_PIN_14

#define    IO_HALL1                    (H1GPIO->IDR & H1_GPIO_PIN)
#define    IO_HALL2                    (H2GPIO->IDR & H2_GPIO_PIN)
//#define    IO_HALL3                   gpio_input_bit_get(H3GPIO, MOTOR1A_GPIO_PIN)// (GPIOB->IDR & GPIO_PIN_0)
//#define    IO_HALL4                    (GPIOB->IDR & GPIO_PIN_1)
//#define    IO_HALL5                    (GPIOB->IDR & GPIO_PIN_14)

//--------------------------------------------------------------------------------------------------------
//Encoder GPIO
#define    MOTOR1A_GPIO_PIN           GPIO_PIN_0
#define    MOTOR1B_GPIO_PIN           GPIO_PIN_1
#define    MOTOR2A_GPIO_PIN           GPIO_PIN_2
#define    MOTOR2B_GPIO_PIN           GPIO_PIN_3

//#define    MOTOR3A_GPIO_PIN           GPIO_PIN_7
//#define    MOTOR3B_GPIO_PIN           GPIO_PIN_8
//#define    MOTOR4A_GPIO_PIN           GPIO_PIN_6
//#define    MOTOR4B_GPIO_PIN           GPIO_PIN_7
//#define    MOTOR5A_GPIO_PIN           GPIO_PIN_8
//#define    MOTOR5B_GPIO_PIN           GPIO_PIN_9

//Encoder IO 检测 使用
#define    IO_M1A                    (M1EncoderGPIO->IDR & MOTOR1A_GPIO_PIN) //Motor1
#define    IO_M1B                    (M1EncoderGPIO->IDR & MOTOR1B_GPIO_PIN) //

//#define    IO_M2A                    gpio_input_bit_get(M2EncoderGPIO, MOTOR2A_GPIO_PIN)   //(EncoderGPIO->IDR & MOTOR2A_GPIO_PIN) //2
//#define    IO_M2B                    gpio_input_bit_get(M2EncoderGPIO, MOTOR2B_GPIO_PIN)   //(EncoderGPIO->IDR & MOTOR2B_GPIO_PIN) //

//#define    IO_M3A                    gpio_input_bit_get(M3EncoderGPIO, MOTOR3A_GPIO_PIN)   //(EncoderGPIO->IDR & MOTOR3A_GPIO_PIN) //3
//#define    IO_M3B                    gpio_input_bit_get(M3EncoderGPIO, MOTOR3B_GPIO_PIN)   //(EncoderGPIO->IDR & MOTOR3B_GPIO_PIN) //

//#define    IO_M4A                    gpio_input_bit_get(EncoderGPIO, MOTOR1A_GPIO_PIN)   //(EncoderGPIO->IDR & MOTOR4A_GPIO_PIN) //4
//#define    IO_M4B                    gpio_input_bit_get(EncoderGPIO, MOTOR1A_GPIO_PIN)   //(EncoderGPIO->IDR & MOTOR4B_GPIO_PIN) //

//#define    IO_M5A                    gpio_input_bit_get(EncoderGPIO, MOTOR1A_GPIO_PIN)   //(EncoderGPIO->IDR & MOTOR5A_GPIO_PIN) //5
//#define    IO_M5B                    gpio_input_bit_get(EncoderGPIO, MOTOR1A_GPIO_PIN)   //(EncoderGPIO->IDR & MOTOR5B_GPIO_PIN) //



//===============================================================================================

//===============================================================================================
//DMX LED
//#define DMXLED_OFF()  				GPIO_SetBits(GPIOB, GPIO_Pin_4)
//#define DMXLED_ON()  				GPIO_ResetBits(GPIOB, GPIO_Pin_4);

//#define DMX_CSTXD()  				GPIO_SetBits(GPIOA, GPIO_Pin_8)
//#define DMX_CSRXD()  				GPIO_ResetBits(GPIOA, GPIO_Pin_8);

//#define LCD_BLACLR()  				GPIO_SetBits(GPIOA, GPIO_Pin_0)             //后面用PWM
//#define LCD_BLASET()  				GPIO_ResetBits(GPIOA, GPIO_Pin_0);
////--------------------------------------------------------------------
//#define LCD_CS_H()					GPIO_SetBits(GPIOE, GPIO_Pin_12)            //CS  未选
//#define LCD_CS_L()	  	  			GPIO_ResetBits(GPIOE, GPIO_Pin_12)          //    片选
////--------------------------------------------------------------------
//#define LCD_RW_H()	 	 			GPIO_SetBits(GPIOE, GPIO_Pin_8)            //R
//#define LCD_RW_L()	  	 			GPIO_ResetBits(GPIOE, GPIO_Pin_8)          //W
////--------------------------------------------------------------------
//#define LCD_RS_H()	  				GPIO_SetBits(GPIOE, GPIO_Pin_10)           //RS   High DATA
//#define LCD_RS_L()	  				GPIO_ResetBits(GPIOE, GPIO_Pin_10)         //     LOW  INSTRUCTION
////--------------------------------------------------------------------

////===============================================================================================
//#define EN_LED5V()                        GPIO_SetBits(GPIOD, GPIO_Pin_7)
//#define DIS_LED5V()                       GPIO_ResetBits(GPIOD, GPIO_Pin_7)

//#if HW>=150
//#define  EN_MOTOR()                       GPIO_SetBits(GPIOB, GPIO_Pin_15)
//#define  DIS_MOTOR()                      GPIO_ResetBits(GPIOB, GPIO_Pin_15)
//#else
//#define  EN_MOTOR()                       GPIO_SetBits(GPIOD, GPIO_Pin_11)
//#define  DIS_MOTOR()                      GPIO_ResetBits(GPIOD, GPIO_Pin_11)
//#endif


//#define  EN_SPI1_NSS1()                       GPIO_SetBits(GPIOA, GPIO_Pin_4)
//#define  DIS_SPI1_NSS1()                      GPIO_ResetBits(GPIOA, GPIO_Pin_4)

//#define  EN_SPI1_NSS2()                       GPIO_SetBits(GPIOD, GPIO_Pin_4)
//#define  DIS_SPI1_NSS2()                      GPIO_ResetBits(GPIOD, GPIO_Pin_4)

//==================================================================================================

//#define     GPIO_PIN_0       GPIO_Pin_0
//#define     GPIO_PIN_1       GPIO_Pin_1
//#define     GPIO_PIN_2       GPIO_Pin_2
//#define     GPIO_PIN_3       GPIO_Pin_3
//#define     GPIO_PIN_4       GPIO_Pin_4
//#define     GPIO_PIN_5       GPIO_Pin_5
//#define     GPIO_PIN_6       GPIO_Pin_6
//#define     GPIO_PIN_7       GPIO_Pin_7
//#define     GPIO_PIN_8       GPIO_Pin_8
//#define     GPIO_PIN_9       GPIO_Pin_9
//#define     GPIO_PIN_10      GPIO_Pin_10
//#define     GPIO_PIN_11      GPIO_Pin_11
//#define     GPIO_PIN_12      GPIO_Pin_12
//#define     GPIO_PIN_13      GPIO_Pin_13
//#define     GPIO_PIN_14      GPIO_Pin_14
//#define     GPIO_PIN_15      GPIO_Pin_15



#endif

