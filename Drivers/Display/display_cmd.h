#ifndef DISPLAY_CMD_H
#define DISPLAY_CMD_H

#include "stdint.h"
#include "stdbool.h"
#include "stdio.h"


typedef enum {
	
	BAUD_2400 = (uint32_t)2400,
	BAUD_4800 = (uint32_t)4800,
	BAUD_9600 = (uint32_t)9600,
	BAUD_19200 = (uint32_t)19200,
	BAUD_31250 = (uint32_t)31250,
	BAUD_38400 = (uint32_t)38400,
	BAUD_57600 = (uint32_t)57600,
	BAUD_115200 = (uint32_t)115200,
	BAUD_230400 = (uint32_t)230400,
	BAUD_250000 = (uint32_t)250000,
	BAUD_256000 = (uint32_t)256000,
	BAUD_512000 = (uint32_t)512000,
	BAUD_921600 = (uint32_t)921600	
	
} displayBaud_t;



void
displayCmd_SetSleep( bool value );
void
displayCmd_SetAutoWakeup( bool value );
void
displayCmd_OpenPage( uint8_t pageNumber );
void
displayCmd_SetAutoSleep( uint32_t noTouchTime );
void
displayCmd_WriteText( char * objName, char * text );
void
displayCmd_WriteInt( char* objName, int32_t value );
void
displayCmd_WriteFloat( char* objName, float value );
void 
displayCmd_SetBaudrate( displayBaud_t baudrate );
void
displayCmd_SetProgressBar( uint8_t barId, uint8_t value );
void
displayCmd_SendRawString( char * text );
void
displayCmd_SetButtonPixmap( char * butName, uint8_t pixmapPressedId, uint8_t pixmapReleasedId );
uint8_t
displayCmd_Page( void );
void
displayCmd_SetPic( char* objName, uint8_t picId );
void
displayCmd_PrintPic( uint8_t picId, uint16_t x, uint16_t y );
void
displayCmd_SetVar( char * varName, uint32_t value );
void
displayCmd_SendRaw( char * raw );
void
displayCmd_SetOpacity( char * objName, uint8_t opacity );
void
displayCmd_StartTimer( char * objName, uint16_t timeout );

#endif
