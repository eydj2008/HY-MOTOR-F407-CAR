/**********************************************************************
*
*		   			MENU
*
***********************************************************************/
/************************************************************************
*
*************************************************************************/
#include "main.h"
#include "menu.h"
#include "display.h"
#include "key.h"

#define StandbyTime 		60000  //mS 待机画面及时间   StandbyTime
#define KeyTime		     25		   //50
#define FastKeyTime 		50
#define FastKeyFlagTime	 	500


static u8 StandbyFlag		= 0;

/* Private typedef -----------------------------------------------------------*/
typedef void (* tMenuFunc)(void);
typedef struct sMenuItem    *tMenuItem;
typedef struct sMenu        *tMenu;

/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
u8 MenuItemIndex = 0, nMenuLevel = 0;
u8 ItemNumb[MAX_MENU_LEVELS];
u32 TimingDelay = 0;
u16 Menu_Key = 0;



tMenuItem   psMenuItem, psCurrentMenuItem;
tMenu       psPrevMenu[MAX_MENU_LEVELS];
tMenu       psCurrentMenu;

struct sMenuItem
{
	u8*  pszTitle;
	tMenuFunc pfMenuFunc;
	tMenuFunc pfUpDownMenuFunc;
	tMenu     psSubMenu;
};

struct sMenu
{
	u8* pszTitle;
	tMenuItem psItems;
	u8 nItems;
};

/*------------------------------ Menu level 3 -------------------------------*/

struct sMenuItem SettingTimeMenuItems[] = { 
     {"      Adjust    ", Time_AdjustFunc, IdleFunc},
	{"      Show      ", Time_ShowFunc, IdleFunc},
	{"      Return    ", ReturnFunc, IdleFunc}
};
struct sMenu TimeMenu = {"------Time------", SettingTimeMenuItems, countof(SettingTimeMenuItems)};

struct sMenuItem SettingDateMenuItems[] = { 
     {"      Adjust    ", Date_Adjust, IdleFunc},
	{"      Show      ", Date_Show, IdleFunc},
	{"      Return    ", ReturnFunc, IdleFunc}
};
struct sMenu DateMenu = {"      Date      ", SettingDateMenuItems, countof(SettingDateMenuItems)};

struct sMenuItem SettingAlarmMenuItems[] = { 
     {"      Adjust    ", Alarm_Adjust, IdleFunc},
	{"       Show     ", Alarm_Show, IdleFunc},
	{"      Return    ", ReturnFunc, IdleFunc}
};
struct sMenu AlarmMenu = {"      Alarm     ", SettingAlarmMenuItems, countof(SettingAlarmMenuItems)};
/*------------------------------ Menu level 3 -------------------------------*/

/*------------------------------ Menu level 2 -------------------------------*/
struct sMenuItem ResetMenuItems[] = {
     {"     Reset      ", ResetFucn,        IdleFunc},
     {"   Motor Adjust ", MotorAdjustFucn,  IdleFunc},
	{"     Return     ", ReturnFunc,       IdleFunc}
};
struct sMenu ResetMenu = {"-----RESET------", ResetMenuItems,countof(ResetMenuItems)};

struct sMenuItem AboutMenuItems[] = {
     {"      Show      ", AboutFunc,  IdleFunc},
	{"     Return     ", ReturnFunc, IdleFunc}
};
struct sMenu AboutMenu = {"----Version-----", AboutMenuItems, countof(AboutMenuItems)};

struct sMenuItem DMXMonitorMenuItems[] = {//{"     Start      ", HelpFunc, IdleFunc},
	//{"     PAN        ", MonitorPanFunc, IdleFunc},
	//{"     TILT       ", MonitorTiltFunc, IdleFunc},
	{"     Shutter    ", MonitorShutterFunc, IdleFunc},
	{"     Dimmer     ", MonitorDimmerFunc,  IdleFunc},
	{"     Red        ", MonitorRedFunc,     IdleFunc},
	{"     Green      ", MonitorGreenFunc,   IdleFunc},
	{"     Blue       ", MonitorBlueFunc,    IdleFunc},
	//{"     White      ", MonitorWhiteFunc, IdleFunc},
	//{"     Color      ", MonitorColorFunc, IdleFunc},
	//{"     Focus      ", MonitorFocusFunc, IdleFunc},
     
	//{"     Program1   ", MonitorProgram1Func, IdleFunc},
     //{"     Program2   ", MonitorProgram2Func, IdleFunc},
	{"     Return     ", ReturnFunc, IdleFunc}
};
struct sMenu DMXMonitorMenu = {"---DMX Monitor--", DMXMonitorMenuItems, countof(DMXMonitorMenuItems)};
/*
struct sMenuItem LampONOFFMenuItems[] = {{"     Start      ", Mass_Storage_Start, IdleFunc},
                                         {"     Return     ", ReturnFunc, IdleFunc}};
struct sMenu LampONOFFMenu = {"  LampONOFF   ", LampONOFFMenuItems, countof(LampONOFFMenuItems)};
*/
struct sMenuItem ManualDMXMenuItems[] = {//{"     PAN        ", PanFunc, IdleFunc},
	{"     Motor1     ", Motor1Func, IdleFunc},
     {"     Motor2     ", Motor2Func, IdleFunc},
     {"     Motor3     ", Motor3Func, IdleFunc},
     {"     Motor4     ", Motor4Func, IdleFunc},
     {"     Motor5     ", Motor5Func, IdleFunc},
     
	{"     Shutter    ", ShutterFunc, IdleFunc},       //频闪
	{"     Dimmer     ", DimmerFunc,  IdleFunc},
	{"     Red        ", RedFunc,     IdleFunc},
	{"     Green      ", GreenFunc,   IdleFunc},
	{"     Blue       ", BlueFunc,    IdleFunc},
	//{"     White      ", WhiteFunc, IdleFunc},
	//{"     Color      ", ColorFunc, IdleFunc},
	//{"     Focus      ", FocusFunc, IdleFunc},
	//{"     Program1   ", Program1Func, IdleFunc},
     //{"     Program2   ", Program2Func, IdleFunc},
	//{"     Auto       ", AutoFunc, IdleFunc},
	{"     Return     ", ReturnFunc, IdleFunc}
};
struct sMenu ManualDMXMenu = {"---Manual DMX---", ManualDMXMenuItems, countof(ManualDMXMenuItems)};


struct sMenuItem TempretureMenuItems[] = {
     {"     LED Temp   ", LEDTempretureFunc, IdleFunc},
	{"     PCB Temp   ", PCBTempretureFunc, IdleFunc},
	{"     Return     ", ReturnFunc, IdleFunc}
};
struct sMenu TempretureMenu = {"---Tempreture---", TempretureMenuItems, countof(TempretureMenuItems)};

struct sMenuItem AutoModeMenuItems[]       = {
     {"     SPEED      ", SpeedFunc,    IdleFunc},
	{"     PROGRAM    ", ProgramFunc,  IdleFunc},
	{"     Return     ", ReturnFunc,   IdleFunc}
};
struct sMenu AutoModeMenu   = {"----AutoMode----", AutoModeMenuItems, countof(AutoModeMenuItems)};

struct sMenuItem ModeMenuItems[]       = {
     {"  Indepe.Mode   ", FastModeFunc, IdleFunc},   //独立模式
	{"  Blend.Mode    ", SlowModeFunc, IdleFunc},   //NET DMX 混合模式
	{"     Return     ", ReturnFunc,   IdleFunc}
};
struct sMenu ModeMenu       = {"----CH Mode-----", ModeMenuItems, countof(ModeMenuItems)};


//struct sMenuItem LiveTimeMenuItems[] = {  
//     {"      Show      ", LiveTimeFunc, IdleFunc},
//	{"      Red       ", RedLiveTimeFunc, IdleFunc},
//	{"      Green     ", GreenLiveTimeFunc, IdleFunc},
//	{"      Blue      ", BlueLiveTimeFunc, IdleFunc},
//	//{"      White     ", WhiteLiveTimeFunc, IdleFunc},
//	//{"      Time      ", IdleFunc, IdleFunc, &TimeMenu},
//	{"     Return     ", ReturnFunc, IdleFunc}
//};
//struct sMenu LiveTimeMenu = {"---Live Time----", LiveTimeMenuItems, countof(LiveTimeMenuItems)};

struct sMenuItem DMXAddressSetMenuItems[] = {
        {"DMX Address Set ", DMXAddressFunc, IdleFunc},
	// {"      Send      ", SendFunc,    IdleFunc},
	// {"      Receive   ", ReceiveFunc, IdleFunc},
	   {"      Return    ", ReturnFunc,  IdleFunc}
};
struct sMenu DMXAddressSetMenu = {"--DMX Address---", DMXAddressSetMenuItems, countof(DMXAddressSetMenuItems)};

struct sMenuItem IPAddressSetMenuItems[] = {
        {" IP Address Set ", IPAddressFunc,   IdleFunc},
	   {" SubNetMask Set ", NetSubMaskFunc,  IdleFunc},
        {" UNIVERSE Set   ", UniverseSetFunc, IdleFunc},
	   {"      Return    ", ReturnFunc,      IdleFunc}
};
struct sMenu IPAddressSetMenu = {"---IP Address---", IPAddressSetMenuItems, countof(IPAddressSetMenuItems)};
/*------------------------------ Menu level 2 -------------------------------*/

/*------------------------------ Menu level 1 -------------------------------*/
struct sMenuItem MainMenuItems[] ={
     //按需要裁剪
     {"   IP Address   ", IdleFunc, IdleFunc, &IPAddressSetMenu  },
	{"   DMX Address  ", IdleFunc, IdleFunc, &DMXAddressSetMenu },
     {"   Mode Select  ", IdleFunc, IdleFunc, &ModeMenu          },
	{"   Manual DMX   ", IdleFunc, IdleFunc, &ManualDMXMenu     },	
     {"   AUTO MODE    ", IdleFunc, IdleFunc, &AutoModeMenu      },   
	{"   Tempreture   ", IdleFunc, IdleFunc, &TempretureMenu    },	
     {"     RESET      ", IdleFunc, IdleFunc, &ResetMenu         },
	{"   LED Version  ", IdleFunc, IdleFunc, &AboutMenu         },
     
	//{"   DMX Test     ", DMXTestFunc, IdleFunc},	//test?---------
	//{"   MotorTest    ", MotorTestFunc, IdleFunc},	//test?---------
	//{"  Lamp ON/OFF   ", IdleFunc, IdleFunc, &LampONOFFMenu},
     //{"   DMX Monitor  ", IdleFunc, IdleFunc, &DMXMonitorMenu},
	//{"   Live Time    ", IdleFunc, IdleFunc, &LiveTimeMenu},
	//{" Time and Colok ", IdleFunc, IdleFunc, &FunnyMenu},
	//{" www.armbus.com ", IdleFunc, IdleFunc, &ArmbusMenu}
};
struct sMenu MainMenu = {"---Main Menu----", MainMenuItems, countof(MainMenuItems)};
/*------------------------------ Menu level 1 -------------------------------*/
//u16 MenuX = 8;
//u16 MenuY = 8;

/*******************************************************************************
* Function Name  : Menu_Init
* Description    : Initializes the navigation menu.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void Menu_Init(void)
{
	psCurrentMenu = &MainMenu;
	psPrevMenu[nMenuLevel] = psCurrentMenu;
	psMenuItem = MainMenuItems;
}

/*******************************************************************************
* Function Name  : DisplayMenu
* Description    : Displays the current menu.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void DisplayMenu(void)
{

	DisplayLine(1, psCurrentMenu->pszTitle);

	psMenuItem = &(psCurrentMenu->psItems[MenuItemIndex]);

	DisplayLine(2, psMenuItem->pszTitle);
}

/*******************************************************************************
* Function Name  : SelFunc
* Description    : This function is executed when "SEL" push-buttton is pressed.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void SelFunc(void)
{
     //-----------------------------------------------------------------------------------
     if (MenuItemIndex == 1 && nMenuLevel == 0)    //ManualDMX
     {
          Flag.ManualDMX = 1;
     }
     
	psCurrentMenuItem = psMenuItem;

	if (psMenuItem->psSubMenu != '\0')
	{
		/* Update the current Item by the submenu */
		MenuItemIndex = 0;
		psCurrentMenu = psMenuItem->psSubMenu;
		psMenuItem = &(psCurrentMenu->psItems)[MenuItemIndex];
		DisplayMenu();
		nMenuLevel++;
		psPrevMenu[nMenuLevel] = psCurrentMenu;
	}
	psCurrentMenuItem->pfMenuFunc();

}

/*******************************************************************************
* Function Name  : UpFunc
* Description    : This function is executed when any of "UP" push-butttons
*                  is pressed.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void UpFunc(void)
{

	DisplayMenu();

	if (MenuItemIndex > 0)
	{
		MenuItemIndex--;
	}
	else
	{
		MenuItemIndex = psCurrentMenu->nItems - 1;
	}

	psMenuItem = &psCurrentMenu->psItems[MenuItemIndex];

	DisplayLine(2, psMenuItem->pszTitle);
	ItemNumb[nMenuLevel] = MenuItemIndex;
}

/*******************************************************************************
* Function Name  : DownFunc
* Description    : This function is executed when any of "Down" push-butttons
*                  is pressed.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void DownFunc(void)
{

	DisplayMenu();

	/* Test on the MenuItemIndex value before incrementing it */
	if (MenuItemIndex >= ((psCurrentMenu->nItems)-1))
	{
		MenuItemIndex = 0;
	}
	else
	{
		MenuItemIndex++;
	}

	/* Get the current menu */
	psMenuItem = &(psCurrentMenu->psItems[MenuItemIndex]);
	//GUI_PutString(MenuX,(MenuItemIndex + 1) * 16+8,psMenuItem->pszTitle,White,Magenta);
	DisplayLine(2, psMenuItem->pszTitle);
	ItemNumb[nMenuLevel] = MenuItemIndex;
}

/*******************************************************************************
* Function Name  : ReturnFunc
* Description    : This function is executed when the "RETURN" menu is selected.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void ReturnFunc(void)
{
  
	psMenuItem->pfUpDownMenuFunc();

	if (nMenuLevel == 0)
	{
		nMenuLevel++;
	}

	psCurrentMenu = psPrevMenu[nMenuLevel-1];
	psMenuItem = &psCurrentMenu->psItems[0];
	ItemNumb[nMenuLevel] = 0;
	MenuItemIndex = 0;
	nMenuLevel--;
	if (nMenuLevel != 0)
	{
		DisplayMenu();
	}
	else
	{
		DisplayMenu();
		//ShowMenuIcons();
	}
     
     //-----------------------------------------------------------------------------------
     if (MenuItemIndex != 1 && nMenuLevel == 0)    //ManualDMX
     {
          Flag.ManualDMX = 0;
     }
}


//-------------------------------------
u8 StandbyFunc(void)
{
	return StandbyFlag;
}


/*******************************************************************************
* Function Name  : ReadKey
* Description    : Reads key from demoboard.
* Input          : None
* Output         : None
* Return         : Return RIGHT, LEFT, SEL, UP, DOWN or NOKEY
*******************************************************************************/


/**********************************************************************
*
*			void KeyMenu(void)
*
***********************************************************************/
void KeyMenu(void)
{        
     
     if (++Power.iKeyOut > C_7s)      //待机界面
     {
          StandByFunc();
     }
     else
     {             
          switch (Menu_Key)     
          {
          case ESC :
               ReturnFunc();
               break;
          case ENTER :
               SelFunc();
               break;
          case UP :
          case LEFT:
               UpFunc();
               break;
          case DOWN :
          case RIGHT:
               DownFunc();
               break;

          default :
               break;
          }
          
          Menu_Key = 0;
     }
     
     
}


/*******************************************************************************
* Function Name  : IdleFunc
* Description    : Idle function.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void IdleFunc(void)
{
	/* Nothing to execute: return */
	return;
}




/**********************************************************************
*
*			END Menu
*
***********************************************************************/

