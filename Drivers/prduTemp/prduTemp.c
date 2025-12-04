#include "prduTemp.h"
#include "main.h"

#define TEMP_CHECK_INTERVAL 1000

#define __IS_OVERTEMP()  ((USER_GPIO_0_GPIO_Port->IDR & USER_GPIO_0_Pin) != 0)

static timer_t tempCheckTimer;
static uint8_t state = TEMP_STATE_IDLE;




static void
tempCheckTimerTimeout( void * arg );




void
prduTemp_Init( void ) {
	
	timer_Init( &tempCheckTimer );
	tempCheckTimer.timeoutCallback = tempCheckTimerTimeout;
	
	timer_Start( &tempCheckTimer, TEMP_CHECK_INTERVAL );
	
}

uint8_t 
prduTemp_State( void ) {
	
	return state;
	
}

static void
tempCheckTimerTimeout( void * arg ) {
	
	if ( __IS_OVERTEMP() ) {
		
		if ( state == TEMP_STATE_IDLE ) {
			
			state = TEMP_STATE_TEMP_ERROR;
			prduTemp_StateChangedCallback( TEMP_STATE_TEMP_ERROR );
			
		}
		
	}
	else if ( state == TEMP_STATE_TEMP_ERROR ) {
		
		state = TEMP_STATE_IDLE;
		prduTemp_StateChangedCallback( TEMP_STATE_IDLE );
		
	}
	
}


__weak void
prduTemp_StateChangedCallback( uint8_t state ) {
	
	__NOP();
	
}


