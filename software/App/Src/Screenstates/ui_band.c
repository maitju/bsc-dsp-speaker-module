/*
 * ui_band.c
 *
 *  Created on: 9 Oct 2026
 *      Author: maitj
 */

#include "ui.h"
#include "dsp_state.h"
#include <math.h>

#define EQ_GAIN_MIN       (-12.0f)
#define EQ_GAIN_MAX         (6.0f)
#define EQ_GAIN_STEP        (0.5f)

//Sagedus
#define EQ_FREQ_STEPS_PER_OCTAVE 6
#define EQ_FREQ_STEP (powf(2.0f, (1.0f / EQ_FREQ_STEPS_PER_OCTAVE))) // ~1.1225
static const float freqMin[EQ_BAND_COUNT] ={
	20.0f,
	200.0f,
	2000.0f
};
static const float freqMax[EQ_BAND_COUNT] ={
	250.0f,
	6000.0f,
	20000.0f
};
#define EQ_Q_MIN            (0.5f)
#define EQ_Q_MAX            (4.0f)
#define EQ_Q_STEP           (powf(2.0f, (1.0f/2.0f))) //~1.414 ehk sqrt(2)

enum {
	ROW_GAIN,
	ROW_FREQ,
	ROW_Q,
	ROW_BACK,
	BAND_ROWS //Ridade arv, kasutan, et loopida tagasi algusesse.
};

static uint8_t selectedBand = 0;    /* 0 = Low, 1 = Mid, 2 = High */
static uint8_t bandIndex    = 0;
static uint8_t editing      = 0;

void BandMenu_Open(uint8_t band){
	selectedBand = band;
	bandIndex = 0;
	editing = 0;
	SetState (STATE_BAND_MENU);
}
const char *BandMenu_Title(void){
	if(selectedBand == 0){
		return "EQ LOW";
	}
	else if(selectedBand == 1){
		return "EQ MID";
	}
	else{
		return "EQ HIGH";
	}
}
// dir = -1 vastupäeva, +1 päripäeva.
static void ChangeParam(int8_t dir){
	EqBand_t *e = &dspState.eq[selectedBand];
	if(bandIndex == ROW_GAIN){
		e-> gainDb = UI_Clamp(e->gainDb + dir * EQ_GAIN_STEP, EQ_GAIN_MIN, EQ_GAIN_MAX);
	}
	else if(bandIndex == ROW_FREQ){
		e-> f0 = UI_Clamp(e->f0 * powf(EQ_FREQ_STEP, dir), freqMin[selectedBand], freqMax[selectedBand]);
	}
	else if(bandIndex == ROW_Q){
		e->Q = UI_Clamp(e-> Q * powf(EQ_Q_STEP, dir), EQ_Q_MIN, EQ_Q_MAX);
	}
	dspState.dirty |= DSP_DIRTY_BAND(selectedBand);
}
void HandleBandMenu(EventType evt){
	if(editing){
		switch(evt){
			case EVT_CW:
				ChangeParam(1);
				break;
			case EVT_CCW:
				ChangeParam(-1);
				break;
			case EVT_PRESS:
				editing = 0; //Kinnitus
				break;
			default:
				break;
		}
		return;
	}
	switch(evt){
		case EVT_CW:
			bandIndex++;
			if(bandIndex >= BAND_ROWS){
				bandIndex = 0;
			}
			break;
		case EVT_CCW:
			if(bandIndex == 0){
				bandIndex = BAND_ROWS -1;
			}
			else{
				bandIndex--;
			}
			break;
		case EVT_PRESS:
			if(bandIndex == ROW_BACK){
				bandIndex = 0;
				SetState(STATE_EQ_MENU);
			}
			else{
				editing = 1;
			}
			break;

		default:
			break;
	}
}

void RenderBandMenu(void){
	EqBand_t *e = &dspState.eq[selectedBand];
	char value[16];
	snprintf(value, sizeof(value), "%.1f dB", e->gainDb);
	UI_DrawRow(ROW_GAIN, "Gain", value, bandIndex == ROW_GAIN, editing);
	snprintf(value, sizeof(value), "%.0f Hz", e->f0);
	UI_DrawRow(ROW_FREQ, "Freq", value, bandIndex == ROW_FREQ, editing);
	snprintf(value, sizeof(value),"%.2f", e->Q);
	UI_DrawRow(ROW_Q, "Q", value, bandIndex == ROW_Q, editing);
	UI_DrawRow(ROW_BACK, "< Back","", bandIndex == ROW_BACK, 0);

}
