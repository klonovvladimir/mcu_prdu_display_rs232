#ifndef PRDU_COOLING_H
#define PRDU_COOLING_H

#include "stdint.h"
#include "stdbool.h"

enum {
		
	PRDU_COOLING_OK = 0,
	PRDU_COOLING_ERROR,
	PRDU_COOLING_DISCONNECTED
	
};



void
prduCooling_Init( void );

bool
prduCooling_IsConnected( void );

void
prduCooling_ConnectedCallback( void );

void
prduCooling_DisconnectedCallback( void );

void
prduCooling_StateChangedCallback( uint16_t status );

uint16_t 
prduCooling_Status( void );

#endif



