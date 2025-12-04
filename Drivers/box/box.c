#include "box.h"
#include "main.h"
#include "prduParam.h"

#define BOX_CHECK_INTERVAL	200



timer_t updateTim;

static bool boxCur = false;
static bool boxPrev = false;

static bool polCur = false;
static bool polPrev = false;

static bool firstMeasure = true;


static void
on_UpdateTimTimeout( void * arg );

static void
checkBox( void );

static void
checkPolarity( void );





void
box_Init( void ) {
	
	box_UpdateState();

	timer_Init( &updateTim );
	updateTim.timeoutCallback = on_UpdateTimTimeout;
	timer_Start( &updateTim, BOX_CHECK_INTERVAL );
		
	if ( boxCur )
		boxOpenedCallback();
	else 
		boxClosedCallback();
	
}

bool
box_IsOpened( void ) {
	
	return boxCur;
	
}

// IT Handler

void 
box_UpdateState( void ) { 
	
	uint32_t outputPolarity = prdu_GetParam( PARAM_IL_POLARITY );
	
	// default true - open, false - close, true - close (output)
	bool input = (BOX_IN_GPIO_Port->IDR & BOX_IN_Pin) != 0;
	bool inputInv = (BOX_POL_GPIO_Port->IDR & BOX_POL_Pin) == 0;
	bool outputInv = outputPolarity == INTERLOCK_NC;
	
	boxCur = input != inputInv;
	
	if ( boxCur != outputInv ) {
		BOX_OUT_GPIO_Port->ODR |= BOX_OUT_Pin;
	}
	else {
		BOX_OUT_GPIO_Port->ODR &= ~BOX_OUT_Pin;
	}
	
	if ( firstMeasure ) {
		
		firstMeasure = false;
		boxPrev = boxCur;
		
	}
	
	/*
	if ( BOX_IN_GPIO_Port->IDR & BOX_IN_Pin ) {
		
		if ( BOX_POL_GPIO_Port->IDR & BOX_POL_Pin ) {
			if ( outputPolarity == INTERLOCK_NC )
				BOX_OUT_GPIO_Port->ODR |= BOX_OUT_Pin;
			else
				BOX_OUT_GPIO_Port->ODR &= ~BOX_OUT_Pin;
			boxCur = true;
		}
		else {
			if ( outputPolarity == INTERLOCK_NC )
				BOX_OUT_GPIO_Port->ODR &= ~BOX_OUT_Pin;
			else 
				BOX_OUT_GPIO_Port->ODR |= BOX_OUT_Pin;
			boxCur = false;
		}
		
	}
	else {
		
		if ( BOX_POL_GPIO_Port->IDR & BOX_POL_Pin ) {
			if ( outputPolarity == INTERLOCK_NC )
				BOX_OUT_GPIO_Port->ODR &= ~BOX_OUT_Pin;
			else 
				BOX_OUT_GPIO_Port->ODR |= BOX_OUT_Pin;
			boxCur = false;
		}
		else {
			if ( outputPolarity == INTERLOCK_NC )
				BOX_OUT_GPIO_Port->ODR |= BOX_OUT_Pin;
			else
				BOX_OUT_GPIO_Port->ODR &= ~BOX_OUT_Pin;
			boxCur = true;
		}
				
	}
	*/
}

static void
checkBox( void ) {
	
	if ( boxPrev && !boxCur ) {
		
		boxClosedCallback();
		
	}
	else if ( !boxPrev && boxCur ) {
		
		boxOpenedCallback();
		
	}
	
	boxPrev = boxCur;
	
}

static void
checkPolarity( void ) {
/*	
	if ( BOX_POL_GPIO_Port->IDR & BOX_POL_Pin )
		polCur = true;
	else
		polCur = false;
		
	if( polPrev != polCur ) {
		
		boxCur = !boxCur;
		boxPrev = !boxPrev;
		
	}
	
	polPrev = polCur;
*/	
}

static void
on_UpdateTimTimeout( void * arg ) {
	
	checkBox();
	checkPolarity();
	
}

__weak void
boxOpenedCallback( void ) {
	
	__NOP();
	
}

__weak void 
boxClosedCallback( void ) {
	
	__NOP();
	
}


