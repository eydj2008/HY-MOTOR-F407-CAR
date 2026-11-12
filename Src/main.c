/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2020 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under Ultimate Liberty license
  * SLA0044, the "License"; You may not use this file except in compliance with
  * the License. You may obtain a copy of the License at:
  *                             www.st.com/SLA0044
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fsmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "menu.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
//==============================================================================
//TIM1-----------------------------------
u16 TimerPeriod  = 0;

//TIM1   35+1 0.5us
u16 TIM1CCR1_Val    = 200; //us
u16 TIM1CCR2_Val    = 100;    // 电机控制节拍 us —— 必须等于 motor.h 的 TimerVal*1e6
u16 TIM1CCR3_Val    = 500;    //M X 20000
u16 TIM1CCR4_Val    = 1000;    //M Y

//TIM3    35+1 0.5us
u16 Motor1Tcnt1Val  = 2000;       //M1
u16 Motor2Tcnt1Val  = 2000;
u16 Motor3Tcnt1Val  = 2000;
u16 Motor4Tcnt1Val  = 2000;

//TIM5    35+1 0.5us
u16 Motor5Tcnt1Val  = 2000;       //M5
u16 Motor6Tcnt1Val  = 2000;
u16 Motor7Tcnt1Val  = 2000;
u16 Motor8Tcnt1Val  = 2000;
//---------------------------------------
//PWM M-X 
u16 T2CCR1_Val      = CyclePWM>>1;
u16 T2CCR2_Val      = CyclePWM>>1;
u16 T2CCR3_Val      = CyclePWM>>1;
u16 T2CCR4_Val      = CyclePWM>>1;

//PWM M-Y
u16 T8CCR1_Val      = CyclePWM>>1;
u16 T8CCR2_Val      = CyclePWM>>1;
u16 T8CCR3_Val      = CyclePWM>>1;
u16 T8CCR4_Val      = CyclePWM>>1;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_FREERTOS_Init(void);
/* USER CODE BEGIN PFP */

//===============================================================================
void delayus(u16 time)			//delay routine		
{
	static u16 i;
    
	for(i=0;i<time*8;i++)		//*4  64M 1us  *1 16M  1us
	{
        NOP();NOP();NOP();NOP();NOP();NOP();NOP();NOP();
	}
}

//===============================================================================
void delayms(u16 time)
{
	static u16 j;
	static u16 i;
	
	for(i=0; i<time*3; i++)	  //*4  64M 1ms  *1 16M  1ms
	    for(j=0; j<2000*3; j++)
	        NOP();
}

//int fputc(int ch, FILE *f)
//{
//  /* Place your implementation of fputc here */
//  /* e.g. write a character to the USART */
//  HAL_UART_Transmit(&huart1, (uint8_t *) &ch, 1, 100);

//  return ch;
//}

//===============================================================================
void LED_FLASH(u16 times)
{     
    //static u16 temp = 2000;  //200
	static u16 LEDCounter = 0;

    if (times == 0)   times = 1;
    if (++LEDCounter == 1*times)
    {
        //DMXLEDH();
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET);
    }
	  else if (LEDCounter == 2*times)
    {
        LEDCounter = 0;
        
        //DMXSignalFlag  = NO;	

        //DMXLEDL();   
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_SET);
    }	 		
}

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_FSMC_Init();
  MX_SPI1_Init();
  MX_TIM2_Init();
  MX_UART4_Init();
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  MX_TIM3_Init();
  MX_TIM8_Init();
  /* USER CODE BEGIN 2 */
  /* Start Channel1 */
  
  #if  FREEMASTER

  HAL_TIM_Base_Start(&htim8);     //start Timer8 //DEBUG

  FMSTR_SetSciBaseAddress((FMSTR_ADDR)USART1);
    
  FMSTR_Init();          //----------------------
  
#endif

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();  /* Call init function for freertos objects (in cmsis_os2.c) */
  MX_FREERTOS_Init();

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void ReadKEYFunc(void)
{	   
    static u16 KeyCounter   = 0;
//--------------------------------------------------------
    KeyCounter++;
    if (KeyCounter >= 2 )
    {
       KeyCounter = 0;
       KeyMenu();		 //ⰴ
    }
//--------------------------------------------------------
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */

  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
	/* User can add his own implementation to report the file name and line number,
	  ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
