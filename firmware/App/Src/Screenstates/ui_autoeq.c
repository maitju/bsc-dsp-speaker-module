/*
 * ui_autotune.c
 *
 *  Created on: 25 Nov 2026
 *      Author: maitj
 */
#include "aeq_state.h"
#include "ui.h"
#include "dsp_state.h"
#include "main.h"

static AEqState shownState = AEQ_STATE_IDLE;
static void GetDistanceString(char* buf, uint8_t bufSize){
	float delay_s = (float)AEq_GetDelay() / 48000.0f;  //leian viite sekundites (samples/f_samplerate)
	uint16_t delay_dist_m = (uint16_t)(delay_s *340.0f + 0.5f); //liidan 0.5, et see ümardus tuleks üles poole.
	snprintf(buf, bufSize, "%u m", delay_dist_m);
}
void HandleAutoEQ_UI(EventType evt){
	switch(evt){
		case EVT_PRESS:
			AEq_PressEvent();
			break;
		case EVT_LONG_PRESS:
			if(AEq_GetState() != AEQ_STATE_FINISH){
				AEq_Abort();
			}

			break;
		default:
			break;
	}
}
void RenderAutoEQ_UI(){
	AEqState state = AEq_GetState();

	if(state == AEQ_STATE_IDLE){
		shownState = AEQ_STATE_IDLE;
		SetState(STATE_MAIN_MENU);
		return;
	}
	if(state == shownState){
		return;
	}
	shownState = state;
	switch (state){
		case AEQ_STATE_INIT:
			UI_DrawRow(0, "Place MIC", "", 0, 0);
			UI_DrawRow(1, "Phantom on?", "", 0, 0);
			UI_DrawRow(2, "Press OK", "", 1, 0);
			break;
		case AEQ_STATE_CHECK:
			UI_DrawRow(0, "Checking", "...", 0,0);
			UI_DrawRow(1, "", "", 0 ,0);
			UI_DrawRow(2, "Hold = Cancel","", 1,0 );
			break;
		case AEQ_STATE_MEASURE:
			char dist[12];
			GetDistanceString(dist, sizeof(dist));
			UI_DrawRow(0, "Measuring", "...", 0,0);
			UI_DrawRow(1, "Delay: ", dist, 0,0);
			UI_DrawRow(2, "Hold = Cancel", "", 1,0);
			break;
		case AEQ_STATE_CALC:
			if(AEQ_DEBUG){
				UI_DrawRow(0,"Calculated...", "", 0, 0);
				UI_DrawRow(1, "DEBUG:", "ON", 0, 0);
				UI_DrawRow(2, "Press OK", "", 1, 0);
			}
			else{
				UI_DrawRow(0, "Calculating...", "", 0, 0);
				UI_DrawRow(1, "", "", 0,0);
				UI_DrawRow(2, "Hold = Cancel", "", 0,0);
			}
			break;
		case AEQ_STATE_WRITE:
			UI_DrawRow(0, "Writing filters", "", 0,0);
			UI_DrawRow(1, "", "", 0, 0);
			UI_DrawRow(2, "", "", 0,0);
			HAL_Delay(1000);
			break;
		case AEQ_STATE_VERIFY:
			UI_DrawRow(0, "Read Data", "(debug)", 0, 0);
			UI_DrawRow(1, "", "", 0, 0);
			UI_DrawRow(2, "Hold = Cancel", "", 1,0);
			break;
		case AEQ_STATE_FINISH:
			UI_DrawRow(0, "AUTOEQ:", "COMPLETE", 0,0);
			UI_DrawRow(1, "", "", 0,0);
			UI_DrawRow(2, "Press OK", "", 1,0);
			break;
		case AEQ_STATE_ERROR:
			if(AEq_GetError() == AEQ_ERR_NO_SIG){
				UI_DrawRow(0, "No Signal", "", 0,0);
				UI_DrawRow(1, "Check MIC/AMP/48V", "", 0,0);
			}
			if(AEq_GetError() == AEQ_ERR_NO_VALID_BANDS){
				UI_DrawRow(0, "Low Coh", "", 0,0);
				UI_DrawRow(1, "Too noisy?", "", 0,0);
			}
			if(AEq_GetError() == AEQ_ERR_TOO_FAR){
				UI_DrawRow(0, "Low Coh", "", 0 ,0);
				UI_DrawRow(1, "Too far.", "", 0,0);
				}
			UI_DrawRow(2, "Retry?", "", 1,0);
			break;

		default:
			break;

	}

	//AEqError error = AEq_GetError();
}

