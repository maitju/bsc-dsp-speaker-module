/*
 * ui_main.c
 *
 *  Created on: 9 Oct 2026
 *      Author: maitj
 */

#include "ui.h"
#include "dsp_state.h"
#include "aeq_state.h"

enum {
    ROW_MUTE,
    ROW_EQ,
	ROW_AUTOEQ,
	ROW_PRESETS,
	ROW_DEFAULTS,
	ROW_BACK,
    MAIN_ROWS //Ridade arv, kasutan, et loopida tagasi algusesse.
};

static uint8_t mainIndex = 0;   //valitud rida
static uint8_t mainTopRow = 0;
void HandleMainMenu(EventType evt){
	switch(evt){
		case EVT_CW:
			mainIndex++;
			if(mainIndex >= MAIN_ROWS){
				mainIndex = 0;
			}
			break;
		case EVT_CCW:
			if(mainIndex == 0){
				mainIndex = MAIN_ROWS - 1;
			}
			else{
				mainIndex--;
			}
			break;
		case EVT_PRESS:
			if(mainIndex == ROW_MUTE){
				if(dspState.muted){
					dspState.muted = 0;
				}
				else{
					dspState.muted = 1;
				}
				dspState.dirty |= DSP_DIRTY_MASTER;
			}
			else if(mainIndex == ROW_EQ){
				SetState(STATE_EQ_MENU);
			}
			else if(mainIndex == ROW_AUTOEQ){
				AEq_Start();
				SetState(STATE_AUTOEQ_MENU);
			}
			else if(mainIndex == ROW_PRESETS){
				SetState(STATE_PRESET_MENU);
			}
			else if(mainIndex == ROW_DEFAULTS){
				Confirmation_Open(STATE_MAIN_MENU, DSP_LoadDefaults);
			}
			else if (mainIndex == ROW_BACK){
				SetState(STATE_VOLUME_MENU);
			}
			break;
		default:
			break;
	}
	if(mainIndex < ROW_BACK){
		mainTopRow = UI_ScrollTop(mainIndex, mainTopRow);
	}
}

void RenderMainMenu(void){
	const char *muteText;
	if(dspState.muted){
		muteText = "ON";
	}
	else{
		muteText = "OFF";
	}
	UI_DrawListRow(ROW_MUTE, mainTopRow, "Mute:", muteText, mainIndex == ROW_MUTE, 0);
	UI_DrawListRow(ROW_EQ, mainTopRow, "EQ", "", mainIndex == ROW_EQ, 0);
	UI_DrawListRow(ROW_AUTOEQ, mainTopRow, "AUTOEQ", "", mainIndex == ROW_AUTOEQ, 0);
	UI_DrawListRow(ROW_PRESETS,mainTopRow, "Presets", "", mainIndex == ROW_PRESETS, 0);
	UI_DrawListRow(ROW_DEFAULTS, mainTopRow, "Load Defaults", "", mainIndex == ROW_DEFAULTS, 0);
	UI_DrawRow(BACK_ROW,"< Back", "", mainIndex == ROW_BACK, 0);
}
