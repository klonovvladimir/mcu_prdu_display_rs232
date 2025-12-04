#include "prduGui.h"

#include "display.h"
#include "display_cmd.h"
#include "display_LL.h"

#include "prduParam.h"

#include "stdio.h"
#include "string.h"
#include "ramonXray.h"

#include "prduCooling.h"
#include "prduTemp.h"

#include "prdu.h"

#define REMAINING_TIME_PERIOD 300

static uint8_t currentPage = PAGE_INTRO;

static uint32_t voltageBuf;
static uint32_t currentBuf;
static uint32_t expBuf;
static uint32_t modeBuf;
static uint32_t doseBuf;

static uint32_t paramBuf;

static bool
prduGui_IsCurrentPageMain( void );




void 
prduGui_Init( void ) {

	displayCmd_SetVar( "modes.m1V", prdu_GetParam( PARAM_MODE1_VOLTAGE ) );
	displayCmd_SetVar( "modes.m1C", prdu_GetParam( PARAM_MODE1_CURRENT ) );
	displayCmd_SetVar( "modes.m2V", prdu_GetParam( PARAM_MODE2_VOLTAGE ) );
	displayCmd_SetVar( "modes.m2C", prdu_GetParam( PARAM_MODE2_CURRENT ) );
	displayCmd_SetVar( "modes.m3V", prdu_GetParam( PARAM_MODE3_VOLTAGE ) );
	displayCmd_SetVar( "modes.m3C", prdu_GetParam( PARAM_MODE3_CURRENT ) );
	displayCmd_SetVar( "modes.m4V", prdu_GetParam( PARAM_MODE4_VOLTAGE ) );
	displayCmd_SetVar( "modes.m4C", prdu_GetParam( PARAM_MODE4_CURRENT ) );
	displayCmd_SetVar( "main.volMax", prdu_GetParam( PARAM_V_MAX ) );
	displayCmd_SetVar( "main.volMin", prdu_GetParam( PARAM_V_MIN ) );
	displayCmd_SetVar( "main.volStep", prdu_GetParam( PARAM_V_STEP ) );
	displayCmd_SetVar( "main.curMax", prdu_GetParam( PARAM_I_MAX ) );
	displayCmd_SetVar( "main.curMin", prdu_GetParam( PARAM_I_MIN ) );
	displayCmd_SetVar( "main.curStep", prdu_GetParam( PARAM_I_STEP ) );
	displayCmd_SetVar( "main.expMax", prdu_GetParam( PARAM_EXP_MAX ) );
	displayCmd_SetVar( "main.expMin", prdu_GetParam( PARAM_EXP_MIN ) );
	displayCmd_SetVar( "main.expStep", prdu_GetParam( PARAM_EXP_STEP ) );
	displayCmd_SetVar( "mainDose.doseMax", prdu_GetParam( PARAM_D_MAX ) );
	displayCmd_SetVar( "mainDose.doseMin", prdu_GetParam( PARAM_D_MIN ) );
	displayCmd_SetVar( "mainDose.doseStep", prdu_GetParam( PARAM_D_STEP ) );
	displayCmd_SetVar( "settings.doseMode", prdu_GetParam( PARAM_DOSE_MODE ) );		
	displayCmd_SetVar( "modesDose.m1D", prdu_GetParam( PARAM_MODE1_DOSE ) );
	displayCmd_SetVar( "modesDose.m2D", prdu_GetParam( PARAM_MODE2_DOSE ) );
	displayCmd_SetVar( "modesDose.m3D", prdu_GetParam( PARAM_MODE3_DOSE ) );
	displayCmd_SetVar( "modesDose.m4D", prdu_GetParam( PARAM_MODE4_DOSE ) );
	displayCmd_SetVar( "settings.power", prdu_GetParam( PARAM_POWER_WATTS ) );
	displayCmd_SetVar( "settings.currentLim", prdu_GetParam( PARAM_CURRENT_LIMITS ) );
	displayCmd_SetVar( "settings.gpioMode", prdu_GetParam( PARAM_GPIO_MODE ) );
	displayCmd_SetVar( "settings.showMode", prdu_GetParam( PARAM_SHOW_MODE ) );
	displayCmd_SetVar( "settings.showTime", prdu_GetParam( PARAM_SHOW_TIME ) );
	displayCmd_SetVar( "settings.inv", prdu_GetParam( PARAM_IL_POLARITY ) );
	
}

void
prduGui_UploadParameters( void ) {
	
	displayCmd_SetVar( "main.volMax", prdu_GetParam( PARAM_V_MAX ) );
	displayCmd_SetVar( "main.volMin", prdu_GetParam( PARAM_V_MIN ) );
	displayCmd_SetVar( "main.volStep", prdu_GetParam( PARAM_V_STEP ) );
	displayCmd_SetVar( "main.curMax", prdu_GetParam( PARAM_I_MAX ) );
	displayCmd_SetVar( "main.curMin", prdu_GetParam( PARAM_I_MIN ) );
	displayCmd_SetVar( "main.curStep", prdu_GetParam( PARAM_I_STEP ) );
	displayCmd_SetVar( "main.expMax", prdu_GetParam( PARAM_EXP_MAX ) );
	displayCmd_SetVar( "main.expMin", prdu_GetParam( PARAM_EXP_MIN ) );
	displayCmd_SetVar( "main.expStep", prdu_GetParam( PARAM_EXP_STEP ) );
	displayCmd_SetVar( "settings.power", prdu_GetParam( PARAM_POWER_WATTS ) );
	
}

void
prduGui_Refresh( void ) {
	displayCmd_OpenPage( currentPage );
}

void
prduGui_DeviceConnected( void ) {
	
	displayCmd_SetVar( "main.pcsta", 1 );
	
	if( currentPage == PAGE_MAIN ) {
		
		displayCmd_SetPic( "pc", PIC_MAIN_PC_ON );
		
	}
	
}

void
prduGui_InitiationStatusUpdated( uint8_t initStatus ) {
	
	if ( initStatus == PRDU_INIT_FINDING_SOUCSE ) {
		
		displayCmd_OpenPage( PAGE_INTRO );
		currentPage = PAGE_INTRO;
		
	}
	else if ( initStatus == PRDU_INIT_COMPLETE ) {
		
		if ( prdu_GetParam( PARAM_GPIO_MODE ) == PARAM_GPIO_MODE_COOLER ) {		
			
			switch ( prduCooling_Status() ) {				
				case PRDU_COOLING_OK: prduGui_OpenMain(); break;
				case PRDU_COOLING_ERROR: prduGui_CoolingErrorHandler(); break;
				case PRDU_COOLING_DISCONNECTED: prduGui_CoolingDisconnectedHandler(); break;
			}
			
		}
		else if (  prdu_GetParam( PARAM_GPIO_MODE ) == PARAM_GPIO_MODE_TEMP_SENS  ) {
			
			if ( prduTemp_State() == TEMP_STATE_TEMP_ERROR ) 
				prduGui_TempErrorHandler();
			else
				prduGui_OpenMain();
			
		}
		else {
			
			prduGui_OpenMain();
			
		}
				
	}
	
}

void
prduGui_OpenMain( void ) {
	
	if ( prdu_GetParam( PARAM_DOSE_MODE ) == 0 ) {
		displayCmd_OpenPage( PAGE_MAIN );
		currentPage = PAGE_MAIN;
	}
	else {
		displayCmd_OpenPage( PAGE_MAIN_DOSE );
		currentPage = PAGE_MAIN_DOSE;
	}
	
}

static bool
prduGui_IsCurrentPageMain( void ) {
	
	if ( prdu_GetParam( PARAM_DOSE_MODE ) == 0 ) {		
		return currentPage == PAGE_MAIN;
	}
	else {
		return currentPage == PAGE_MAIN_DOSE;
	}
	
}

void
prduGui_UpdateRemainingTime( void ) {
	
	if ( currentPage != PAGE_XRAY ) {
		return;
	}

	if ( prdu_GetParam( PARAM_SHOW_TIME ) == 1 ) {
		displayCmd_SetVar( "secCnt", prdu_RemainingTimeSec() );
	}
	
}

void
prduGui_UpdateXrayParameters( void ) {
	
	uint32_t voltage = prdu_SettedVoltage() / 1000;
	uint32_t current = prdu_SettedCurrent();
	uint32_t exposure = prdu_SettedExp();	
	
	displayCmd_SetVar( "main.vol", voltage );
	displayCmd_SetVar( "main.cur", current );
	displayCmd_SetVar( "main.exp", exposure );

	if ( prduGui_IsCurrentPageMain() ) {
		
		displayCmd_SetVar( "voltage", voltage );
		displayCmd_SetVar( "current", current );
		displayCmd_SetVar( "exposure", exposure / 100 );
			
		if ( prdu_GetParam( PARAM_V_MAX ) == prdu_GetParam( PARAM_V_MIN ) ) {
			displayCmd_SetOpacity( "b3", 0 );
			displayCmd_SetOpacity( "b2", 0 );			
		}
		else if( voltage >= prdu_GetParam( PARAM_V_MAX ) ) {
			displayCmd_SetOpacity( "b3", 0 );
			displayCmd_SetOpacity( "b2", 127 );
		}
		else if( voltage <= prdu_GetParam( PARAM_V_MIN ) ) {
			displayCmd_SetOpacity( "b3", 127 );
			displayCmd_SetOpacity( "b2", 0 );
		}		
		else {
			displayCmd_SetOpacity( "b3", 127 );
			displayCmd_SetOpacity( "b2", 127 );
		}
		
		if ( prdu_GetParam( PARAM_I_MAX ) == prdu_GetParam( PARAM_I_MIN ) ) {
			displayCmd_SetOpacity( "b4", 0 );
			displayCmd_SetOpacity( "b5", 0 );			
		}
		else if( current >= prdu_GetParam( PARAM_I_MAX ) ) {
			displayCmd_SetOpacity( "b5", 127 );
			displayCmd_SetOpacity( "b4", 0 );
		}
		else if( current <= prdu_GetParam( PARAM_I_MIN ) ) {
			displayCmd_SetOpacity( "b4", 127 );
			displayCmd_SetOpacity( "b5", 0 );
		}		
		else {
			displayCmd_SetOpacity( "b4", 127 );
			displayCmd_SetOpacity( "b5", 127 );
		}
		
		if ( prdu_GetParam( PARAM_EXP_MAX ) == prdu_GetParam( PARAM_EXP_MIN ) ) {
			displayCmd_SetOpacity( "b6", 0 );
			displayCmd_SetOpacity( "b7", 0 );			
		}
		else if( exposure >= prdu_GetParam( PARAM_EXP_MAX ) ) {
			displayCmd_SetOpacity( "b7", 127 );
			displayCmd_SetOpacity( "b6", 0 );
		}
		else if( exposure <= prdu_GetParam( PARAM_EXP_MIN ) )  {
			displayCmd_SetOpacity( "b6", 127 );
			displayCmd_SetOpacity( "b7", 0 );
		}		
		else {
			displayCmd_SetOpacity( "b6", 127 );
			displayCmd_SetOpacity( "b7", 127 );
		}		
		
		if ( currentPage == PAGE_MAIN_DOSE ) {
#warning		
#if 0
			if(  >= prdu_GetParam( PARAM_DOSE_MAX ) ) {
				 = prdu_GetParam( PARAM_DOSE_MAX );
				displayCmd_SetOpacity( "b9", 0 );
			}
			else if(  <= prdu_GetParam( PARAM_DOSE_MIN ) )  {
				 = prdu_GetParam( PARAM_DOSE_MIN );
				displayCmd_SetOpacity( "b8", 0 );
			}
			else {
				displayCmd_SetOpacity( "b9", 127 );
				displayCmd_SetOpacity( "b8", 127 );
			}	
#endif
		}
		
	}
	
}

void
prduGui_XrayStatusUpdated( uint8_t status ) {
	
	if ( currentPage != PAGE_XRAY ) {
			
		return;
		
	}
	
	if ( status == PRDU_XRAY_FILAMENT ) {
		
		displayCmd_SetPic( "p0", PIC_FILAMENT );
		
	}
	else if ( status == PRDU_XRAY_ON ) {
		
		displayCmd_SetPic( "p0", PIC_XRAYON );
		
	}
	else if ( status == PRDU_XRAY_READY ) {
		
		displayCmd_SetPic( "p0", PIC_XRAYREADY );
		
	}
	else if ( status == PRDU_XRAY_TERMINATION ) {
		
		displayCmd_SetPic( "p0", PIC_TERMINATION );
		
	}

}

void
prduGui_DeviceDisconnected( void ) {
	
	displayCmd_SetVar( "main.pcsta", 0 );
	
	if( prduGui_IsCurrentPageMain() ) {
		
		displayCmd_SetPic( "pc", PIC_MAIN_PC_OFF );
		
	}
	
}

void
prduGui_BoxOpened( void ) {
	
	displayCmd_SetVar( "main.locksta", 1 );
	
	if( prduGui_IsCurrentPageMain() ) {
		
		displayCmd_SetPic( "lock", PIC_MAIN_LOCK_ON );
		displayCmd_SetButtonPixmap( "b1", PIC_BUT_XRAY_DIS, PIC_BUT_XRAY_DIS );
	
	}
	else if ( currentPage == PAGE_XRAY ) {
	
		prduGui_XrayStopped();
		
	}
	
}

void
prduGui_BoxClosed( void ) {

	displayCmd_SetVar( "main.locksta", 0 );
	
	if( prduGui_IsCurrentPageMain() ) {
		
		displayCmd_SetPic( "lock", PIC_MAIN_LOCK_OFF );
			
		displayCmd_SetButtonPixmap( "b1", PIC_BUT_XRAY_ON, PIC_BUT_XRAY_OFF );
		
	}
	
}

void
display_OnStringReceived( char * str ) {
	
	if ( str[ 0 ] == 'm' ) {
		
		sscanf( str, "m%d,%d,%d,%d", &modeBuf, &voltageBuf, &currentBuf, &doseBuf );
		
		switch ( modeBuf ) {
			
			case 1:
				prdu_SaveParam( PARAM_MODE1_VOLTAGE, voltageBuf );
				prdu_SaveParam( PARAM_MODE1_CURRENT, currentBuf );
				prdu_SaveParam( PARAM_MODE1_DOSE, doseBuf );
				break;
			
			case 2:
				prdu_SaveParam( PARAM_MODE2_VOLTAGE, voltageBuf );
				prdu_SaveParam( PARAM_MODE2_CURRENT, currentBuf );
				prdu_SaveParam( PARAM_MODE2_DOSE, doseBuf );
				break;
			
			case 3:
				prdu_SaveParam( PARAM_MODE3_VOLTAGE, voltageBuf );
				prdu_SaveParam( PARAM_MODE3_CURRENT, currentBuf );
				prdu_SaveParam( PARAM_MODE3_DOSE, doseBuf );
				break;
			
			case 4:
				prdu_SaveParam( PARAM_MODE4_VOLTAGE, voltageBuf );
				prdu_SaveParam( PARAM_MODE4_CURRENT, currentBuf );
				prdu_SaveParam( PARAM_MODE4_DOSE, doseBuf );
				break;
			
		}
		
	}
	else if ( memcmp( str, "start", 5 ) == NULL ) {
		
		sscanf( str, "start%d,%d,%d", &voltageBuf, &currentBuf, &expBuf );
		
		rapError_t err = prdu_StartXray( voltageBuf * 1000, currentBuf, expBuf );
#warning "use error"
		UNUSED( err );
		
	}
	else if ( memcmp( str, "stop", 4 ) == NULL ) {
		
		prdu_StopXray();
		
	}
	else if ( memcmp( str, "calc", 4 ) == NULL ) {		
		sscanf( str, "calc%d,%d", &voltageBuf, &doseBuf );
		prdu_CalculateExp( voltageBuf, doseBuf, &currentBuf, &expBuf );
		displayCmd_SetVar("main.cur", currentBuf * 1000);
		displayCmd_SetVar("main.exp", expBuf * 1000);
		displayCmd_SetVar("current", currentBuf);
		displayCmd_SetVar("exposure", expBuf);
		
	}	
	else if ( memcmp( str, "smode", 4 ) == NULL ) {	
		sscanf( str, "smode%d,%d,%d", &voltageBuf, &currentBuf, &expBuf );
		prdu_SetMode( voltageBuf * 1000, currentBuf, expBuf );
		prdu_SendCurrentMode();
	}
	else if ( memcmp( str, "vmax", 4 ) == NULL ) {		
		sscanf( str, "vmax.%d", &paramBuf );
		prdu_SaveParam( PARAM_V_MAX, paramBuf );		
	}
	else if ( memcmp( str, "vmin", 4 ) == NULL ) {		
		sscanf( str, "vmin.%d", &paramBuf );
		prdu_SaveParam( PARAM_V_MIN, paramBuf );		
	}
	else if ( memcmp( str, "vstep", 5 ) == NULL ) {		
		sscanf( str, "vstep.%d", &paramBuf );
		prdu_SaveParam( PARAM_V_STEP, paramBuf );		
	}
	else if ( memcmp( str, "imax", 4 ) == NULL ) {		
		sscanf( str, "imax.%d", &paramBuf );
		prdu_SaveParam( PARAM_I_MAX, paramBuf );		
	}
	else if ( memcmp( str, "imin", 4 ) == NULL ) {		
		sscanf( str, "imin.%d", &paramBuf );
		prdu_SaveParam( PARAM_I_MIN, paramBuf );		
	}
	else if ( memcmp( str, "istep", 5 ) == NULL ) {		
		sscanf( str, "istep.%d", &paramBuf );
		prdu_SaveParam( PARAM_I_STEP, paramBuf );		
	}
	else if ( memcmp( str, "expmax", 6 ) == NULL ) {		
		sscanf( str, "expmax.%d", &paramBuf );
		prdu_SaveParam( PARAM_EXP_MAX, paramBuf );		
	}
	else if ( memcmp( str, "expmin", 6 ) == NULL ) {		
		sscanf( str, "expmin.%d", &paramBuf );
		prdu_SaveParam( PARAM_EXP_MIN, paramBuf );		
	}
	else if ( memcmp( str, "expstep", 7 ) == NULL ) {		
		sscanf( str, "expstep.%d", &paramBuf );
		prdu_SaveParam( PARAM_EXP_STEP, paramBuf );		
	}
	else if (memcmp( str, "dmax", 4 ) == NULL ) {
		sscanf( str, "dmax.%d", &paramBuf );
		prdu_SaveParam( PARAM_D_MAX, paramBuf );
	}
	else if (memcmp( str, "dmin", 4 ) == NULL ) {
		sscanf( str, "dmin.%d", &paramBuf );
		prdu_SaveParam( PARAM_D_MIN, paramBuf );
	}
	else if (memcmp( str, "dstep", 5 ) == NULL ) {
		sscanf( str, "dstep.%d", &paramBuf );
		prdu_SaveParam( PARAM_D_STEP, paramBuf );		
	}
	else if (memcmp( str, "dose", 4 ) == NULL ) {
		sscanf( str, "dose.%d", &paramBuf );
		prdu_SaveParam( PARAM_DOSE_MODE, paramBuf );		
	}
	else if (memcmp( str, "power", 5) == NULL ) {
		sscanf( str, "power.%d", &paramBuf );
		prdu_SaveParam( PARAM_POWER_WATTS, paramBuf );		
	}
	else if (memcmp( str, "limits", 6 ) == NULL ) {
		sscanf( str, "limits.%d", &paramBuf );
		prdu_SaveParam( PARAM_CURRENT_LIMITS, paramBuf );		
	}
	else if (memcmp( str, "gpio", 4 ) == NULL ) {
		sscanf( str, "gpio.%d", &paramBuf );
		prdu_SaveParam( PARAM_GPIO_MODE, paramBuf );
	}		
	else if (memcmp( str, "shmd", 4 ) == NULL ) {
		sscanf( str, "shmd.%d", &paramBuf );
		prdu_SaveParam( PARAM_SHOW_MODE, paramBuf );
	}	
	else if (memcmp( str, "shtm", 4 ) == NULL ) {
		sscanf( str, "shtm.%d", &paramBuf );
		prdu_SaveParam( PARAM_SHOW_TIME, paramBuf );
	}	
	else if (memcmp( str, "inv", 3 ) == NULL ) {
		sscanf( str, "inv.%d", &paramBuf );
		prdu_SaveParam( PARAM_IL_POLARITY, paramBuf );
	}	
	
}

void 
prduGui_XrayStarted( void ) {
	
	displayCmd_OpenPage( PAGE_XRAY );
	currentPage = PAGE_XRAY;
	
}

void
debug_prduGui_StatusReceived( void ) {
	
	if ( prduGui_IsCurrentPageMain() ) {
		
		displayCmd_WriteInt( "t0", xraySource_Status() );
				
	}
	else if ( currentPage == PAGE_XRAY ) {
		
		float voltage = (float)prdu_ActVoltage() / 1000.0F;
		displayCmd_WriteInt( "t2", xraySource_Status() );
		displayCmd_WriteFloat( "t0", voltage );
		displayCmd_WriteInt( "t1", prdu_ActCurrent() );
		
	}
	
}
#warning "debug"
uint32_t debugMode = 0xFFFF;

void 
prduGui_XrayStopped( void ) {
	
	uint32_t mode = prdu_GetParam( PARAM_GPIO_MODE );	
	debugMode = mode;
	uint16_t status;
	
	if ( mode == PARAM_GPIO_MODE_COOLER ) {
	
		status = prduCooling_Status();
			
		switch ( status ) {
			
			case PRDU_COOLING_OK: prduGui_OpenMain(); break;
			case PRDU_COOLING_ERROR: prduGui_CoolingErrorHandler(); break;
			case PRDU_COOLING_DISCONNECTED: prduGui_CoolingDisconnectedHandler(); break;
			
		}
	
	}
	else if ( mode == PARAM_GPIO_MODE_TEMP_SENS ) {
		
		status = prduTemp_State();
		
		if ( status == TEMP_STATE_IDLE )
			prduGui_OpenMain();
		else 
			prduGui_TempErrorHandler();		
		
	}
	else {		
		prduGui_OpenMain();
	}
	
}

void
prduGui_CoolingDisconnectedHandler( void ) {
	
	displayCmd_OpenPage( PAGE_COOLING_DISCONN );
	currentPage = PAGE_COOLING_DISCONN;
	
}

void
prduGui_CoolingErrorHandler( void ) {
	
	displayCmd_OpenPage( PAGE_COOLING_ERROR );
	currentPage = PAGE_COOLING_ERROR;
	
}

void
prduGui_TempErrorHandler( void ) {
	
	displayCmd_OpenPage( PAGE_TEMP_ERROR );
	currentPage = PAGE_TEMP_ERROR;
	
}

void 
prduGui_Error( uint32_t errCode ) {
	
	UNUSED( errCode );
	
}

void
display_OnTouchPressed( uint16_t touchId ) {
	
	UNUSED( touchId );
	
}

void
display_OnValueReceived( uint32_t value ) {
	
	UNUSED( value );
	
}

void
display_OnTouchReleased( uint16_t touchId ) {
	
	UNUSED( touchId );
	
}

void
display_OnPageOpened( uint8_t pageNumber ) {
	
	currentPage = pageNumber;
	
}


uint32_t debug[ 5 ] = { 0, 0, 0, 0, 0 };

void
prduGui_XrayEstablished( void ) {
	
	if ( currentPage != PAGE_XRAY ) {
	
		return;
		
	}
	
	prduGui_XrayStatusUpdated( PRDU_XRAY_READY );
	
	if ( prdu_ConnectedWithPC() ) {
		
		return;
		
	}
	
	
	uint32_t exposure = prdu_SettedExp() / 100;		
	
	debug[ 2 ] = exposure;
	
	if ( exposure != NULL ) {
		
		uint32_t timeout = 0;	
		uint32_t currentDelta = 1;
		
		for ( uint32_t d = 1; d < 100; d++ ) {
			
			debug[ 3 ]++;
			
			timeout = exposure * d;
			
			if ( timeout >= 50 ) {			
				debug[4]++;
				currentDelta = d;
				break;
			}
			
		}
		
		debug[ 0 ] = currentDelta;
		debug[ 1 ] = timeout;
		
		displayCmd_SetOpacity( "p1", 0 );
		displayCmd_SetOpacity( "j0", 127 );
					
		if ( prdu_GetParam( PARAM_SHOW_TIME ) == 1 ) {
			displayCmd_SetVar( "secCnt", prdu_SettedExp() / 1000 );
			displayCmd_SendRawString("secTim.en=1");
		}
		
		if ( timeout < 50 )
			timeout = 50;
		
		if ( timeout > 65535 ) {
			
			
		}
		else {
		
			displayCmd_SetVar( "expDelta", currentDelta );
			displayCmd_StartTimer( "expTim", (uint16_t)timeout );	
		
		}
			
	}
	
}

void
prduGui_StatusUpdated( void ) {
	
	/*
	if ( currentPage == PAGE_XRAY ) {
		
		float voltage = (float)prdu_ActVoltage() / 1000.0F;
		
		displayCmd_WriteFloat( "t0", voltage );
		displayCmd_WriteInt( "t1", prdu_ActCurrent() );
		displayCmd_WriteInt( "t2", xraySource_Status() );
		
	}*/
	
}
void
prduGui_SetLastMode( void ) {
	
	voltageBuf = prdu_GetParam( PARAM_LAST_MODE_V );
	
	if ( prdu_GetParam( PARAM_DOSE_MODE ) == 0 ) {		
		displayCmd_SetVar( "main.vol", voltageBuf / 1000 );
		displayCmd_SetVar( "main.cur", prdu_GetParam( PARAM_LAST_MODE_I ) );
		displayCmd_SetVar( "main.exp", prdu_GetParam( PARAM_LAST_MODE_T ) );
	}
	else {	
		doseBuf = prdu_GetParam( PARAM_LAST_MODE_D );
				
		prdu_CalculateExp( voltageBuf / 1000, doseBuf, &currentBuf, &expBuf );
		
		displayCmd_SetVar( "main.vol", voltageBuf / 1000 );
		displayCmd_SetVar( "main.cur", currentBuf * 1000 );
		displayCmd_SetVar( "main.exp", expBuf * 1000 );
		displayCmd_SetVar( "mainDose.d", doseBuf );		
	}
}

