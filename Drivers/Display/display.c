#include "display.h"
#include "display_cmd.h"
#include "usart.h"
#include "statusled.h"

enum {
	
	EVENT_TOUCH = 0x65,
	EVENT_PAGE_OPENED = 0x66,
	EVENT_GET_STRING = 0x70,
	EVENT_GET_VALUE = 0x71
	
};

static void
display_TouchEventHandler( uint8_t * buf, uint16_t len );
static void
display_PageOpenedEventHandler( uint8_t * buf, uint16_t len );
static void
display_ValueReceivedEventHandler( uint8_t * buf, uint16_t len );


void
display_Init( UART_HandleTypeDef * inst ) {
	
	displayLL_Init( inst );
	
}

void
displayLL_ReadyRead( uint8_t * buf, uint16_t len ) {
	
	uint8_t event = *buf;		
	
	switch ( event ) {
		
		case EVENT_TOUCH:
			display_TouchEventHandler( buf, len );
			break;
		
		case EVENT_PAGE_OPENED:
			display_PageOpenedEventHandler( buf, len );
			break;
		
		case EVENT_GET_VALUE:
			display_ValueReceivedEventHandler( buf, len );
			break;
		
		case EVENT_GET_STRING:
			display_OnStringReceived( (char*)( buf + 1 ) );
			break;
		
	}
	
}


static void
display_TouchEventHandler( uint8_t * buf, uint16_t len ) {
	
	uint16_t touchId = (uint16_t)buf[ 1 ] | ( (uint16_t)buf[ 2 ] << 8 );

	bool pressed = (bool)buf[ 3 ];
	
	if ( pressed ) {
				
		display_OnTouchPressed( touchId );
		
	}
	else {

		display_OnTouchReleased( touchId );

	}
	
}

static void
display_PageOpenedEventHandler( uint8_t * buf, uint16_t len ) {
	
	uint8_t pageNum = buf[ 1 ];
	display_OnPageOpened( pageNum );
	
}

static void
display_ValueReceivedEventHandler( uint8_t * buf, uint16_t len ) {
	
	uint32_t value = __BUFFER_READ_UINT( buf + 1 );
	display_OnValueReceived( value );
	
}

__weak void
display_OnTouchPressed( uint16_t touchId ) {
	
	UNUSED( touchId );
	
}

__weak void
display_OnValueReceived( uint32_t value ) {
	
	UNUSED( value );
	
}

__weak void
display_OnStringReceived( char * str ) {
	
	UNUSED( str );
	
}

__weak void
display_OnTouchReleased( uint16_t touchId ) {
	
	UNUSED( touchId );
	
}

__weak void
display_OnPageOpened( uint8_t pageNumber ) {
	
	UNUSED( pageNumber );
	
}

