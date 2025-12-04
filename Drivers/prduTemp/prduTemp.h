#ifndef PRDU_TEMP
#define PRDU_TEMP


#include "stdint.h"


enum {	
	
	TEMP_STATE_IDLE = 0,
	TEMP_STATE_TEMP_ERROR
	
};

void
prduTemp_Init( void );

uint8_t 
prduTemp_State( void );

void
prduTemp_StateChangedCallback( uint8_t state );


#endif
