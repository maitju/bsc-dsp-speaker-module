/*
 * dsp_state.h
 *
 *  Created on: 15 Sept 2026
 *      Author: maitj
 */

#ifndef INC_DSP_STATE_H_
#define INC_DSP_STATE_H_
#include <stdint.h>
#include "Adau1701_eq.h"
#include "autoeq.h"
typedef struct {
    float f0;        //Keskpunkti sagedus
    float Q;		 //Quality - EQu "laius" ehk mõjutusala
    float gainDb;    //Self explanatory...?
} EqBand_t;

typedef struct {
    EqBand_t eq[EQ_BAND_COUNT];
    EqBand_t autoEq[AUTOEQ_FILTERS];
    uint8_t eqBypass; //Boolean. Hea A/B testiks.
    uint8_t autoEqBypass;
    uint8_t noiseOn;
    float masterGainDb;
    uint8_t muted; //Boolean, paneb master voli 0i.
    float hpfFreq;
    uint8_t hpfOn;
    uint16_t dirty; //16 bitine muutuja, mida bitmaskides siis meie dsp_state handler kasutab, et näha, mida vaja muuta on.
} DspState_t;

//dirty bitid: 0-2 on user EQ, 12 AUTOEQ(kõik filtrid), 13 HPF, 14 roosa mrüa switch, 15 Master (vol ja mute)
#define DSP_DIRTY_BAND(b) (1 << (b))
#define DSP_DIRTY_ALL_EQ_BANDS ((1 << EQ_BAND_COUNT) - 1)
#define DSP_DIRTY_AUTOEQ (1 << 12)
#define DSP_DIRTY_HPF (1 << 13)
#define DSP_DIRTY_NOISE (1 << 14)
#define DSP_DIRTY_MASTER (1 << 15)
#define DSP_DIRTY_ALL (DSP_DIRTY_MASTER | DSP_DIRTY_ALL_EQ_BANDS | DSP_DIRTY_AUTOEQ | DSP_DIRTY_NOISE | DSP_DIRTY_HPF)

extern DspState_t dspState;
void DSP_SetAutoEqBand(uint8_t i, float f0, float Q, float gainDb);
void DSP_ToggleAutoEqBypass();
void DSP_SetNoise(uint8_t yes);
void DSP_LoadDefaults(void);
void DSP_StateInit(I2C_HandleTypeDef *hi2c);
void DSP_Service(I2C_HandleTypeDef *hi2c);
void DSP_ToggleMute();
uint8_t DSP_IsIdle();
#endif /* INC_DSP_STATE_H_ */
