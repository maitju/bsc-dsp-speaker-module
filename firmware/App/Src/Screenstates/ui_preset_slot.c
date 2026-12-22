/*
 * ui_preset_slot.c
 *
 *  Created on: 12 Oct 2026
 *      Author: maitj
 */


#include <presets.h>
#include "ui.h"
#include "dsp_state.h"

enum{
	ROW_LOAD,
	ROW_SAVE,
	ROW_BACK,
	SLOT_ROWS
};
enum{
	CONFIRM_SAVE,
	CONFIRM_CANCEL,
	CONFIRM_ROWS
};
static uint8_t selectedPreset = 0;
static uint8_t slotIndex = 0;
static uint8_t confirmIndex = CONFIRM_CANCEL;
void PresetOpenSlot(uint8_t slot){
	selectedPreset = slot;
	slotIndex = 0;
	confirmIndex = CONFIRM_CANCEL;
	SetState(STATE_PRESET_SLOT_MENU);
}

const char *PresetSlot_Title(void){
	static char title[12];
	snprintf(title, sizeof(title), "PRESET %u", selectedPreset);
	return title;
}

void HandlePresetSlotMenu(EventType evt){
	switch(evt){
		case EVT_CW:
			slotIndex++;
			if(slotIndex >= SLOT_ROWS){
				slotIndex = 0;
			}
			break;
		case EVT_CCW:
			if(slotIndex == 0){
				slotIndex = SLOT_ROWS -1;
			}
			else{
				slotIndex--;
			}
			break;
		case EVT_PRESS:
			if(slotIndex == ROW_LOAD){
				if(Preset_SlotUsed(selectedPreset)){
					Preset_Load(selectedPreset);
					SetState(STATE_VOLUME_MENU);
				}
			}
			else if(slotIndex == ROW_SAVE){
				if(Preset_SlotUsed(selectedPreset)){
					confirmIndex = CONFIRM_CANCEL;
					SetState(STATE_PRESET_CONFIRM_MENU);
				}
				else{
					Preset_Save(selectedPreset); //Tühi preset, küsima ei pea.
				}
			}
			else if(slotIndex == ROW_BACK){
				SetState(STATE_PRESET_MENU);
			}
			break;
		default:
			break;
	}
}
void RenderPresetSlotMenu(void){
	const char *loadText;
	    if (Preset_SlotUsed(selectedPreset)) {
	        loadText = "";
	    } else {
	        loadText = "Empty";
	    }
	    UI_DrawRow(ROW_LOAD, "Load", loadText, slotIndex == ROW_LOAD, 0);
	    UI_DrawRow(ROW_SAVE, "Save", "", slotIndex == ROW_SAVE, 0);
	    UI_DrawRow(ROW_BACK, "< Back", "", slotIndex == ROW_BACK, 0);
}

void HandlePresetConfirm(EventType evt)
{
    switch (evt) {
        case EVT_CW: //Kuna identsed juhtumid ja ainult kaks valikut, siis hüppab edasi EVT_CCW peale.
        case EVT_CCW:
            if (confirmIndex == CONFIRM_SAVE) {
                confirmIndex = CONFIRM_CANCEL;
            } else {
                confirmIndex = CONFIRM_SAVE;
            }
            break;

        case EVT_PRESS:
            if (confirmIndex == CONFIRM_SAVE) {
                Preset_Save(selectedPreset);
                SetState(STATE_MAIN_MENU);
            }
            else{
            	SetState(STATE_PRESET_SLOT_MENU);
            }
            break;
        default:
            break;
    }
}
void RenderPresetConfirm(void){
    UI_DrawRow(0, "Overwrite?", "", 0, 0);
    UI_DrawRow(1, "Save",   "", confirmIndex == CONFIRM_SAVE,   0);
    UI_DrawRow(2, "Cancel", "", confirmIndex == CONFIRM_CANCEL, 0);
}
