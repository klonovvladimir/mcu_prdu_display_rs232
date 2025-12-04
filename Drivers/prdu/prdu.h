#ifndef PRDU_H
#define PRDU_H

#include "rap_error.h"
#include "stdint.h"
#include "stdbool.h"

enum {
	
	PRDU_INIT_FINDING_SOUCSE = 0,
	PRDU_INIT_WAIT_FOR_READY,
	PRDU_INIT_COMPLETE
	
};

enum {
	
	PRDU_XRAY_FILAMENT = 0,
	PRDU_XRAY_ON,
	PRDU_XRAY_READY,
	PRDU_XRAY_TERMINATION
	
};

void 
prdu_Init( void );

void
prdu_Loop( void );

void
prdu_SysTick( void );

uint32_t 
prdu_RemainingTimeSec( void );

rapError_t
prdu_StartXray( uint32_t voltage, uint32_t current, uint32_t duration );

void
prdu_StopXray( void );

void
prdu_RequestStatus( void );

uint32_t
prdu_SettedVoltage( void );

uint32_t
prdu_SettedCurrent( void );

uint32_t
prdu_SettedExp( void );

uint32_t 
prdu_ActVoltage( void );

uint32_t 
prdu_ActCurrent( void );

void
prdu_SendStartAckByTcp( void );

void
prdu_SendStopAckByTcp( void );

void
prdu_CalculateExp( uint32_t voltage_kv, uint32_t dose_g, uint32_t * current_ma, uint32_t * exp_s );

void
prdu_SendCurrentMode( void );

bool
prdu_ConnectedWithPC( void );

void 
prdu_SetMode( uint32_t voltage, uint32_t current, uint32_t exp );

#endif





