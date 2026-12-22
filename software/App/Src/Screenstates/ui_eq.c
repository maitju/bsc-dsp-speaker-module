/*
 * ui_eq.c
 *
 *  Created on: 9 Oct 2026
 *      Author: maitj
 */
#include "ui.h"
#include "dsp_state.h"
#define HPF_FREQ_MIN 45
#define HPF_FREQ_MAX 250
#define HPF_FREQ_STEPS_PER_OCTAVE 6
#define HPF_FREQ_STEP (powf(2.0f, (1.0f / HPF_FREQ_STEPS_PER_OCTAVE)))
enum {
    ROW_BYPASS,
    ROW_LOW,
    ROW_MID,
    ROW_HIGH,
	ROW_HPF,
    ROW_BACK,
    EQ_ROWS //Ridade arv, kasutan, et loopida tagasi algusesse.
};

static uint8_t eqIndex = 0; //non static, sest suht tüütu, kui käid menüüde vahel ja igakord alustad back pealt.
static uint8_t eqTopRow = 0;
static  uint8_t editing = 0;
static void ChangeHpf(int8_t dir){
	if(!dspState.hpfOn){
		if(dir > 0){
			dspState.hpfOn = 1;
			dspState.hpfFreq = HPF_FREQ_MIN;
		}
	}
	else{
		float f = dspState.hpfFreq * powf(HPF_FREQ_STEP, dir);
		if(f < HPF_FREQ_MIN){
			dspState.hpfOn = 0;
		}
		else{
			dspState.hpfFreq = UI_Clamp(f, HPF_FREQ_MIN, HPF_FREQ_MAX);
		}
	}
	dspState.dirty |= DSP_DIRTY_HPF;
}

void HandleEqMenu(EventType evt)
{
	if(editing){
		switch(evt){
		case EVT_CW:
			ChangeHpf(1);
			break;
		case EVT_CCW:
			ChangeHpf(-1);
			break;
		case EVT_PRESS:
			editing = 0;
			break;
		default:
			break;
		}
		return;
	}
   switch(evt){
   	   case EVT_CW:
   		   eqIndex++;
   		   if(eqIndex >= EQ_ROWS){
   			   eqIndex = 0;
   		   }
   		   break;
   	   case EVT_CCW:
   		   if(eqIndex == 0){
   			   eqIndex = EQ_ROWS - 1;
   		   }
   		   else{
   			   eqIndex--;
   		   }
   		   break;
   	   case EVT_PRESS:
   		   if(eqIndex == ROW_BYPASS){
   			   if(!dspState.eqBypass){
   				   dspState.eqBypass = 1;
   			   }
   			   else{
   				   dspState.eqBypass = 0;
   			   }
   			   dspState.dirty |= DSP_DIRTY_ALL_EQ_BANDS;
   		   }
   		   if(eqIndex == ROW_HPF){
   			   if(!editing){
   				   editing = 1;
   			   }
   			   else{
   				   editing = 0;
   			   }
   		   }
   		   else if(eqIndex == ROW_LOW){
   			   BandMenu_Open(0);
   			   break;
   		   }
   		   else if(eqIndex == ROW_MID){
   			   BandMenu_Open(1);
   			   break;
   		   }
   		   else if(eqIndex == ROW_HIGH){
   			   BandMenu_Open(2);
   			   break;
   		   }
   		   else if(eqIndex == ROW_BACK){
   			   eqIndex = ROW_BYPASS;
   			   SetState(STATE_MAIN_MENU);
   		   }
   		   break;
   	   default:
   		   break;
   }
	if(eqIndex < ROW_BACK){
		eqTopRow = UI_ScrollTop(eqIndex, eqTopRow);
	}
}
void RenderEqMenu(void)
{
	const char *bypassState;
	char hpfText[12];
	if(dspState.eqBypass){
		bypassState = "ON";
	}
	else{
		bypassState = "OFF";
	}
	if(dspState.hpfOn){
		snprintf(hpfText, sizeof(hpfText), "%.0f Hz", dspState.hpfFreq);
	}
	else{
			snprintf(hpfText, sizeof(hpfText), "Off");
		}
	UI_DrawListRow(ROW_BYPASS, eqTopRow, "Bypass", bypassState, eqIndex == ROW_BYPASS, 0);
	UI_DrawListRow(ROW_LOW, eqTopRow, "Low", "", eqIndex == ROW_LOW, 0);
	UI_DrawListRow(ROW_MID, eqTopRow, "Mid", "", eqIndex == ROW_MID, 0);
	UI_DrawListRow(ROW_HIGH, eqTopRow, "High", "", eqIndex == ROW_HIGH, 0);
	UI_DrawListRow(ROW_HPF, eqTopRow, "HPF", hpfText, eqIndex == ROW_HPF, editing);
	UI_DrawRow(BACK_ROW, "< Back", "", eqIndex == ROW_BACK, 0);
}
