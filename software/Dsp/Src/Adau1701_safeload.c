/*
 * Adau1701_safeload.c
 *
 *  Created on: 11 Sept 2026
 *      Author: maitj
 *  Credits: https://ez.analog.com/dsp/sigmadsp/f/q-a/66571/real-time-control-tutorial-safeload-fixing-and-breaking-variables
 */
#include "Adau1701_safeload.h"

static uint8_t sl_count = 0;
/*
static inline uint16_t core_ist_value(void)
{
    return ((ic_1_coreregister_2[0] << 8) | ic_1_coreregister_2[1])
           | ADAU1701_CORE_IST_BIT;
}

*/
int32_t ADAU1701_FloatTo523(float f){
	return (int32_t)(f* 0x00800000);
}

void ADAU1701_Pack523(int32_t value, uint8_t *buf)
{
	buf[0] = 0x00; //dummy bits.
    buf[1] = (value >> 24) & 0x0F;
    buf[2] = (value >> 16) & 0xFF;
    buf[3] = (value >> 8) & 0xFF;
    buf[4] = value & 0xFF;
}
HAL_StatusTypeDef ADAU1701_SafeloadQueue(I2C_HandleTypeDef *hi2c,
                                         uint16_t memAddr,
                                         int32_t value,
                                         bool finished)
{
	//1. addressi slot: memAddr kaheks baidiks, MSB esimesena.
	uint8_t buf[5];
	HAL_StatusTypeDef status;
	if (sl_count >= 5) { sl_count = 0; return HAL_ERROR; }
	buf[0] = (memAddr >> 8) & 0xFF;
	buf[1] = memAddr & 0xFF;
	status = ADAU1701_Write(hi2c, ADAU1701_SAFELOAD_ADDR + sl_count, buf, 2);
	if (status != HAL_OK) {
		sl_count = 0;
		return status;
	}

	//2. admete slot
	ADAU1701_Pack523(value, buf);
	status = ADAU1701_Write(hi2c, ADAU1701_SAFELOAD_DATA + sl_count, buf, 5);
	if (status != HAL_OK) {
		sl_count = 0;
		return status;
	}
	sl_count++;

	//kui finished või n jõudis 5-ni kirjutan IST.
	if (finished || sl_count >= 5) {
	    //uint16_t ist = core_ist_value();

	    buf[0] = (ADAU1701_CORE_IST_BIT >> 8) & 0xFF;
	    buf[1] =  ADAU1701_CORE_IST_BIT       & 0xFF;

	    sl_count = 0;
	    return ADAU1701_Write(hi2c, ADAU1701_CORE_REG, buf, 2);
	}

	return HAL_OK;
}


HAL_StatusTypeDef ADAU1701_SafeloadSingle(I2C_HandleTypeDef *hi2c,
                                          uint16_t memAddr, int32_t value)
{
    for (uint8_t i = 0; i < 5; i++) {
        HAL_StatusTypeDef status =
            ADAU1701_SafeloadQueue(hi2c, memAddr, value, (i == 4));
        if (status != HAL_OK) return status;
    }
    return HAL_OK;
}
