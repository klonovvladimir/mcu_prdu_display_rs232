#ifndef DISPLAY_COMM_H
#define DISPLAY_COMM_H

#include "main.h"
#include "frame.h"




void 
displayLL_Init( UART_HandleTypeDef * inst );

void
displayLL_SendData( uint8_t * data, uint16_t len );

void
displayLL_ReadyRead( uint8_t * buf, uint16_t len );

void
display_Loop( void );

void
display_SysTick( void );

void
display_RxCpltCallback( void );

void
display_TxCpltCallback( void );

#endif





