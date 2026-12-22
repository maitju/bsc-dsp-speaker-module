/*
 * Adau1701_eq.c
 *
 *  Created on: 15 Sept 2026
 *      Author: maitj
 *  Credits: https://ez.analog.com/cfs-file/__key/articles/85700e4778754ead80e4d8d52682aa85-a-80cb28f017ec4509b46e9a7c510832d9/1307.FilterMathCalculations.pdf &&
 *  https://ez.analog.com/dsp/sigmadsp/a/documents/do26329/calculating-filter-coefficients-to-store-in-a-microcontroller
 */
#include "Adau1701_eq.h"
#include "Adau1701_params.h"

static void EQ_CalcHighPass(float f0, float fs, int32_t out[5]){
	float b0,b1,b2,a0,a1,a2;
	float omega = 2.0f*(float)M_PI*f0/fs;
	float sn = sinf(omega);
	float cs = cosf(omega);
	float alpha = sn / (2.0f* (1.0f/powf(2.0f, 0.5f)));
	a0 = 1+ alpha;
	a1 = -(2.0f*cs) / a0;
	a2 = (1-alpha) / a0;
	b1 = -(1+cs) /a0 * (powf(10, 0/20));
	b0 = -b1 / 2;
	b2 = b0;
	out[0] = ADAU1701_FloatTo523( b0 );
	out[1] = ADAU1701_FloatTo523( b1 );
	out[2] = ADAU1701_FloatTo523( b2 );
	out[3] = ADAU1701_FloatTo523(-a1 );
	out[4] = ADAU1701_FloatTo523(-a2 );
}
/*A     = 10^(gainDb/40)
omega    = 2π·f0/fs
alpha = sin(omega) / (2Q)

b0 =  1 + alpha·A
b1 = -2·cos(omega)
b2 =  1 - alpha·A
a0 =  1 + alpha/A
a1 = -2·cos(omega)
a2 =  1 - alpha/A
*/
static void EQ_CalcPeaking(float f0, float Q, float gainDb, float fs, int32_t out[5]){
	float b0,b1,b2,a0,a1,a2;
	float A = powf(10, (gainDb/40.0f));
	float omega = 2.0f*(float)M_PI*f0/fs;
	float alpha = sinf(omega)/(2.0f*Q);

	b0 = 1 + alpha * A;
	b1 = -2 * cosf(omega);
	b2 = 1 - alpha*A;
	a0 = 1 + alpha/A;
	a1 = -2*cosf(omega);
	a2 = 1 - alpha/A;
	out[0] = ADAU1701_FloatTo523( b0 / a0);
	out[1] = ADAU1701_FloatTo523( b1 / a0);
	out[2] = ADAU1701_FloatTo523( b2 / a0);
	out[3] = ADAU1701_FloatTo523(-a1 / a0);
	out[4] = ADAU1701_FloatTo523(-a2 / a0);
}

static const uint16_t eqBandAddr[] = {
    EQ_LOW_BASE,
    EQ_MID_BASE,
    EQ_HIGH_BASE,
	AUTOEQ_1,
	AUTOEQ_2,
	AUTOEQ_3,
	AUTOEQ_4,
	AUTOEQ_5,
	AUTOEQ_6,
	AUTOEQ_7,
	AUTOEQ_8,
	AUTOEQ_9,
	AUTOEQ_10,
	AUTOEQ_11,
	AUTOEQ_12,
	AUTOEQ_13,
	AUTOEQ_14,
	AUTOEQ_15,
	AUTOEQ_16,
	AUTOEQ_17,
	AUTOEQ_18,
	AUTOEQ_19,
	AUTOEQ_20,
	AUTOEQ_21,
	AUTOEQ_22,
	AUTOEQ_23,
	AUTOEQ_24,
	AUTOEQ_25,
	AUTOEQ_26,
	AUTOEQ_27,
	AUTOEQ_28,
	AUTOEQ_29,
	AUTOEQ_30,
	AUTOEQ_31
};
#define EQ_ADDR_COUNT ((uint8_t)(sizeof(eqBandAddr)/sizeof(eqBandAddr[0])))
HAL_StatusTypeDef EQ_SetBand(I2C_HandleTypeDef *hi2c, uint8_t band, float f0, float Q, float gainDb){
    int32_t c[5];
    if(band >= EQ_ADDR_COUNT){
    	return HAL_ERROR;
    }
    EQ_CalcPeaking(f0, Q, gainDb, 48000.0f, c);

    for (uint8_t i = 0; i < 5; i++) {
        HAL_StatusTypeDef st = ADAU1701_SafeloadQueue(hi2c,
                                   eqBandAddr[band] + i, c[i], (i == 4));
        if (st != HAL_OK) return st;
    }
    return HAL_OK;
}
HAL_StatusTypeDef EQ_SetHighPass(I2C_HandleTypeDef *hi2c, float f0, uint8_t on){
	int32_t c[5];
	if(on){
		EQ_CalcHighPass(f0, 48000.0f, c);
	}
	else{
		c[0] = ADAU1701_FloatTo523(1.0f);     //läbiv: y = x
		c[1] = 0;
		c[2] = 0;
		c[3] = 0;
		c[4] = 0;
	}
	for(uint8_t i = 0; i < 5; i++){
		HAL_StatusTypeDef st = ADAU1701_SafeloadQueue(hi2c, HPF_ADDR + i, c[i], (i == 4));
		if(st != HAL_OK){
			return st;
		}
	}
	return HAL_OK;
}
