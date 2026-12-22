/*
 * dsp_state.c
 *
 *  Created on: 16 Sept 2026
 *      Author: maitj
 */

#include "dsp_state.h"
#include "Adau1701_safeload.h"
#include "Adau1701_params.h"
#include <math.h>

DspState_t dspState;
void DSP_LoadDefaults(void){
	static const float f0Default[EQ_BAND_COUNT] = { 100.0f, 1000.0f, 10000.0f }; //Kasutaja EQu keskpunktisagedused.
	for (uint8_t band = 0; band < EQ_BAND_COUNT; band++) {
		float f;
		if (band < 3) {
			f = f0Default[band];
		} else {
			f = 1000.0f; /* mitte kunagi 0 Hz */
		}
			dspState.eq[band].f0 = f;
			dspState.eq[band].Q = 1.0f;
			dspState.eq[band].gainDb = 0.0f;
		}
	for (uint8_t i= 0; i < AUTOEQ_FILTERS; i++){
		dspState.autoEq[i].f0 = 1000.0f;
		dspState.autoEq[i].Q = 1.0f;
		dspState.autoEq[i].gainDb = 0.0f;
	}
	dspState.hpfFreq = 40;
	dspState.hpfOn = 0;
	dspState.noiseOn = 0;
	dspState.masterGainDb = -12.0f;
	dspState.eqBypass = 0;
	dspState.muted = 0;
	dspState.autoEqBypass = 0;
	dspState.dirty |= DSP_DIRTY_ALL;
}
void DSP_StateInit(I2C_HandleTypeDef *hi2c) {
	DSP_LoadDefaults();
	DSP_Service(hi2c);
}

void DSP_Service(I2C_HandleTypeDef *hi2c) {
	 for (uint8_t band = 0; band < EQ_BAND_COUNT; band++) { //Loopime läbi EQu bande
		if (!(dspState.dirty & DSP_DIRTY_BAND(band)))
			continue;

		EqBand_t *e = &dspState.eq[band];
		float gain;
		if (dspState.eqBypass) {
			gain = 0.0f;            // 0dB - bypassed
		} else {
			gain = e->gainDb;
		}
		EQ_SetBand(hi2c, band, e->f0, e->Q, gain);

		dspState.dirty &= ~DSP_DIRTY_BAND(band); //nullime dirty biti ära antud bandil.
	}
	 if(dspState.dirty & DSP_DIRTY_AUTOEQ){
	 		for(uint8_t i = 0; i < AUTOEQ_FILTERS; i++){
	 			EqBand_t *b = &dspState.autoEq[i];
	 			float gain = b->gainDb;
	 			if(dspState.autoEqBypass){
	 				gain = 0.0f;
	 			}
	 			EQ_SetBand(hi2c, (uint8_t)(EQ_BAND_COUNT+i), b->f0, b->Q, gain);
	 		}
	 		dspState.dirty &= ~DSP_DIRTY_AUTOEQ;
	 	}
	if(dspState.dirty & DSP_DIRTY_NOISE){
		uint8_t sel = 0; //line input selected
		if(dspState.noiseOn){
			sel = 1; //pink noise selected
		}
		ADAU1701_SafeloadSingle(hi2c, SIGNAL_SWITCH, sel);
		dspState.dirty &= ~DSP_DIRTY_NOISE;
	}
	if (dspState.dirty & DSP_DIRTY_MASTER) {
		float gain;
		if (dspState.muted) {
			gain = 0.0f;
		} else {
			gain = powf(10.0f, dspState.masterGainDb / 20.0f);
		}
		ADAU1701_SafeloadSingle(hi2c, MASTER_GAIN, ADAU1701_FloatTo523(gain));
		dspState.dirty &= ~DSP_DIRTY_MASTER; //nullime dirty biti ära
	}
	if (dspState.dirty & DSP_DIRTY_HPF){
		EQ_SetHighPass(hi2c, dspState.hpfFreq, dspState.hpfOn);
		dspState.dirty &= ~DSP_DIRTY_HPF;
	}
}
void DSP_ToggleMute(){
	if(dspState.muted){
		dspState.muted = 0;
	}
	else{
		dspState.muted = 1;
	}
	dspState.dirty |= DSP_DIRTY_MASTER;
}
void DSP_SetAutoEqBand(uint8_t i, float f0, float Q, float gain){
	if(f0 == 0){
		f0 = 1000.0f;
	}
	dspState.autoEq[i].f0 = f0;
	dspState.autoEq[i].Q = Q;
	dspState.autoEq[i].gainDb = gain;
	dspState.dirty |= DSP_DIRTY_AUTOEQ;
}
void DSP_SetNoise(uint8_t yes){
	dspState.noiseOn = yes;
	dspState.dirty |= DSP_DIRTY_NOISE;
}
uint8_t DSP_IsIdle(){
	if(dspState.dirty == 0){
		return 1;
	}
	return 0;
}


