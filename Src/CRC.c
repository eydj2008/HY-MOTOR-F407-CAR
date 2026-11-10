/**
  ******************************************************************************
  * File Name          : CRC.c
  * Description        : This file provides code for the configuration
  *                      of the CRC instances.
  ******************************************************************************
  *
  * Copyright (c) 2017 STMicroelectronics International N.V. 
  * All rights reserved.
  *
  * Redistribution and use in source and binary forms, with or without 
  * modification, are permitted, provided that the following conditions are met:
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "crc.h"

/* USER CODE BEGIN 0 */

void testCrcFunc(void);

/* USER CODE END 0 */

CRC_HandleTypeDef hcrc;

/* CRC init function */
void MX_CRC_Init(void)
{

  hcrc.Instance = CRC;
  if (HAL_CRC_Init(&hcrc) != HAL_OK)
  {
    Error_Handler();
  }
  
  //testCrcFunc();         //tstA

}

void HAL_CRC_MspInit(CRC_HandleTypeDef* crcHandle)
{

  if(crcHandle->Instance==CRC)
  {
  /* USER CODE BEGIN CRC_MspInit 0 */

  /* USER CODE END CRC_MspInit 0 */
    /* Peripheral clock enable */
    __HAL_RCC_CRC_CLK_ENABLE();
  /* USER CODE BEGIN CRC_MspInit 1 */

  /* USER CODE END CRC_MspInit 1 */
  }
}

void HAL_CRC_MspDeInit(CRC_HandleTypeDef* crcHandle)
{

  if(crcHandle->Instance==CRC)
  {
  /* USER CODE BEGIN CRC_MspDeInit 0 */

  /* USER CODE END CRC_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_CRC_CLK_DISABLE();
  }
  /* USER CODE BEGIN CRC_MspDeInit 1 */

  /* USER CODE END CRC_MspDeInit 1 */
} 


//============================================================================================
//static u32   CRC32[256];
//static u16   init = 0;

////初始化表
//static void init_table()
//{
//	u32   i,j;
//	u32   crc;
//	for(i = 0;i < 256;i++)
//	{
//		crc = i;
//		for(j = 0;j < 8;j++)
//		{
//			if(crc & 1)
//			{
//				crc = (crc >> 1) ^ 0x4C11DB7;  //0x4C11DB7 STM32  //0xEDB88320
//			}
//			else
//			{
//				crc = crc >> 1;
//			}
//		}
//		CRC32[i] = crc;
//	}
//}

////crc32实现函数
//u32 CRC32Func( u8 *buf, u32 len)
//{
//	u32 ret = 0xFFFFFFFF;  // 0xFFFFFFFF;   //0x4C11DB7 STM32
//	u32   i;

//	if( !init )
//	{
//		init_table();
//		init = 1;
//	}
//	for(i = 0; i < len;i++)
//	{
//		ret = CRC32[((ret & 0xFF) ^ buf[i])] ^ (ret >> 8);
//	}
//	ret = ~ret;

//	return ret;
//}


//================================================================================================
u16 CRC16_ChkFunc(u8 *pData,u16 length)
{
	int j;
	u16 reg_crc = 0xffff;
	while(length--)
	{
		reg_crc ^= *pData++;
		for(j=0;j<8;j++)
		{
			if (reg_crc&0x01)
			{
				reg_crc = (reg_crc>>1)^0xa001;
			}
			else
			{
				reg_crc = (reg_crc>>1);
			}
		}
	}
	return reg_crc;
}

//================================================================================================
u32 CrcGen_STM32(u32 data[], u32 size)  //ok
{
     u32 crc = 0xFFFFFFFF;
     
     for(u32 i=0;i<size;i++)
     {
         u32 temp = data[i];
          
         for(u32 j=0;j<32;j++)
         {
             if( (crc ^ temp) & 0x80000000 )
             {
                 crc = 0x04C11DB7 ^ (crc<<1);
             }else
             {
                 crc <<=1;
             }
             temp<<=1;
         }
     }
     
     return crc;
}


//================================================================================================
u8 TestDataC[]={"0123456789ABCDEF"};
u32 crc32,crc32A,crc16;
u32 crc32H;
//================================================================================================
void testCrcFunc(void)
{
	

	//crc16 = CRC16_ChkFunc(TestDataC,sizeof(TestDataC));

	//crc32 = CRC32Func(TestDataC,sizeof(TestDataC));
     
     crc32A = CrcGen_STM32((u32 *)TestDataC, sizeof(TestDataC)/4);                        //STM32 软件CRC32  
     
     crc32H = HAL_CRC_Calculate(&hcrc, (u32 *)TestDataC, sizeof(TestDataC)/4);            //STM32 硬件CRC32 

	//CString str1;

	//str1.Format(L"结果: crc32=0x%08X, crc16=0x%04X",crc32,crc16);
	//MessageBox(NULL,str1,L"输出信息",NULL);
}


//================================================================================================
/**
  * @}
  */

/**
  * @}
  */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
