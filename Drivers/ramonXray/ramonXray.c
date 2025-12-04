#include "ramonXray.h"
#include "string.h"
#include "prduParam.h"

#define RAMON_RX_TIMEOUT 50
#define TX_BUF_LEN 50

#define STATUS_REQUEST_PERIOD_IDLE 600
#define STATUS_REQUEST_PERIOD_XRAY 200

#define RESPONCE_TIMEOUT 500

//#define LONG_TERMINATION

static UART_HandleTypeDef * uart;

static volatile uint8_t rxData;

static volatile uint8_t ramonRxBuf[ 20 ];
static uint8_t rxFrameBuf[ 10 ];

static uint8_t txBuf[ TX_BUF_LEN ];
static uint8_t txFrameBuf[ 10 ];
static uint8_t txSendBuf[ 10 ];

static uint8_t * txStart = txBuf;
static uint8_t * txFin = txBuf;
static uint16_t txFullLen = NULL;

static uint16_t rxFrameCnt = NULL;
static uint8_t currentRxFrameLen = NULL;

static uint32_t timeout = NULL;
static bool timeoutFlg = false;

static uint16_t txPayload = NULL;

static bool transmittionEnable = true;

static uint16_t currentCommand;

static uint32_t actVoltage = 0;
static uint32_t actCurrent = 0;

static uint32_t settedVoltage = 0;
static bool settedVolUpdated = false;
static uint32_t settedCurrent = 0;
static bool settedCurUpdated = false;
static uint32_t settedExp = 0;
static bool settedExpUpdated = false;

static uint8_t ramonStatus;
static uint8_t ramonLastStatus;
static uint8_t ramonPrevStatus = 0xFF;

static timer_t statRequestTim;

static bool termination = false;
static bool sendStop = false;

static bool connected = false;
static bool initiation = true;

static timer_t responceTimer;
static uint8_t responceTimeoutCnt = 0;

static bool powerUp = true;

static void
on_ResponceTimeout( void * arg );

static void
statusUpdated( void );

static void 
setVoltage( uint32_t voltage );

static void
setCurrent( uint32_t current );

static void
setExposure( uint32_t exp );

static uint16_t 
calculateCrc( uint8_t * data, uint8_t payloadLen );

static void
pushCommand( uint16_t command, uint16_t* payload );

static void
analyseFrame( void );

static bool
checkCrc( uint8_t * frame );

static uint16_t
getPayload( uint8_t * data );

static void
statRequestTimTimeout( void * arg );

static void
checkInitiation( void );

void
xraySource_Init( UART_HandleTypeDef * huart ) {
		
	uart = huart;	
	HAL_UART_Receive_IT( uart, (uint8_t*)&rxData, 1 );
	
	timer_Init( &statRequestTim );
	statRequestTim.timeoutCallback = statRequestTimTimeout;
	
	timer_Init( &responceTimer );
	responceTimer.timeoutCallback = on_ResponceTimeout;
	
	pushCommand( RAMON_GET_STATUS, NULL );
	
	timer_Start( &statRequestTim, STATUS_REQUEST_PERIOD_IDLE );
			
}

void
xraySource_Start( uint32_t voltage, uint32_t current, uint32_t duration ) {
	
	termination = false;
	sendStop = false;
	setVoltage( voltage );
	setCurrent( current );
	setExposure( duration );
	pushCommand( RAMON_START, NULL );
	
}

bool
xraySource_IsPowerUp( void ) {
	
	return powerUp;
	
}

bool
xraySource_IsTerminating( void ) {

	return termination;

}

void
xraySource_Stop( void ) {
	
	termination = true;

	if ( __STATUS_XRAY_OFF( ramonStatus ) ) {
		
		sendStop = true;
		
	}
	else {

		pushCommand( RAMON_STOP, NULL );

	}
	
}

static void 
setVoltage( uint32_t voltage ) {
	
	voltage /= 10;
	txPayload = (uint16_t)voltage;
	pushCommand( RAMON_SET_VOLTAGE, &txPayload );
	
}

static void
setCurrent( uint32_t current ) {
	
	if ( prdu_GetParam( PARAM_CURRENT_LIMITS ) == 0 )
		current *= 10;
	else
		current /= 10;
	txPayload = (uint16_t)current;
	pushCommand( RAMON_SET_CURRENT, &txPayload );
	
}

static void
setExposure( uint32_t exp ) {
	
	settedExp = exp;
	txPayload = (uint16_t)exp / 10;
	pushCommand( RAMON_SET_EXP, &txPayload );
	
}


void
xraySource_ByteReceived( void ) {
	
	timeout = RAMON_RX_TIMEOUT;
	
	ramonRxBuf[ rxFrameCnt ] = rxData;
	
	rxFrameCnt++;
	
	HAL_UART_Receive_IT( uart, (uint8_t*)&rxData, 1 );

}

static void
pushCommand( uint16_t command, uint16_t * data ) {
	
	uint8_t fullLen;
	uint8_t crcIndex;
		
	if ( data != NULL ) {
		fullLen = 7;
		crcIndex = 5;
	}
	else  {
		fullLen = 5;
		crcIndex = 3;
	}
	
	if ( (TX_BUF_LEN - txFullLen) < fullLen ) {
		
		return;
		
	}
	
	txFrameBuf[ 0 ] = fullLen;
	txFrameBuf[ 1 ] = (uint8_t)command;
	txFrameBuf[ 2 ] = (uint8_t)( command >> 8 );
	
	if ( data != NULL ) {
		
		txFrameBuf[ 3 ] = (uint8_t)( *data >> 8 );
		txFrameBuf[ 4 ] = (uint8_t)*data;
		
	}
	
	uint16_t crc = calculateCrc( txFrameBuf, fullLen - 2 );

	txFrameBuf[ crcIndex ] = (uint8_t)( crc >> 8 );
	txFrameBuf[ crcIndex + 1 ] = (uint8_t)crc;
	
	for ( uint8_t i = 0; i < fullLen; i++ ) {
		
		*txFin = txFrameBuf[ i ];
		if ( txFin == &txBuf[ TX_BUF_LEN -1 ] )
			txFin = txBuf;
		else
			txFin++;
		
	}
		
	txFullLen += fullLen;
	
}

void
xraySource_DataTransmitted( void ) {
	
	__NOP();
	
}

void
xraySource_Loop( void ) {
	
	if ( transmittionEnable && ( txFullLen != NULL ) ) {
		
		uint8_t frameLen = *txStart;
		if ( frameLen < TX_BUF_LEN ) {
		
			for ( uint8_t i = 0; i < frameLen; i++ ) {
				
				txSendBuf[ i ] = *txStart;
				if ( txStart == &txBuf[ TX_BUF_LEN - 1 ] )
					txStart = txBuf;
				else
					txStart++;
				
			}
			
			currentCommand = __BUFFER_READ_USHORT( txSendBuf + 1 );
			
			HAL_UART_Transmit_IT( uart, txSendBuf, frameLen );
			transmittionEnable = false;
			
			txFullLen -= frameLen;
			
			timer_StartSingle( &responceTimer, RESPONCE_TIMEOUT );
			
		}
		
	}
	
	if ( timeoutFlg ) {
		
		timeoutFlg = false;
		
		memcpy( rxFrameBuf, (uint8_t*)ramonRxBuf, rxFrameCnt );
		
		currentRxFrameLen = rxFrameCnt;
		
		rxFrameCnt = NULL;
		
		transmittionEnable = true;
		
		timer_Stop( &responceTimer );
		
		analyseFrame();
		
	}
	
}

void
xraySource_SysTick( void ) {
	
	if ( timeout ) {
		
		timeout--;
		if ( timeout == NULL )
			timeoutFlg = true;
		
	}
	
}

static void
analyseFrame( void ) {
	
	responceTimeoutCnt = NULL;
	
	uint8_t len = rxFrameBuf[ 0 ];
	
	if ( len != currentRxFrameLen ) {
		return;		
	}
	
	if ( !checkCrc( rxFrameBuf ) ) {
		return;		
	}

	if ( !connected ) {		
		connected = true;		
		xraySource_ConnectedCallback();		
	}
	
	switch ( currentCommand ) {
		 
		case RAMON_START:
			xraySource_StartedCallback();	
			break;
		
		case RAMON_STOP:
			__NOP();
			break;

		case RAMON_GET_ACTUAL_VOLTAGE:
			actVoltage = getPayload( rxFrameBuf ) * 10;			
			break;
		
		case RAMON_GET_ACTUAL_CURRENT:
			if ( prdu_GetParam( PARAM_CURRENT_LIMITS ) == 0 )
				actCurrent = getPayload( rxFrameBuf ) / 10;			
			else
				actCurrent = getPayload( rxFrameBuf ) * 10;
			
			break;
		
		case RAMON_GET_SETTED_VOLTAGE:
			settedVoltage = getPayload( rxFrameBuf ) * 10;
			settedVolUpdated = true;	
			if ( initiation )
				checkInitiation();
			break;
		
		case RAMON_GET_SETTED_CURRENT:
			settedCurrent = getPayload( rxFrameBuf ) / 10;
			settedCurUpdated = true;
			if ( initiation )
				checkInitiation();
			break;
		
		case RAMON_GET_SETTED_EXP:
			settedExp = getPayload( rxFrameBuf ) * 10;
			settedExpUpdated = true;
			if ( initiation )
				checkInitiation();
			break;
		
		case RAMON_GET_STATUS:
			ramonStatus = rxFrameBuf[ 1 ] & ~0x80;
			
			if ( initiation )
				checkInitiation();
		
			xraySource_StatusReceivedCallback();
			
			if ( ramonStatus != ramonPrevStatus ) {
				ramonLastStatus = ramonPrevStatus;
				statusUpdated();
			}
			ramonPrevStatus = ramonStatus;
			break;
	 		
	}

}

static void
statusUpdated( void ) {
	
	bool xrayStopped = ( __STATUS_XRAY_ON( ramonLastStatus ) ) && ( __STATUS_XRAY_OFF( ramonStatus ) );
	
	if ( xrayStopped ) {
		
		termination = false;
		sendStop = false;
		xraySource_StoppedCallback();
		
	}
	
	if ( ramonStatus == RAMON_STATUS_BOX_OPENED ) {
		
		xraySource_BoxOpenedCallback();
		
	}
	else if ( ramonLastStatus == RAMON_STATUS_BOX_OPENED ) {
				
		xraySource_BoxClosedCallback();
		
	}
	
	if ( ramonStatus == RAMON_STATUS_MODE_SETTED )
		xraySource_XrayReadyCallback();
	
	
	if ( powerUp ) {	
		if ( ( ramonStatus == RAMON_STATUS_READY ) || ( ramonStatus == RAMON_STATUS_BOX_OPENED ) ) {		
			powerUp = false;		
		}	
	}
	
	if ( sendStop && __STATUS_XRAY_ON( ramonStatus ) ) {
		
		sendStop = false;
		pushCommand( RAMON_STOP, NULL );
		
	}
		
	xraySource_StatusUpdatedCallback();
	
}

static uint16_t
getPayload( uint8_t * data ) {
	
	uint16_t output_h = (uint16_t)data[ 1 ] & 0x00FF;
	uint16_t output_l = (uint16_t)data[ 2 ] & 0x00FF;
	
	return ( output_h << 8 ) | output_l;
	
}

static bool
checkCrc( uint8_t * frame ) {
	
	uint8_t len = frame[ 0 ];
	
	uint16_t crcCalc = calculateCrc( frame, len - 2 );
	uint16_t crcAct_l = (uint16_t)*( frame + len - 1 );
	uint16_t crcAct_h = (uint16_t)*( frame + len - 2 );
	uint16_t crcAct = ( crcAct_h << 8 ) | crcAct_l;
	
	return crcCalc == crcAct;
	
}
static uint16_t 
calculateCrc( uint8_t * data, uint8_t payloadLen ) {
	
	uint16_t ctrl = 0xFFFF;
	uint16_t poly = 0xA001;
	
	for ( uint8_t i = 0; i < payloadLen; i++ ) {

		ctrl ^= (uint16_t)data[ i ];
		for ( uint8_t j = 0; j < 8; j++ ) {
			
			if ( ctrl & 0x01 )
				ctrl = ( ctrl >> 1 ) ^ poly;
			else 
				ctrl = ctrl >> 1;
			
		}
		
	}
	
	return ctrl;
	
}

__weak void
xraySource_StartedCallback( void ) {
	
	__NOP();
	
}

__weak void 
xraySource_StoppedCallback( void ) {
	
	__NOP();
	
}

__weak void
xraySource_FullStatusUpdatedCallback( void ) {
	
	__NOP();
	
}

__weak void
xraySource_InitiationCompleteCallback( void ) {
	
	__NOP();
	
}

__weak void
xraySource_StatusUpdatedCallback( void ) {
	
	__NOP();
	
}

__weak void
xraySource_ConnectionLostCallback( void ) {
	
	__NOP();
	
}

uint32_t
xraySource_ActVoltage( void ) {
	
	return actVoltage;
	
}

uint32_t
xraySource_ActCurrent( void ) {
	
	return actCurrent;
	
}


uint32_t 
xraySource_SettedVoltage( void ) {
	
	return settedVoltage;
	
}

uint32_t 
xraySource_SettedCurrent( void ) {
	
	return settedCurrent;
	
}

uint32_t 
xraySource_SettedExposure( void ) {
	
	return settedExp;
	
}

uint8_t 
xraySource_Status ( void ) {
	
	return ramonStatus;
	
}

uint8_t 
xraySource_PrevStatus( void ) {
	
	return ramonLastStatus;
	
}

__weak void
xraySource_BoxOpenedCallback( void ) {

	__NOP();
	
}

__weak void
xraySource_BoxClosedCallback( void ) {
	
	__NOP();
	
}

__weak void
xraySource_XrayReadyCallback( void ) {
	
	__NOP();
	
}

__weak void
xraySource_ConnectedCallback( void ) {
	
	__NOP();
	
}


__weak void
xraySource_StatusReceivedCallback( void ) {
	
	__NOP();
	
}

static void
statRequestTimTimeout( void * arg ) {

	if ( initiation ) {
		pushCommand( RAMON_GET_SETTED_VOLTAGE, NULL );
		pushCommand( RAMON_GET_SETTED_CURRENT, NULL );
		pushCommand( RAMON_GET_SETTED_EXP, NULL );		
	}
	else {
		pushCommand( RAMON_GET_ACTUAL_VOLTAGE, NULL );
		pushCommand( RAMON_GET_ACTUAL_CURRENT, NULL );			
	}
	pushCommand( RAMON_GET_STATUS, NULL );
	
}

bool
xraySource_IsOn( void ) {
	
	return ( ramonStatus == RAMON_STATUS_SETTING_FILAMENT ) 
		|| ( ramonStatus == RAMON_STATUS_HV_ON )
		|| ( ramonStatus == RAMON_STATUS_MODE_SETTED );
	
}

static void
on_ResponceTimeout( void * arg ) {
		
	transmittionEnable = true;
	
	if ( connected ) {
	
		responceTimeoutCnt++;
	
		if ( responceTimeoutCnt == 5 ) {
			
			responceTimeoutCnt = 0;
			connected = false;
			initiation = true;
			
			settedVolUpdated = false;
			settedCurUpdated = false;
			settedExpUpdated = false;
			
			xraySource_ConnectionLostCallback();
			
		}
	
	}
	
}

static void
checkInitiation( void ) {
	
	if ( !powerUp
		&& settedVolUpdated 
		&& settedCurUpdated
		&& settedExpUpdated	) {
			
				initiation = false;
				xraySource_InitiationCompleteCallback();
			
			}
	
}
