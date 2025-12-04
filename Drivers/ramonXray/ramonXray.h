#ifndef RAMON_XRAY_H
#define RAMON_XRAY_H

#include "main.h"

enum {
	RAMON_GET_STATUS = 0x0000,
	RAMON_START_STOP = 0x4037,
	RAMON_START = 0xF137,
	RAMON_STOP = 0xF037,
	RAMON_GET_SETTED_VOLTAGE = 0x0044,
	RAMON_GET_SETTED_CURRENT,
	RAMON_GET_SETTED_EXP,
	RAMON_SET_VOLTAGE,
	RAMON_SET_CURRENT,
	RAMON_SET_EXP,
	RAMON_GET_ACTUAL_VOLTAGE,
	RAMON_GET_ACTUAL_CURRENT
};

enum {
	RAMON_STATUS_IDLE = 99,
	RAMON_STATUS_READY = 85,
	RAMON_STATUS_SETTINGS_ERROR = 1,
	RAMON_STATUS_SETTING_FILAMENT,
	RAMON_STATUS_HV_ON,
	RAMON_STATUS_HV_OFF,
	RAMON_STATUS_OVERVOLTAGE,
	RAMON_STATUS_OVERCURRENT,
	RAMON_STATUS_WAIT_FOR_START,
	RAMON_STATUS_XRAY_CANCELED,
	RAMON_STATUS_UNDERVOLTAGE,
	RAMON_STATUS_UNDERCURRENT,
	RAMON_STATUS_MODE_ERR,
	RAMON_STATUS_CONTROL_INTERRUPTED,
	RAMON_STATUS_MODE_NOT_SETTED,
	RAMON_STATUS_TEMP_ERROR,
	RAMON_STATUS_COOLING_ERROR,
	RAMON_STATUS_BOX_OPENED,
	RAMON_STATUS_MODE_SETTED,
	RAMON_STATUS_TRAINING,
	RAMON_STATUS_EXPOSITION_COMPLETED,
	RAMON_STATUS_FOCUSING_SYSTEM_ERROR = 23
};


#define __STATUS_XRAY_ON( stat ) ( ((stat) == RAMON_STATUS_SETTING_FILAMENT) || ((stat) == RAMON_STATUS_HV_ON) || ((stat) == RAMON_STATUS_MODE_SETTED) )
#define __STATUS_XRAY_OFF( stat ) ( ((stat) != RAMON_STATUS_SETTING_FILAMENT) && ((stat) != RAMON_STATUS_HV_ON) && ((stat) != RAMON_STATUS_MODE_SETTED) )


void
xraySource_Init( UART_HandleTypeDef * huart );

bool
xraySource_IsOn( void );

void
xraySource_ByteReceived( void );

void
xraySource_DataTransmitted( void );

void
xraySource_Loop( void );

void
xraySource_SysTick( void );

void
xraySource_Start( uint32_t voltage, uint32_t current, uint32_t duration );

void
xraySource_Stop( void );

uint32_t
xraySource_ActVoltage( void );

uint32_t
xraySource_ActCurrent( void );

uint8_t 
xraySource_Status ( void );

uint8_t 
xraySource_PrevStatus( void );

bool
xraySource_IsTerminating( void );

uint32_t 
xraySource_SettedVoltage( void );

uint32_t 
xraySource_SettedCurrent( void );

uint32_t 
xraySource_SettedExposure( void );

// callbacks

void
xraySource_StartedCallback( void );

void 
xraySource_StoppedCallback( void );

void
xraySource_StatusUpdatedCallback( void );

void
xraySource_FullStatusUpdatedCallback( void );

void
xraySource_ConnectedCallback( void );

void
xraySource_ConnectionLostCallback( void );

void
xraySource_BoxOpenedCallback( void );

void
xraySource_BoxClosedCallback( void );

void
xraySource_XrayReadyCallback( void );

void
xraySource_StatusReceivedCallback( void );

void
xraySource_InitiationCompleteCallback( void );

bool
xraySource_IsPowerUp( void );

#endif

