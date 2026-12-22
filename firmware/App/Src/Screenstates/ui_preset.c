/*
 * ui_preset.c
 *
 *  Created on: 12 Oct 2026
 *      Author: maitj
 */


#include <presets.h>
#include "ui.h"
#include "dsp_state.h"
enum{
	ROW_PRESET1,
	ROW_PRESET2,
	ROW_PRESET3,
	ROW_PRESET4,
	ROW_BACK,
	PRESET_ROWS
};
static uint8_t presetIndex = 0;
void HandlePresetMenu(EventType evt){
	switch(evt){
		case EVT_CW:
			presetIndex++;
			if (presetIndex >= PRESET_ROWS){
				presetIndex = 0;
			}
			break;
		case EVT_CCW:
			if(presetIndex == 0){
				presetIndex = PRESET_ROWS - 1;
			}
			else{
				presetIndex--;
			}
			break;
		case EVT_PRESS:
			if(presetIndex == ROW_BACK){
				SetState(STATE_MAIN_MENU);
			}
			else{
				PresetOpenSlot(presetIndex+1);
			}
			break;
		default:
			break;
	}
}

void RenderPresetMenu(void){
	char        label[12];
	const char *slotText;
	for(uint8_t i = 0; i < PRESET_COUNT; i++){
		uint8_t slot = i +1;
		snprintf(label, sizeof(label), "Preset %u", slot);
		if(Preset_SlotUsed(slot)){ //Preset 0 on reserveeritud, et salvestada peale igat muudatust seis flashi.
			slotText = "Saved";
		}
		else{
			slotText = "Empty";
		}

		UI_DrawRow(ROW_PRESET1 + i, label, slotText, presetIndex == ROW_PRESET1 +i, 0);
	}
	UI_DrawRow(ROW_BACK, "< Back", "", presetIndex == ROW_BACK, 0);
}
