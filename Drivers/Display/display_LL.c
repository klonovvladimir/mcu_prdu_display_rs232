#include "usart.h"
#include "stdbool.h"
#include "display_LL.h"

#define DATA_RECEIVED_TIMEOUT_MILLIS 5
#define FRAME_BUFFER_SIZE 30
#define DISPLAY_RX_BUF_SIZE	100

static UART_HandleTypeDef * display_uart = NULL;

static uint8_t rxBuf[ DISPLAY_RX_BUF_SIZE ];
static uint8_t numberOfFrames = NULL;
static uint8_t frameBuffer[ FRAME_BUFFER_SIZE ] = { NULL };
static uint8_t rxBufEofCnt = NULL;
uint16_t frameBufLen = NULL;

bool bufferOverload = false;

static slot loop_sl, sysTick_sl;

static uint8_t * rxPointerEnd;
static uint8_t * rxPointerStart;

static uint32_t timeoutCnt = NULL;
static bool lineIsFree = true;

static uint16_t totalLen = NULL;
static uint8_t frameLen = NULL;
volatile static bool transmissionReady = true;

static err_t 
displayLL_LoadFrame( void );
static void
displayLL_OnByteReceived( void );

void 
displayLL_Init( UART_HandleTypeDef * inst ) {
		
	display_uart = inst;
	
	rxPointerStart = rxBuf;
	rxPointerEnd = rxBuf;
	
	HAL_UART_Receive_IT( display_uart, rxPointerStart, 1);	
	
}

void
display_Loop( void ) {
	
	if ( ( numberOfFrames != NULL ) && lineIsFree ) {
		
		if ( displayLL_LoadFrame() == ERR_OK ) {
								
			numberOfFrames--;
						
			if ( numberOfFrames == NULL ) {
				
				totalLen = NULL;
				rxPointerStart = rxPointerEnd;
				
			}
			else {
				
				totalLen -= frameBufLen;
				
			}

			displayLL_ReadyRead( frameBuffer, frameBufLen );
			
		}
		else {
			
			numberOfFrames = NULL;
			rxPointerStart = rxPointerEnd;
			totalLen = NULL;
			
		}
			
	}
		
}

void
displayLL_SendData( uint8_t * data, uint16_t len ) {
	
	HAL_UART_Transmit( display_uart, data, len, 500 );
	
}

static err_t 
displayLL_LoadFrame( void ) {
	
	uint16_t lenCnt = NULL;
		
	uint8_t eofCnt = NULL;
	
	while ( lenCnt < FRAME_BUFFER_SIZE ) {
		
		frameBuffer[ lenCnt ] = *rxPointerStart;
		
		if ( *rxPointerStart == 0xFF ) {
			
			eofCnt++;
			
		}
		else {
			
			eofCnt = 0;
			
		}
		
		*rxPointerStart = NULL;
		
		lenCnt++;
		
		if ( rxPointerStart == ( rxBuf + DISPLAY_RX_BUF_SIZE - 1 ) ) {
			
			rxPointerStart = rxBuf;
			
		}
		else {
			
			rxPointerStart++;
			
		}
		
		if ( eofCnt >= 3 ) {
			
			frameBufLen = lenCnt;
			return ERR_OK;
			
		}
	
	}
		
	return ERR_ERROR;
	
}

void 
display_SysTick( void ) {
	
	if ( timeoutCnt ){
  
    timeoutCnt--;
    
    if( !timeoutCnt ) {
      
      lineIsFree = true;
      
    }

  }
	
}

__weak void
displayLL_ReadyRead( uint8_t * buf, uint16_t len ) {
	
	UNUSED( buf );
	UNUSED( len );
	
}

void
display_RxCpltCallback( void ) {
	
	displayLL_OnByteReceived();
	
}

void
display_TxCpltCallback( void ) {
	
	transmissionReady = true;
	
}

static void
displayLL_OnByteReceived( void ) {
			
	lineIsFree = false;
	
	frameLen++;
	
	if ( *rxPointerEnd == 0xFF ) {
		
		rxBufEofCnt++;
		
	}
	else {
		
		rxBufEofCnt = NULL;
		
	}

	if ( rxBufEofCnt >= 3 ) {
		
		numberOfFrames++;
		frameLen = NULL;
		rxBufEofCnt = NULL;
		
	}
	
	totalLen++;	
	
	if ( totalLen >= DISPLAY_RX_BUF_SIZE ) {
		
		bufferOverload = true;
		
	}
	
	if ( rxPointerEnd == &rxBuf[ DISPLAY_RX_BUF_SIZE - 1 ] ) {
		
		rxPointerEnd = rxBuf;
		
	}
	else {
		
		rxPointerEnd++;
		
	}	
	
	HAL_UART_Receive_IT( display_uart, rxPointerEnd, 1 );
	
	timeoutCnt = DATA_RECEIVED_TIMEOUT_MILLIS;
	
}






