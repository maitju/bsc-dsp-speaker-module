/*
 * autoeq.h
 *
 *  Created on: 9 Apr 2026
 *      Author: maitj
 */

#ifndef INC_AUTOEQ_H_
#define INC_AUTOEQ_H_

#include <stdint.h>
#define AUTOEQ_BANDS_PER_OCT 3
#define AUTOEQ_K_MIN (-17) //Mitu oktaaviriba meil on. K = 0 puhul on sagedus 1000khz.
#define AUTOEQ_K_MAX 13
#define AUTOEQ_BANDS (AUTOEQ_K_MAX - AUTOEQ_K_MIN + 1)
#define AUTOEQ_FILTERS 31
#define AUTOEQ_COH_MIN 0.5f //Alla selle väärtuse me mõõtmisi ei usalda.
typedef struct {
    float fc[AUTOEQ_BANDS];        //Kesksagedus
    float levelDb[AUTOEQ_BANDS];
    float coh[AUTOEQ_BANDS]; //bandi coherence või 0 = kehtetu/bandis pole bine
    float targetDb[AUTOEQ_BANDS];
    float errorDb[AUTOEQ_BANDS];
} AutoEqBands_t;
typedef struct {
    float f0;                        //Keskpunkt [Hz]
    float Q;
    float gainDb;                    //+ = võimendus, - = lõige
} AutoEqFilter_t;
uint8_t AutoEQ_Smooth(const float *spec, uint16_t nfft, AutoEqBands_t *bands);
uint8_t AutoEQ_CalcError(AutoEqBands_t *bands);
uint8_t AutoEQ_BandValid(const AutoEqBands_t *band, uint8_t i);
uint8_t AutoEQ_Filters(AutoEqBands_t *band, AutoEqFilter_t *filters);
#endif /* INC_AUTOEQ_H_ */
