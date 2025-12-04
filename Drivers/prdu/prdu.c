#include "prdu.h"
#include "tcp.h"
#include "udp.h"
#include "statusled.h"
#include "rap_cmd.h"
#include "rap_paramDef.h"
#include "eeprom.h"
#include "prduGui.h"
#include "usart.h"
#include "box.h"
#include "prduCooling.h"
#include "prduTemp.h"

#include "prduParam.h"
#include "ramonXray.h"




#define CONN_STATUS_DISCONNECTED 	0x0400
#define CONN_STATUS_CONNECTED 		0x0000

#define UDP_PC_PORT			50001
#define UDP_DEVICE_PORT 50000
#define UDP_DISCOVERY_KEY 0x77629953
#define UDP_DEVICE_TYPE 4

#define RAP_TCP_PORT_1 50034
#define RAP_TCP_PORT_2 50045
#define RAP_TCP_PORT_3 50046

#define RAP_SERVICE_TCP_PORT 50035

#define MODEL 3
#define BOARD_VERSION 1

#define POINTS_TABLE_SIZE 13

tcp_t tcpServNetconn;
tcp_t tcpNetconn;

udp_t udpNetconn;

static uint8_t mac[ 6 ] = { NULL, NULL, NULL, NULL, NULL };
static uint8_t ip[ 4 ] = { 192, 168, 10, 20 };
static uint8_t ipNew[ 4 ] = { NULL, NULL, NULL, NULL };

static uint32_t voltageBuf, currentBuf, expBuf;
static uint32_t voltageActBuf, currentActBuf;

static uint16_t status = 0x0000;
static uint16_t connectionStatus = CONN_STATUS_DISCONNECTED;

static timer_t exposureTimer;
static uint32_t exposureCnt = 0;
static bool exposureFinished = false;
static bool updateRemainingTime = false;

static timer_t checkConnTim;

static uint8_t voltageTable[ POINTS_TABLE_SIZE ] = {40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 100};
static float doseTable[ POINTS_TABLE_SIZE ] = {0.879F, 1.105F, 1.255F, 1.42F, 1.557F, 1.695F, 1.83F, 1.95F, 2.096F, 2.22F, 2.352F, 2.485F, 2.614F};

static uint32_t lastDose = 0;

static void
prdu_AnalyseTcpFrame( tcp_t * tcp );

static void 
prdu_AnalyseServTcpFrame( tcp_t * tcp );

static err_t
prdu_AnalyseStandartTcpCommand( tcp_t * tcp );

static err_t
prdu_AnalyseServiceTcpCommand( tcp_t * tcp );

static void
rap_SetParameterHandler( tcp_t * tcp );

static void 
xrayStartHandler( tcp_t * tcp );

static void 
xrayStopHandler( tcp_t * tcp );

static void
getParamHandler( tcp_t * tcp );

static void
xrayGetStatusHandler( tcp_t * tcp );

static void
setModeHandler( tcp_t * tcp );

void
onTcpConnected( tcp_t * tcp );

void
onTcpDisconnected( tcp_t * tcp );

static void
tcpSendError(  tcp_t * tcp, uint16_t errorCode );

static rapError_t
checkXrayParameters( uint32_t voltage, uint32_t current, uint32_t exposure );

static void
sendInfo( tcp_t * tcp );

static void
sendPeriph( tcp_t * tcp );

static void
sendCalibrations( tcp_t * tcp );

static void
prdu_AnalyseUdpFrame( udp_t * udp );

static void
discoveryHandler( udp_t * udp );

static void 
on_CheckConnTimeout( void * arg );

static void
on_tcpTimeout( tcp_t *tcp );







void 
prdu_Init( void ) {
	
	prdu_InitParameters();	
	prduGui_Init();
	
	HAL_Delay( 500 );
	
	switch ( prdu_GetParam( PARAM_GPIO_MODE ) ) {
		
		case PARAM_GPIO_MODE_COOLER: prduCooling_Init(); break;
		case PARAM_GPIO_MODE_TEMP_SENS: prduTemp_Init(); break;
		default: __NOP(); break;
		
	}
			
	xraySource_Init( &UART_RAMON );
	
	prduGui_InitiationStatusUpdated( PRDU_INIT_FINDING_SOUCSE );
	
	eeprom_GetMacEUI48( mac );
	
	eeprom_Read( EEPROM_IP_ADDR, ipNew, EEPROM_IP_SIZE );
		
	uint32_t deviceId = __BUFFER_READ_UINT( mac + 2 );
	
	if ( deviceId != 0xFFFFFFFF )
		device_SetId( deviceId );
	
	HAL_Delay( 100 );
	
	if ( w5500_IsIpCorrect( ipNew ) )		
		w5500_init( &W5500_SPIH, ipNew, mac );
	else
		w5500_init( &W5500_SPIH, ip, mac );
	
	tcp_Config( &tcpNetconn, RAP_TCP_PORT_1 );
		
	tcpNetconn.on_connected = onTcpConnected;	
	tcpNetconn.on_disconnected = onTcpDisconnected;	
	tcpNetconn.on_dataReceived = prdu_AnalyseTcpFrame;
	tcpNetconn.on_timeout = on_tcpTimeout;
	
	tcp_Config( &tcpServNetconn, RAP_SERVICE_TCP_PORT );
	
	tcpServNetconn.on_connected = onTcpConnected;	
	tcpServNetconn.on_disconnected = onTcpDisconnected;	
	tcpServNetconn.on_dataReceived = prdu_AnalyseServTcpFrame;
	tcpServNetconn.on_timeout = on_tcpTimeout;
	
	udp_Config( &udpNetconn, UDP_DEVICE_PORT );
	udpNetconn.on_dataReceived = prdu_AnalyseUdpFrame;
	
	timer_Init( &checkConnTim );
	checkConnTim.timeoutCallback = on_CheckConnTimeout;	
	
}

void
w5500_LinkDownCallback( void ) {
	
	prdu_StopXray();
	tcp_DisconnectAll();	
	timer_Stop( &checkConnTim );	
	
}

static void
on_tcpTimeout( tcp_t *tcp ) {
	
	if ( tcp_NumberOfConnections() == 0 )
		timer_Stop( &checkConnTim );	
	
}


static void
on_CheckConnTimeout( void * arg ) {
	
	tcp_t * inst = tcp_Queue();
	
	while ( inst->nextNode != NULL ) {
		
		if ( tcp_IsConnected( inst ) ) {
			
			w5500_writeOneByte( inst->socket.socketRegisterBlock, Sn_CR, Sn_CR_SEND_KEEP );
			
		}
		
		inst = inst->nextNode;
		
	}
	
	if ( tcp_IsConnected( inst ) ) {
			
			w5500_writeOneByte( inst->socket.socketRegisterBlock, Sn_CR, Sn_CR_SEND_KEEP );
			
	}	
	
}


static void
discoveryHandler( udp_t * udp ) {
	
	uint8_t * txBuf = w5500_GetTxBuf();
	
	__BUFFER_WRITE_UINT( txBuf, UDP_DISCOVERY_KEY );
	__BUFFER_WRITE_USHORT( txBuf + 4, UDP_DEVICE_TYPE );
	__BUFFER_WRITE_USHORT( txBuf + 6, 4 ); // number of tcp ports
	
	__BUFFER_WRITE_USHORT( txBuf + 8, RAP_TCP_PORT_1 );
	__BUFFER_WRITE_USHORT( txBuf + 10, RAP_TCP_PORT_2 );
	__BUFFER_WRITE_USHORT( txBuf + 12, RAP_TCP_PORT_3 );
	__BUFFER_WRITE_USHORT( txBuf + 14, RAP_SERVICE_TCP_PORT );
	
	udp_SendData( udp, udp->lastRemote.ip, UDP_PC_PORT, txBuf, 16 );
	
}

void
prdu_Loop( void ) {
	
	w5500_Loop();
	tcp_Loop();
	udp_Loop();
	
	
	if ( updateRemainingTime ) {
		
		updateRemainingTime = false;
		prduGui_UpdateRemainingTime();		
		
	}
	
	if ( exposureFinished ) {
		
		prdu_StopXray();
		
	}

}

static void
prdu_AnalyseUdpFrame( udp_t * udp ) {
	
	uint32_t key = __BUFFER_READ_UINT( udp->socket.rxData );
	
	if ( key == UDP_DISCOVERY_KEY ) {
		
		discoveryHandler( udp );
		
	}
#if 0
	else {
		
		switch( UDP_RECEIVED_COMMAND ) {
			
			case UDP_COMMAND_SET_IP:
				setIpHandler( udp );
				break;
			
		}	
		
	}
#endif	
}


static void
prdu_AnalyseTcpFrame( tcp_t * tcp ) {
	
	err_t err = prdu_AnalyseStandartTcpCommand( tcp );
	
	if ( err == ERR_ERROR )
		tcpSendError( tcp, RAP_ERR_INCORRECT_COMMAND );
		
}

static void 
prdu_AnalyseServTcpFrame( tcp_t * tcp ) {
	
	err_t err = prdu_AnalyseStandartTcpCommand( tcp );
	
	if ( err == ERR_ERROR ) {
		
		err = prdu_AnalyseServiceTcpCommand( tcp );
		
		if ( err == ERR_ERROR )
			tcpSendError( tcp, RAP_ERR_INCORRECT_COMMAND );
		
	}
	
}

static err_t
prdu_AnalyseStandartTcpCommand( tcp_t * tcp ) {
	
	uint16_t command = __BUFFER_READ_USHORT( tcp->socket.rxData );
	switch( command ) {
			
		case RAP_INFO: sendInfo( tcp ); break;		
		case RAP_XRAY_START: xrayStartHandler( tcp ); break;		
		case RAP_XRAY_STOP: xrayStopHandler( tcp ); break;		
		case RAP_GET_STATUS: xrayGetStatusHandler( tcp ); break;		
		case RAP_GET_PARAMETER: getParamHandler( tcp ); break;		
		case RAP_SET_MODE: setModeHandler( tcp ); break;
		case RAP_GET_MODE: prdu_SendCurrentMode(); break;
		case RAP_SERV_GET_PERIPH: sendPeriph( tcp ); break;		
		case RAP_SERV_GET_POINTS: sendCalibrations( tcp ); break;		
		default: return ERR_ERROR;
		
	}
	
	return ERR_OK;
	
}

static err_t
prdu_AnalyseServiceTcpCommand( tcp_t * tcp ) {
	
	uint16_t command = __BUFFER_READ_USHORT( tcp->socket.rxData );
	
	switch( command ) {
			
		case RAP_SERV_SET_PARAMETER: rap_SetParameterHandler( tcp ); break;
		default: return ERR_ERROR; 
		
	}
	
	return ERR_OK;	
}

static void
sendPeriph( tcp_t * tcp ) {
	
	uint8_t * txBuf = w5500_GetTxBuf();
	
	__BUFFER_WRITE_USHORT( txBuf, RAP_SERV_GET_PERIPH );
	tcp_SendData( tcp, txBuf, 2 );
	
}

static void
sendCalibrations( tcp_t * tcp ) {
	
	uint8_t * txBuf = w5500_GetTxBuf();
	
	__BUFFER_WRITE_USHORT( txBuf, RAP_SERV_GET_POINTS );
	txBuf[ 2 ] = NULL;
	tcp_SendData( tcp, txBuf, 3 );
		
}


static void
tcpSendError(  tcp_t * tcp, uint16_t errorCode ) {
	
	uint16_t command = __BUFFER_READ_USHORT( tcp->socket.rxData );
	
	uint8_t * txBuf = w5500_GetTxBuf();
	__BUFFER_WRITE_USHORT( txBuf, command );
	__BUFFER_WRITE_USHORT( txBuf + 2, errorCode );
	
	tcp_SendData( tcp, txBuf, 4 );
	
}

static void 
xrayStartHandler( tcp_t * tcp ) {
			
	uint32_t voltage, current, exp;
	
	uint8_t * payload = tcp->socket.rxData + 3;
	
	voltage = __BUFFER_READ_UINT( payload );
	current = __BUFFER_READ_UINT( payload + 4 );
	exp = __BUFFER_READ_UINT( payload + 8 );
	
	rapError_t err = prdu_StartXray( voltage, current, exp );
	
	uint8_t * txBuf = w5500_GetTxBuf();

	__BUFFER_WRITE_USHORT( txBuf, RAP_XRAY_START );
	__BUFFER_WRITE_USHORT( txBuf + 2, err);
	__BUFFER_WRITE_UINT( txBuf + 5, voltage );
	__BUFFER_WRITE_UINT( txBuf + 9, current );
	__BUFFER_WRITE_UINT( txBuf + 13, exp );
					
	tcp_SendData( tcp, txBuf, 17 );

	
}

static void 
xrayStopHandler( tcp_t * tcp ) {
	
	prdu_StopXray();
#if 0
	uint8_t * txBuf = w5500_GetTxBuf();

	__BUFFER_WRITE_USHORT( txBuf, RAP_XRAY_STOP );
	__BUFFER_WRITE_USHORT( txBuf + 2, RAP_ERR_NO_ERROR );
					
	tcp_SendData( tcp, txBuf, 4 );	
#endif
}

void
prdu_SendStop( void ) {
	
	
	
}

void
prdu_SendStartAckByTcp( void ) {
	
	if ( !tcp_IsConnected( &tcpNetconn ) )
		return;

	uint8_t * txBuf = w5500_GetTxBuf();
	
	__BUFFER_WRITE_USHORT( txBuf, RAP_XRAY_START );
	__BUFFER_WRITE_USHORT( txBuf + 2, RAP_ERR_NO_ERROR);
	__BUFFER_WRITE_UINT( txBuf + 5, prdu_SettedVoltage() );
	__BUFFER_WRITE_UINT( txBuf + 9, prdu_SettedCurrent() );
	__BUFFER_WRITE_UINT( txBuf + 13, prdu_SettedExp() );
	
	tcp_SendData( &tcpNetconn, txBuf, 17 );
	
	prduGui_UpdateXrayParameters();
	
}

static void
sendInfo( tcp_t * tcp ) {
	
	uint8_t * txBuf = w5500_GetTxBuf();	
	
	__BUFFER_WRITE_USHORT( txBuf, RAP_INFO );
	__BUFFER_WRITE_USHORT( txBuf + 2, RAP_ERR_NO_ERROR );
	__BUFFER_WRITE_UINT( txBuf + 4, device_GetId() );	
	__BUFFER_WRITE_USHORT( txBuf + 8, SOFTWARE_VERSION );
	__BUFFER_WRITE_USHORT( txBuf + 10, NULL );
	__BUFFER_WRITE_USHORT( txBuf + 12, MODEL );
	__BUFFER_WRITE_USHORT( txBuf + 14, BOARD_VERSION );
	
	tcp_SendData( tcp, txBuf, 16 );
	
}

void
prdu_SendStopAckByTcp( void ) {
				
	uint8_t * txBuf = w5500_GetTxBuf();
	
	__BUFFER_WRITE_USHORT( txBuf, RAP_XRAY_STOP );
	__BUFFER_WRITE_USHORT( txBuf + 2, RAP_ERR_NO_ERROR);
	
	tcp_SendToAll( txBuf, 4 );
	
}

static void
xrayGetStatusHandler( tcp_t * tcp ) {
			
	uint8_t * txBuf = w5500_GetTxBuf();
	
	__BUFFER_WRITE_USHORT( txBuf, RAP_GET_STATUS );
	__BUFFER_WRITE_USHORT( txBuf + 2, RAP_ERR_NO_ERROR);
	__BUFFER_WRITE_USHORT( txBuf + 4, status | connectionStatus );
	__BUFFER_WRITE_UINT( txBuf + 6, voltageActBuf );
	__BUFFER_WRITE_UINT( txBuf + 10, currentActBuf );
	__BUFFER_WRITE_UINT( txBuf + 14, /*current exp time*/0 );
	__BUFFER_WRITE_USHORT( txBuf + 18, 0 );
	
	tcp_SendData( tcp, txBuf, 20 );
	
}

void
onTcpConnected( tcp_t * tcp ) {
	
	if ( 1 ==  tcp_NumberOfConnections() ) {		
		
		timer_Start( &checkConnTim, 500 );
	
		statusled_Set();
		prduGui_DeviceConnected();
	
	}
		
}

void
onTcpDisconnected( tcp_t * tcp ) {
		
	prdu_StopXray();
	
	if ( NULL ==  tcp_NumberOfConnections() ) {
			
		statusled_Reset();		
		prduGui_DeviceDisconnected();
		timer_Stop( &checkConnTim );
		
		
	}
		
}

uint32_t 
prdu_ActVoltage( void ) {
	
	return voltageActBuf;
	
}

uint32_t 
prdu_ActCurrent( void ) {
	
	return currentActBuf;
	
}



rapError_t 
prdu_StartXray( uint32_t voltage, uint32_t current, uint32_t duration ) {
	
	if ( box_IsOpened() || ( xraySource_Status() == RAMON_STATUS_BOX_OPENED ) )
		return RAP_ERR_BOX_OPENED;
	
	if ( prduCooling_Status() != PRDU_COOLING_OK )
		return RAP_ERR_COOLING_SYS_ERROR;
	
	rapError_t err = checkXrayParameters( voltage, current, duration );
	
	if ( err != RAP_ERR_NO_ERROR ) 
		return err;
	
	voltageBuf = voltage;
	currentBuf = current;
	expBuf = duration;
	
	prdu_SaveParam( PARAM_LAST_MODE_I, current );		
	prdu_SaveParam( PARAM_LAST_MODE_T, duration );
	prdu_SaveParam( PARAM_LAST_MODE_V, voltage);
	prdu_SaveParam( PARAM_LAST_MODE_D, lastDose );
	
	if ( tcp_HasAnyConnection() ) {
		exposureCnt = 0;
		exposureFinished = false;
		xraySource_Start( voltage, current, NULL );		
	}
	else {		
		//xraySource_Start( voltage, current, duration );
		xraySource_Start( voltage, current, NULL );		
		exposureCnt = 0;
		exposureFinished = false;
	}
		
	return RAP_ERR_NO_ERROR;
	
}

void
prdu_StopXray( void ) {
	xraySource_Stop();
	exposureCnt = 0;
	exposureFinished = false;
	prduGui_XrayStatusUpdated( PRDU_XRAY_TERMINATION );
	
}	

uint32_t
prdu_SettedVoltage( void ) {
	
	return voltageBuf;
	
}

uint32_t
prdu_SettedCurrent( void ) {
	
	return currentBuf;
	
}

uint32_t
prdu_SettedExp( void ) {
	
	return expBuf;
	
}


uint32_t 
prdu_RemainingTimeSec( void ) {
	
	return exposureCnt / 1000;
	
}

void
xraySource_FullStatusUpdatedCallback( void ) {
	
	
	
}

void
xraySource_StatusUpdatedCallback( void ) {
	
	switch ( xraySource_Status() ) {

		case RAMON_STATUS_HV_ON: 
			if ( !xraySource_IsTerminating() )
				prduGui_XrayStatusUpdated( PRDU_XRAY_ON ); 
			break;
		
	}
		
	prduGui_StatusUpdated();
	
}

void
xraySource_StatusReceivedCallback( void ) {
	
	switch( xraySource_Status() ) {
		
		case RAMON_STATUS_IDLE: status = 0x0000; break;
		case RAMON_STATUS_READY: status = 0x0000; break;
		case RAMON_STATUS_SETTINGS_ERROR: status = 0x0000; break;
		case RAMON_STATUS_SETTING_FILAMENT: status = 0x0000; break;
		case RAMON_STATUS_HV_ON: status = 0x0080; break;
		case RAMON_STATUS_HV_OFF: status = 0x0000; break;
		case RAMON_STATUS_OVERVOLTAGE: status = 0x0008; break;
		case RAMON_STATUS_OVERCURRENT: status = 0x0020; break;
		case RAMON_STATUS_WAIT_FOR_START: status = 0x0000; break;
		case RAMON_STATUS_XRAY_CANCELED: status = 0x0000; break;
		case RAMON_STATUS_UNDERVOLTAGE: status = 0x0010; break;
		case RAMON_STATUS_UNDERCURRENT: status = 0x0040; break;
		case RAMON_STATUS_MODE_ERR: status = 0x0000; break;
		case RAMON_STATUS_CONTROL_INTERRUPTED: status = 0x0000; break;
		case RAMON_STATUS_MODE_NOT_SETTED: status = 0x0000; break;
		case RAMON_STATUS_TEMP_ERROR: status = 0x0002; break;
		case RAMON_STATUS_COOLING_ERROR: status = 0x0000; break;
		case RAMON_STATUS_BOX_OPENED: status = 0x0200; break;
		case RAMON_STATUS_MODE_SETTED: status = 0x0100 | 0x0080; break;
		case RAMON_STATUS_TRAINING: status = 0x0000; break;
		case RAMON_STATUS_EXPOSITION_COMPLETED: status = 0x0000; break;
		case RAMON_STATUS_FOCUSING_SYSTEM_ERROR: status = 0x0000; break;
				
	}
	
	voltageActBuf = xraySource_ActVoltage();
	currentActBuf = xraySource_ActCurrent();
	
	debug_prduGui_StatusReceived();
	
}

void
xraySource_BoxOpenedCallback( void ) {
	
	prduGui_BoxOpened();

}

void
xraySource_BoxClosedCallback( void ) {
	
	prduGui_BoxClosed();
	
}

static void
getParamHandler( tcp_t * tcp ) {
	
	uint16_t param = __BUFFER_READ_SHORT( tcp->socket.rxData + 2 );
	uint32_t value = NULL;
	rapError_t error = RAP_ERR_NO_ERROR;
	
	switch( param ) {
		
		case RAP_PARAM_VOLTAGE_MAX: 
			value = prdu_GetParam( PARAM_V_MAX ) * 1000;
		break;
		
		case RAP_PARAM_CURRENT_MAX: 
			value = prdu_GetParam( PARAM_I_MAX );
		break;
		
		case RAP_PARAM_EXP_MAX: 
			value = prdu_GetParam( PARAM_EXP_MAX );
		break;
		
		case RAP_PARAM_VOLTAGE_MIN: 
			value = prdu_GetParam( PARAM_V_MIN ) * 1000;
		break;
		
		case RAP_PARAM_CURRENT_MIN:
			value = prdu_GetParam( PARAM_I_MIN );
		break;
		
		case RAP_PARAM_EXP_MIN:
			value = prdu_GetParam( PARAM_EXP_MIN );
		break;
		
		case RAP_PARAM_VOLTAGE_STEP:
			value = prdu_GetParam( PARAM_V_STEP ) * (uint32_t)1000;
		break;
		
		case RAP_PARAM_CURRENT_STEP:
			value = prdu_GetParam( PARAM_I_STEP );
		break;
		
		case RAP_PARAM_EXP_STEP:
			value = prdu_GetParam( PARAM_EXP_STEP );
		break;
		
		case RAP_PARAM_POWER:
			value = prdu_GetParam( PARAM_POWER_WATTS );
		break;
		
		default:
			error = RAP_ERR_INCORRECT_PARAMETER;
		break;
				
	}
	
	uint8_t * txBuf = w5500_GetTxBuf();
	
	__BUFFER_WRITE_USHORT( txBuf, RAP_GET_PARAMETER );
	__BUFFER_WRITE_USHORT( txBuf + 2, error );
	__BUFFER_WRITE_USHORT( txBuf + 4, param );
	__BUFFER_WRITE_UINT( txBuf + 6, value );

	tcp_SendData( tcp, txBuf, 10 );
	
}

void
xraySource_StartedCallback( void ) {
	
	prduGui_XrayStarted();
	prdu_SendStartAckByTcp();
	
}

void 
xraySource_StoppedCallback( void ) {
	
	prduGui_XrayStopped();
	prdu_SendStopAckByTcp();
	
}

void
xraySource_ConnectionLostCallback( void ) {
	
	connectionStatus = CONN_STATUS_DISCONNECTED;
	prduGui_InitiationStatusUpdated( PRDU_INIT_FINDING_SOUCSE );
	
}

void
xraySource_XrayReadyCallback( void ) {
	
	if ( !xraySource_IsTerminating() ) {
		
		if ( !tcp_HasAnyConnection() )
			exposureCnt = expBuf;
		
		prduGui_XrayEstablished();		
		
	}
	
	
	
}

void
xraySource_InitiationCompleteCallback( void ) {
	
	prduGui_SetLastMode();
	prduGui_InitiationStatusUpdated( PRDU_INIT_COMPLETE );
	
}

void
xraySource_ConnectedCallback( void ) {
	
	connectionStatus = CONN_STATUS_CONNECTED;
	prduGui_InitiationStatusUpdated( PRDU_INIT_WAIT_FOR_READY );
	
}

void
boxOpenedCallback( void ) {
	
	if ( xraySource_IsOn() )
		prdu_StopXray();
	prduGui_BoxOpened();
		
}

void 
boxClosedCallback( void ) {
	
	prduGui_BoxClosed();
	
}

bool
prdu_ConnectedWithPC( void ) {
	
	return tcp_HasAnyConnection();
	
}

static void
setModeHandler( tcp_t * tcp ) {
			
	uint32_t voltage, current, exposure;	
	
	uint8_t * payload = tcp->socket.rxData + 2;
	
	bool dataChanged = false;
	
	voltage = __BUFFER_READ_UINT( payload );
	current = __BUFFER_READ_UINT( payload + 4 );
	exposure = __BUFFER_READ_UINT( payload + 8 );
	
	rapError_t err = checkXrayParameters( voltage, current, exposure );
	
	if ( err == RAP_ERR_NO_ERROR ) {
		
		dataChanged = (voltageBuf != voltage) || (currentBuf != current) || (expBuf != exposure);
		
		if ( dataChanged ) {
		
			voltageBuf = voltage;
			currentBuf = current;
			expBuf = exposure;
				
			prduGui_UpdateXrayParameters();	
			
		}
		
	}	
	
	// answer
		
	uint8_t * txBuf = w5500_GetTxBuf();
		
	__BUFFER_WRITE_USHORT( txBuf, RAP_SET_MODE );
	__BUFFER_WRITE_USHORT( txBuf + 2, err );					
	tcp_SendData( tcp, txBuf, 4 );

}
	
static rapError_t
checkXrayParameters( uint32_t voltage, uint32_t current, uint32_t exposure ) {
	
	uint32_t voltageMax = prdu_GetParam(PARAM_V_MAX) * 1000;
	uint32_t voltageMin = prdu_GetParam(PARAM_V_MIN) * 1000;
	uint32_t currentMax = prdu_GetParam(PARAM_I_MAX);
	uint32_t currentMin = prdu_GetParam(PARAM_I_MIN);
	uint32_t exposureMax = prdu_GetParam(PARAM_EXP_MAX);
	uint32_t exposureMin = prdu_GetParam(PARAM_EXP_MIN);
		
	if ( voltage > voltageMax )
		return RAP_ERR_OVER_MAX_VOLTAGE;
	else if ( voltage < voltageMin )
		return RAP_ERR_UNDER_MIN_VOLTAGE;
	else if ( current > currentMax )
		return RAP_ERR_OVER_MAX_CURRENT;
	else if ( current < currentMin )
		return RAP_ERR_UNDER_MIN_CURRENT;
	else if ( ( exposure > exposureMax ) || ( exposure < exposureMin ) )
		return RAP_ERR_INCORRECT_EXPOSURE;
	else 
		return RAP_ERR_NO_ERROR;
	
}

static void
rap_SetParameterHandler( tcp_t * tcp ) {
	
	uint16_t param = __BUFFER_READ_SHORT( tcp->socket.rxData + 2 );
	uint32_t value = __BUFFER_READ_UINT( tcp->socket.rxData + 4 );
	rapError_t error = RAP_ERR_NO_ERROR;
	
	switch( param ) {
		
		case RAP_PARAM_VOLTAGE_MAX:
			prdu_SaveParam( PARAM_V_MAX, value / (uint32_t)1000 );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		case RAP_PARAM_CURRENT_MAX:
			prdu_SaveParam( PARAM_I_MAX, value );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		case RAP_PARAM_EXP_MAX: 
			prdu_SaveParam( PARAM_EXP_MAX, value );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		case RAP_PARAM_VOLTAGE_MIN: 
			prdu_SaveParam( PARAM_V_MIN, value / (uint32_t)1000 );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		case RAP_PARAM_CURRENT_MIN:
			prdu_SaveParam( PARAM_I_MIN, value );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		case RAP_PARAM_EXP_MIN:
			prdu_SaveParam( PARAM_EXP_MIN, value );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		case RAP_PARAM_VOLTAGE_STEP:
			prdu_SaveParam( PARAM_V_STEP, value / (uint32_t)1000 );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		case RAP_PARAM_CURRENT_STEP:
			prdu_SaveParam( PARAM_I_STEP, value );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		case RAP_PARAM_EXP_STEP:
			prdu_SaveParam( PARAM_EXP_STEP, value );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		case RAP_PARAM_POWER:
			prdu_SaveParam( PARAM_POWER_WATTS, value );
			prduGui_UploadParameters();
			prduGui_Refresh();
		break;
		
		default:
			error = RAP_ERR_INCORRECT_PARAMETER;
		break;
				
	}
	
	uint8_t * txBuf = w5500_GetTxBuf();
	
	__BUFFER_WRITE_USHORT( txBuf, RAP_SERV_SET_PARAMETER );
	__BUFFER_WRITE_USHORT( txBuf + 2, error );
	__BUFFER_WRITE_USHORT( txBuf + 4, param );
	__BUFFER_WRITE_UINT( txBuf + 6, value );

	tcp_SendData( tcp, txBuf, 10 );
	
}

void
prdu_SendCurrentMode( void ) {
	
	uint8_t * txBuf = w5500_GetTxBuf();
		
	__BUFFER_WRITE_USHORT( txBuf, RAP_GET_MODE );
	__BUFFER_WRITE_UINT( txBuf + 2, voltageBuf );
	__BUFFER_WRITE_UINT( txBuf + 6, currentBuf );
	__BUFFER_WRITE_UINT( txBuf + 10, expBuf );
	
	tcp_SendData( &tcpNetconn, txBuf, 14 );
	
}

void 
prdu_SetMode( uint32_t voltage, uint32_t current, uint32_t exp ) {
	
	voltageBuf = voltage;
	currentBuf = current;
	expBuf = exp;
	
}


void
prdu_SysTick( void ) {
	
	if ( exposureCnt != 0 ) {
		
		exposureCnt--;
		
		if ( exposureCnt == 0 ) {
			exposureFinished = true;
		}
		/*else if ( (exposureCnt % (uint32_t)60000) == 0 ) {
			updateRemainingTime = true;
		}*/
		
	}
	
}

void
prduCooling_ConnectedCallback( void ) {
		
	if ( status == PRDU_COOLING_OK ) {
		
		prduGui_OpenMain();
		
	}
	else if ( xraySource_IsOn() ) {
		
		xraySource_Stop();
		
	}
	else {
		
		prduGui_CoolingErrorHandler();
		
	}
	
}

void
prduCooling_DisconnectedCallback( void ) {
	
	if ( xraySource_IsOn() ) {
		
		xraySource_Stop();
		
	}
	else {
		
		prduGui_CoolingDisconnectedHandler();
		
	}
	
}

void
prduCooling_StateChangedCallback( uint16_t coolingStatus ) {
		
	if ( coolingStatus == PRDU_COOLING_OK ) {
		
		prduGui_OpenMain();
		
	}
	else if ( xraySource_IsOn() ) {
		
		if ( xraySource_IsOn() )
			xraySource_Stop();		
		
	}
	else {
		
		prduGui_CoolingErrorHandler();
		
	}
	
}

void
prduTemp_StateChangedCallback( uint8_t state ) {
	
	if ( state == TEMP_STATE_TEMP_ERROR ) {
		if ( xraySource_IsOn() )
			xraySource_Stop();
		prduGui_TempErrorHandler();
		
	}
	else if ( state == TEMP_STATE_IDLE ) {
		
		prduGui_OpenMain();
		
	}
	
}

void
prdu_CalculateExp( uint32_t voltage_kv, uint32_t dose_g, uint32_t * current_ma, uint32_t * exp_s ) {
	
	float dose_specific = 0.0f;
	
	for (uint8_t i = 0; i < POINTS_TABLE_SIZE; i++) {
		
		if ( voltageTable[ i ] == voltage_kv ) {
			
			dose_specific = doseTable[ i ];
			break;
			
		}
		
	}	
	
	if ( dose_specific == 0.0f ) {
#warning "add handler"
		return;
	}
	
	lastDose = dose_g;
	
	float dose_mg = (float)dose_g * 1000.0F;
	
	uint32_t time = 0;
	
	uint32_t power_watts = prdu_GetParam( PARAM_POWER_WATTS );
	
	uint32_t currentP = power_watts / voltage_kv;	
	uint32_t current = prdu_GetParam( PARAM_I_MAX ) / 1000;
	
	if ( current > currentP )
		current = currentP;
	
	for ( uint8_t c = (uint8_t)current; c >= 1; c-- ) {
			
		time = (uint32_t)(dose_mg / ( dose_specific * (float)c ));
		
		if ( time > ( prdu_GetParam( PARAM_EXP_MIN ) / 1000 ) ) {
			
			*current_ma = c;
			*exp_s = time;
			return;
			
		}
		
	}
		
	
	
}

