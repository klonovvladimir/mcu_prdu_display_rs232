#include "prduCooling.h"
#include "main.h"

#define COOLING_SCAN_PERIOD 200
#define DISCONNECTION_TIMEOUT 1500

#define IS_COOLING_OK_BREAKOVER() ((USER_GPIO_0_GPIO_Port->IDR & USER_GPIO_0_Pin) == 0)
#define IS_COOLING_ERR_BREAKOVER() ((USER_GPIO_1_GPIO_Port->IDR & USER_GPIO_1_Pin) == 0)

static timer_t coolingTimer;
static timer_t coolingDisconnectedTimer;
static bool coolingSystemConnected;

static bool coolingOkCur = false;
static bool coolingOkPrev = false;
static bool coolingErrCur = false;

static uint16_t status = PRDU_COOLING_OK;

static void
coolingTimerTimeout( void * arg );

static void
coolingDisconnectedTimerTimeout( void * arg );

void
prduCooling_Init( void ) {
	
	coolingOkCur = IS_COOLING_OK_BREAKOVER();
	coolingOkPrev = coolingOkCur;
	
	coolingErrCur = IS_COOLING_ERR_BREAKOVER();
	
	if ( coolingOkCur != coolingErrCur ) {
		
		coolingSystemConnected = true;
		
		if ( coolingOkCur )
			status = PRDU_COOLING_OK;
		else
			status = PRDU_COOLING_ERROR;
		
	}
	else 
		status = PRDU_COOLING_DISCONNECTED;
	
	timer_Init( &coolingTimer );
	coolingTimer.timeoutCallback = coolingTimerTimeout;
	timer_Start( &coolingTimer, COOLING_SCAN_PERIOD );
	
	timer_Init( &coolingDisconnectedTimer );
	coolingDisconnectedTimer.timeoutCallback = coolingDisconnectedTimerTimeout;
	
}

bool
prduCooling_IsConnected( void ) {
	
	return coolingSystemConnected;
	
}

static void
coolingTimerTimeout( void * arg ) {
	
	bool connectedEvent = false;
	
	coolingOkCur = IS_COOLING_OK_BREAKOVER();
	coolingErrCur = IS_COOLING_ERR_BREAKOVER();
	
	if ( coolingOkCur == coolingErrCur ) {
				
		if ( coolingSystemConnected && (!coolingDisconnectedTimer.enable) ) {
			
			timer_StartSingle( &coolingDisconnectedTimer, DISCONNECTION_TIMEOUT );
			
		}
		
	}
	else {
		
		if ( !coolingSystemConnected ) {		
			coolingSystemConnected = true;
			connectedEvent = true;
		}
		
		if ( coolingDisconnectedTimer.enable ) {

			timer_Stop( &coolingDisconnectedTimer );

		}

		if ( coolingOkCur )
			status = PRDU_COOLING_OK;
		else
			status = PRDU_COOLING_ERROR;
		
		if ( coolingOkCur != coolingOkPrev ) {
			
			prduCooling_StateChangedCallback( status );			

		}

	}
		
	coolingOkPrev = coolingOkCur;
	
	if ( connectedEvent ) {
		
		prduCooling_ConnectedCallback();
		
	}
	
}

uint16_t 
prduCooling_Status( void ) {
	
	return status;
	
}

static void
coolingDisconnectedTimerTimeout( void * arg ) {
	
	coolingSystemConnected = false;		
	status = PRDU_COOLING_DISCONNECTED;
	prduCooling_DisconnectedCallback();

}

__weak void
prduCooling_ConnectedCallback( void ) {

	__NOP();
	
}

__weak void
prduCooling_DisconnectedCallback( void ) {

	__NOP();
	
}

__weak void
prduCooling_StateChangedCallback( uint16_t status ) {

	UNUSED( status	);
	
}


