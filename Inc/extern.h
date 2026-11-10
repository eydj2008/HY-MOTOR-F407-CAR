
#ifndef _EXTERN_H_
#define _EXTERN_H_


/* Private function prototypes -----------------------------------------------*/
void FlashProtection(u32 WRPState,u32 Launch);
void delayus(u16 u);
void delayms(u16 m);
void System_Config(void);
void NVIC_Configuration(void);
void ADC_Configuration(void);
void GPIO_Configuration(void);
void GPIO_KEY_Config(void);

void BKP_WriteBackupRegister(uint32_t BackupRegister, uint32_t Data);
uint32_t BKP_ReadBackupRegister(uint32_t BackupRegister);

void GPIO_SetBits(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
void GPIO_ResetBits(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
void USART_SendData(USART_TypeDef* USARTx, uint16_t Data);
void USART_SendFunction(u8 *prt,u16 size);
void DisplayTempFunc(u8 Line,u8 data);

//-----------------------------------------------------------------------------------------
void USART_LEDReceiveFunc(u16 UDR);
void USART_DMXReceiveFunc(u16 UDR);
u32 CrcGen_STM32(u32 data[], u32 size);
void Show_Msg_IPaddr(char *pstr, u32 addr);
void ShowMotorParaFunc(void);
void GetCpuSTM32F4_ID(u32 *cpuid);    //CPU MCU ID


//-----------------------------------------------------------------------------------------
void System_Periodic_Handle(void);
void Delay_Count(__IO uint32_t nCount);
void Init_RMII(void);
u16 CRC16_ChkFunc(u8 *pData,u16 length);
u32 IAP_Erased_Start(u32 StartSector,u32 EndSector);

/* Private functions ---------------------------------------------------------*/
void Ethernet_Security(void);
void Ethernet_Configuration(void);

void SdCardTest(void);
void GPIO_KEY_Config(void);
void ArtNetDataProcessingFunc(void);


extern void Delay_Count(__IO uint32_t nCount);
extern void Ethernet_MDIO_Config(void);



void ShowSignalLEDFunc(void);
  /* 显示系统运行时间 */
void LCD_Time_Update(uint32_t localtime);
void DisplayIPaddr(u8 Line,u32 data,u8 num);

/* Private functions ---------------------------------------------------------*/

void Show_Msg(void);
u32 Show_ETH_PHY(u16 PHYAddr,u16 PHYRegAddr);
void Check_ETH_PHY(void);

u16 GetTemp1Func(void);
u16 GetTemp2Func(void);


/* Exported function prototypes ----------------------------------------------*/
void Time_Update(void);
void Delay(uint32_t nCount);
void Delay_Count(__IO uint32_t nCount);

//FLASH-------------------------------------------------------------------------
void BootToAFunc(void);
void BootToBFunc(void);
void IAP_Stop(void);
u32 IAP_Flash_Write(u32 addr,u8 *pbuf,u32 size);
void IAP_Flash_Read32Bit(u32 addr,u32 *pbuf,u32 size);
u32 IAP_Flash_Write32Bit(u32 addr,u32 *pbuf,u32 size);
     
void GetSTM32F4_ID(void);
void ParaSaveInFlashFunc(void);




//Art-Net---------------------------------------------------------------------------------
void UDP_ArtNet_Func(void);


extern __IO uint32_t LocalTime;
/* USER CODE BEGIN Includes */
extern IWDG_HandleTypeDef hiwdg;

extern TIM_HandleTypeDef  htim1;
extern TIM_HandleTypeDef  htim2;
extern TIM_HandleTypeDef  htim3;
extern TIM_HandleTypeDef  htim4;
extern TIM_HandleTypeDef  htim5;
extern TIM_HandleTypeDef  htim8;
extern TIM_HandleTypeDef  htim9;

extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;

extern ETH_HandleTypeDef heth;
extern CRC_HandleTypeDef hcrc;


extern struct netif g_netif;

extern u16  KeyLongFlag;
extern u16 ReceiveAddress;
extern u16 UniverseAddress;
extern u16 ChannelModeFlag;

extern u8 RXDData[512];
extern u8 TXDData[512];
extern u8 LEDData[5];
extern uint32_t DataFlash[256];
extern s32 BackOffsetPos[];


#endif
