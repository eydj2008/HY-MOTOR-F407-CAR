
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"
#include "cmsis_os.h"
#include "key.h"

//==================================================================================================================
void Key1CodeFunc(KEY_CODE_Type keycode)
{
    switch (keycode)
    {
    	case C_NO_KEY_CODE:
          Key1NOkeyFunc();
    		break;
    	case C_KEY_CODE:
            
            Key1DownFunc();
    		break;
        case C_KEY_LONG_CODE:
    		break;
        case C_KEY_1_S_CODE:
            Key1Long1sFunc();
    		break;
        case C_KEY_RELEASE_CODE:
             Key1ReleaseFunc();
    		break;
    	default:
    		break;
    }

}

//==================================================================================================================
void Key2CodeFunc(KEY_CODE_Type keycode)
{
    switch (keycode)
    {
    	case C_NO_KEY_CODE:
          Key2NOkeyFunc();
    		break;
    	case C_KEY_CODE:
            Key2DownFunc();
    		break;
        case C_KEY_LONG_CODE:
            Key2LongFunc(); 
    		break;
        case C_KEY_1_S_CODE:
            Key2Long1sFunc();
    		break;
        case C_KEY_RELEASE_CODE:
            Key2ReleaseFunc(); 
    		break;
    	default:
    		break;
    }

}

//==================================================================================================================
void Key3CodeFunc(KEY_CODE_Type keycode)
{
    switch (keycode)
    {
    	case C_NO_KEY_CODE:
          Key3NOkeyFunc();
    		break;
    	case C_KEY_CODE:
            Key3DownFunc();
    		break;
        case C_KEY_LONG_CODE:
             Key3LongFunc();
    		break;
        case C_KEY_1_S_CODE:
            Key3Long1sFunc();
    		break;
        case C_KEY_RELEASE_CODE:
             Key3ReleaseFunc();
    		break;
    	default:
    		break;
    }

}

//==================================================================================================================
void Key4CodeFunc(KEY_CODE_Type keycode)
{
    switch (keycode)
    {
    	case C_NO_KEY_CODE:
          Key4NOkeyFunc();
    		break;
    	case C_KEY_CODE:
            Key4DownFunc();
    		break;
        case C_KEY_LONG_CODE:
    		break;
        case C_KEY_1_S_CODE:
            Key4Long1sFunc();
    		break;
        case C_KEY_RELEASE_CODE:
             Key4ReleaseFunc();
    		break;
    	default:
    		break;
    }

}

