#include "display_cmd.h"
#include "display_LL.h"

#define DISPLAY_TX_BUF_SIZE 50

static uint8_t txBuf[ DISPLAY_TX_BUF_SIZE ];

static uint8_t currentPage = 0;


void
displayCmd_OpenPage( uint8_t pageNumber ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "page %dÿÿÿ", pageNumber );
  displayLL_SendData( txBuf, len );
	currentPage = pageNumber;
	
}

uint8_t
displayCmd_Page( void ) {
	
	return currentPage;
	
}

void
displayCmd_SendRaw( char * raw ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%s", raw );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_SetSleep( bool value ) {
 	
	uint16_t len = 0;
	
	if ( value ) {
		
		len = (uint16_t)sprintf( (char*)txBuf, "sleep=1ÿÿÿ" );
		
	}
	else {
		
		len = (uint16_t)sprintf( (char*)txBuf, "sleep=0ÿÿÿ" );
		
	}

	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_SetAutoWakeup( bool value ) {
	
	uint16_t len = 0;
	
	if ( value ) {
		
		len = (uint16_t)sprintf( (char*)txBuf, "thup=1ÿÿÿ" );
		
	}
	else {
		
		len = (uint16_t)sprintf( (char*)txBuf, "thup=0ÿÿÿ" );
		
	}	

	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_SetProgressBar( uint8_t barId, uint8_t value ) {
	
	if ( value > 100 ) {
		
		value = 100;
		
	}
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "j%d.val=%dÿÿÿ", barId, value );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_SetAutoSleep( uint32_t noTouchTime ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "thsp=%dÿÿÿ", noTouchTime );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_WriteText( char * objName, char * text ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%s.txt=\"%s\"ÿÿÿ", objName, text );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_SendRawString( char * text ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%sÿÿÿ", text );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_PrintPic( uint8_t picId, uint16_t x, uint16_t y ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "pic %d,%d,%dÿÿÿ", x, y, picId );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_SetButtonPixmap( char * butName, uint8_t pixmapPressedId, uint8_t pixmapReleasedId ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%s.pic=%dÿÿÿ", butName, pixmapReleasedId );
	displayLL_SendData( txBuf, len );
	
	len = (uint16_t)sprintf( (char*)txBuf, "%s.pic2=%dÿÿÿ", butName, pixmapPressedId );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_SetVar( char * varName, uint32_t value ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%s.val=%dÿÿÿ", varName, value );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_SetPic( char* objName, uint8_t picId ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%s.pic=%dÿÿÿ", objName, picId );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_WriteInt( char* objName, int32_t value ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%s.txt=\"%d\"ÿÿÿ", objName, value );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_WriteFloat( char* objName, float value ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%s.txt=\"%.2f\"ÿÿÿ", objName, value );
	displayLL_SendData( txBuf, len );
	
}


void 
displayCmd_SetBaudrate( displayBaud_t baudrate ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "baud=%dÿÿÿ", baudrate );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_SetOpacity( char * objName, uint8_t opacity ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%s.aph=%dÿÿÿ", objName, opacity );
	displayLL_SendData( txBuf, len );
	
}

void
displayCmd_StartTimer( char * objName, uint16_t timeout ) {
	
	uint16_t len = (uint16_t)sprintf( (char*)txBuf, "%s.tim=%dÿÿÿ", objName, timeout );
	displayLL_SendData( txBuf, len );
	
	len = (uint16_t)sprintf( (char*)txBuf, "%s.en=1ÿÿÿ", objName );
	displayLL_SendData( txBuf, len );
	
}

