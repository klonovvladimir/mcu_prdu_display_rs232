#include "prduParam.h"
#include "eeprom.h"
#include "box.h"

#include "main.h"
#include "i2c.h"


#define PARAM_EEPROM_BASE_ADDR 	(uint16_t)4

#define PARAM_FULL_LEN (uint16_t)140

#define PARAM_OFFSET( param ) ((uint16_t)param << 2)

#define WRITE_ATTEMPTS 10

/*static */uint8_t parametersBuf[ PARAM_FULL_LEN ];
static uint32_t writeAttempt = 0;

static void 
prdu_SetParamRAM( prduParam_t parameter, uint32_t value );

void
prdu_InitParameters( void ) {
	
	eeprom_Read( PARAM_EEPROM_BASE_ADDR, parametersBuf, PARAM_FULL_LEN );
	
	// inv 
	uint32_t polarity = prdu_GetParam( PARAM_IL_POLARITY );
	if ( ( polarity != INTERLOCK_NC ) && ( polarity != INTERLOCK_NO ) ) {
		prdu_SetParamRAM( PARAM_IL_POLARITY, INTERLOCK_NO );
	}		
	
	
}

uint32_t
prdu_GetParam( prduParam_t parameter ) {
	
	uint8_t * buf = parametersBuf + PARAM_OFFSET( parameter );	
	
	return __BUFFER_READ_UINT( buf );
	
}

static void 
prdu_SetParamRAM( prduParam_t parameter, uint32_t value ) {
	
	uint8_t * buf = parametersBuf + PARAM_OFFSET( parameter );	
	__BUFFER_WRITE_UINT( buf, value );
	
}

uint8_t errCnt = 0;
uint16_t addrToWrite = 0;
uint32_t dataToRead = 0;


err_t
prdu_SaveParam( prduParam_t parameter, uint32_t value ) {

	uint8_t * buf = parametersBuf + PARAM_OFFSET( parameter );
	
	__BUFFER_WRITE_UINT( buf, value );
	
	uint16_t addr = PARAM_EEPROM_BASE_ADDR + PARAM_OFFSET( parameter );
		
	writeAttempt = 0;
	
	while( HAL_I2C_Mem_Write( &SYS_I2C, EEPROM_PHYADDR, addr, I2C_MEMADD_SIZE_8BIT, buf, 4, 500 ) != HAL_OK ) {
		
		HAL_Delay( 5 );
		
		writeAttempt++;
		
		if ( writeAttempt == WRITE_ATTEMPTS ) {
				
			errCnt++;
			return ERR_ERROR;
			
		}	
	}
	
	return ERR_OK;
	
}


