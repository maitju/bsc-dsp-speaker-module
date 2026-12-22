/*
 * ui.h
 *
 *  Created on: 7 Oct 2026
 *      Author: maitj
 */

#ifndef INC_UI_H_
#define INC_UI_H_

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "lcd.h"
#include "main.h"
#define VISIBLE_ROWS 4
#define BACK_ROW 4
typedef enum {
    EVT_CW,
    EVT_CCW,
    EVT_PRESS, //lühike vajutus(on release)
	EVT_LONG_PRESS//pikk vajutus
} EventType;

typedef enum {
    STATE_NONE,
	STATE_VOLUME_MENU,
    STATE_MAIN_MENU,
    STATE_EQ_MENU,
	STATE_PRESET_MENU,
	STATE_PRESET_SLOT_MENU,
	STATE_PRESET_CONFIRM_MENU,
    STATE_BAND_MENU,     //LOW/MID/HIGH
	STATE_AUTOEQ_MENU,
	STATE_CONFIRMATION_MENU
} SystemState;
//abifunktsioonid
/*row - rida, mida muudetakse
 * label - rea nimetus
 * value  - väärtus (nt sagedus, gain vmt)
 * selected - kas cursor on selle peal
 * editing - kas kasutaja muudab antud väärtust*/
void  UI_DrawRow(uint8_t row, const char *label, const char *value, uint8_t selected, uint8_t editing);
uint8_t UI_ScrollTop(uint8_t index, uint8_t topRow);
void UI_DrawListRow(uint8_t item, uint8_t topRow, const char *label, const char *value, uint8_t selected, uint8_t editing);
float UI_Clamp(float v, float min, float max);
//ui.c
void UI_Init(void);
void UI_HandleEvent(EventType evt);
void UI_Render(void);
void SetState(SystemState newState);
//ui_main.c
void HandleMainMenu(EventType evt);
void RenderMainMenu(void);
 //ui_eq.c
void HandleEqMenu(EventType evt);
void RenderEqMenu(void);
//ui_band.c
void        BandMenu_Open(uint8_t band);
const char *BandMenu_Title(void);
void        HandleBandMenu(EventType evt);
void        RenderBandMenu(void);
//ui_preset.c
void HandlePresetMenu(EventType evt);
void RenderPresetMenu(void);
//ui_preset_slot.c
void PresetOpenSlot(uint8_t slot);
const char *PresetSlot_Title(void);
void HandlePresetSlotMenu(EventType evt);
void RenderPresetSlotMenu(void);
void HandlePresetConfirm(EventType evt);
void RenderPresetConfirm(void);
//ui_volume.c
void HandleVolumeMenu(EventType evt);
void RenderVolumeMenu(void);
//ui_autoeq.c
void HandleAutoEQ_UI(EventType evt);
void RenderAutoEQ_UI(void);
//ui_confirmation.c
void HandleConfirmationMenu(EventType evt);
void RenderConfirmationMenu(void);
void Confirmation_Open(SystemState from, void (*func)(void));

#endif /* INC_UI_H_ */
