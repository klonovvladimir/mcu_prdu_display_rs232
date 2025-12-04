#ifndef DISPLAY_H
#define DISPLAY_H

#include "stdint.h"
#include "display_LL.h"

void
display_Init( UART_HandleTypeDef * inst );

uint8_t
display_CurrentPage( void );


void
display_OnTouchPressed( uint16_t touchId );
void
display_OnTouchReleased( uint16_t touchId );
void
display_OnPageOpened( uint8_t pageNumber );
void
display_OnValueReceived( uint32_t value );
void
display_OnStringReceived( char * str );

#endif
