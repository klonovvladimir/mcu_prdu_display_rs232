#ifndef PRDU_GUI_H
#define PRDU_GUI_H

#include "stdint.h"

enum {
	
	PAGE_INTRO = 0,
	PAGE_MAIN = 1,
	PAGE_XRAY = 2,
	PAGE_MODES = 3,
	PAGE_MODE_CONFIRM = 4,
	PAGE_ERROR = 5,
	PAGE_MAIN_DOSE = 10,
	PAGE_MODES_DOSE = 11,
	PAGE_COOLING_DISCONN = 13,
	PAGE_COOLING_ERROR = 14,
	PAGE_TEMP_ERROR = 17
	
};

#define PIC_MAIN_LOCK_ON		(uint8_t)16
#define PIC_MAIN_LOCK_OFF		(uint8_t)15
#define PIC_MAIN_PC_ON			(uint8_t)18
#define PIC_MAIN_PC_OFF			(uint8_t)17
#define PIC_BUT_XRAY_DIS		(uint8_t)38
#define PIC_BUT_XRAY_OFF		(uint8_t)1
#define PIC_BUT_XRAY_ON			(uint8_t)19

#define PIC_FILAMENT				(uint8_t)39
#define PIC_XRAYON					(uint8_t)41
#define PIC_XRAYREADY				(uint8_t)40
#define PIC_TERMINATION			(uint8_t)45

void 
prduGui_Init( void );

void
prduGui_DeviceConnected( void );

void
prduGui_DeviceDisconnected( void );

void
prduGui_BoxOpened( void );

void
prduGui_BoxClosed( void );

void 
prduGui_XrayStarted( void );

void 
prduGui_XrayStopped( void );

void 
prduGui_Error( uint32_t errCode );

void
prduGui_InitiationStatusUpdated( uint8_t initStatus );

void
prduGui_XrayStatusUpdated( uint8_t status );

void
prduGui_StatusUpdated( void );

void
prduGui_XrayEstablished( void );
	
void
prduGui_UpdateXrayParameters( void );

void
prduGui_SetLastMode( void );

void
prduGui_UpdateRemainingTime( void );

void
prduGui_OpenMain( void );

void
prduGui_CoolingDisconnectedHandler( void );

void
prduGui_CoolingErrorHandler( void );

void
prduGui_TempErrorHandler( void );

// debug commands

void
prduGui_UploadParameters( void );

void
prduGui_Refresh( void );

void
debug_prduGui_StatusReceived( void );


#endif

