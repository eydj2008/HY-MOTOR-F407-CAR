/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "LCD/LCD.h"
#include "Menu/menu.h"
#include "Motorf/motor3.h"
#include "Motorf/motorf_algo_if.h"
#include "ppm_ctrl.h"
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
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
/* ---- diag: task stack overflow evidence (read via FreeMASTER) ---- */
volatile uint32_t g_stack_overflow_count = 0;
volatile char     g_stack_overflow_task[16] = { 0 };

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    uint32_t i;
    (void)xTask;
    g_stack_overflow_count++;
    if (pcTaskName != NULL)
    {
        for (i = 0; i < sizeof(g_stack_overflow_task) - 1u && pcTaskName[i] != '\0'; i++)
            g_stack_overflow_task[i] = pcTaskName[i];
        g_stack_overflow_task[i] = '\0';
    }
}

osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 1024 * 8,   /* diag: 4K -> 8K */
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void StartMotorTask(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
       
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used 
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
    LCD_Initializtion();
    
    Menu_Init();
    
    DisplayMenu();
    
    MotorInitFunc(); 
    
     HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
     HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
     HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
     HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);
     
     HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
     HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
     HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
     HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
    
     
  /* Infinite loop */
  for(;;)
  {
        LED_FLASH(100);
      
        ReadKEYFunc();   
      
#if PPM_CTRL_ENABLE
        PPM_CtrlTask1ms();        /* DDF350 PPM 差速转向 1ms 节拍 */
#else
        TestMotorFucn();          /* 原测试斜坡，保留便于 A/B 切换 */
#endif

        /* V2 算法：目标整形 + 重规划放在任务里（中断只做推进/输出）
           MOTORF 模式下是空函数，零开销 */
        MotorfAlgo_PlanTargets();

      
#if  FREEMASTER  
     //Debug_StartTime_Fun(0);      
     FMSTR_Poll();    //Freemaster
     //Debug_StartTime_Fun(1);
#endif 
      
        osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
void StartMotorTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
    static u16 itimes;

   
     
  /* Infinite loop */
  for(;;)
  {
      
      printf("===>%05d \r\n", itimes++);
      
      //Debug_SendComFunc();
      
      osDelay(1000);
  }
  /* USER CODE END StartDefaultTask */
}   
/* USER CODE END Application */

