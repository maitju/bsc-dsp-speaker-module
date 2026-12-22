/*
 * ui_state.c
 *
 *  Created on: 7 Oct 2026
 *      Author: maitj
 */

#include "ui.h"

#define ROW_Y0   80 //esimese rea Y-coord. Pealkiri
#define ROW_STEP 50 //Ridade vahe
#define VALUE_COLS 8 //Rea pikkus, et ei toimuks nihkumist.
#define PAD_X   4    //Highlighted kasti ääris horisontaalselt
#define PAD_Y   4    //Highlighted kasti ääris vertikaalselt
#define UI_TIMEOUT_MS   60000u //Minut timeouti.

static uint32_t lastEventTick = 0;
//Stated
static SystemState systemState   = STATE_MAIN_MENU;
static SystemState renderedState = STATE_NONE;
static uint8_t     needsRedraw   = 1;
//Lehe vahetus
void SetState(SystemState newState){
	if(newState != systemState){
		systemState = newState;
		needsRedraw = 1;
	}
}

//Pealkiri
static void Draw_Banner(void)
{
    const char *title = "";

    switch (systemState) {
        case STATE_MAIN_MENU:
            title = "MAIN MENU";
            break;
        case STATE_EQ_MENU:
            title = "EQ";
            break;
        case STATE_PRESET_MENU:
        	title = "PRESETS";
        	break;
        case STATE_BAND_MENU:
            title = BandMenu_Title();
            break;
        case STATE_PRESET_SLOT_MENU: //Sama title, seega läheb järgmise case juurde ja teeb sama asja mõlemal juhul
        case STATE_PRESET_CONFIRM_MENU:
            title = PresetSlot_Title();
            break;
        case STATE_AUTOEQ_MENU:
			title = "AUTOEQ";
        	break;
        case STATE_CONFIRMATION_MENU:
        	title= "ARE YOU SURE?";
        	break;
        default:
            break;
    }

    uint16_t titleLen = (uint16_t)(strlen(title) * Font_16x26.width);
    uint16_t titleX   = (uint16_t)((LCD_WIDTH - titleLen) / 2);

    LCD_WriteString(titleX, 10, title, Font_16x26, WHITE, BLACK);
}
//Navigatsioon
void UI_HandleEvent(EventType evt){
	lastEventTick = HAL_GetTick();
	switch(systemState){
		case STATE_VOLUME_MENU:
			HandleVolumeMenu(evt);
			break;
		case STATE_MAIN_MENU:
			HandleMainMenu(evt);
			break;
		case STATE_EQ_MENU:
			HandleEqMenu(evt);
			break;
		case STATE_PRESET_MENU:
			HandlePresetMenu(evt);
			break;
		case STATE_PRESET_SLOT_MENU:
			HandlePresetSlotMenu(evt);
			break;
		case STATE_PRESET_CONFIRM_MENU:
			HandlePresetConfirm(evt);
			break;
		case STATE_BAND_MENU:
			HandleBandMenu(evt);
			break;
		case STATE_AUTOEQ_MENU:
			HandleAutoEQ_UI(evt);
			break;
		case STATE_CONFIRMATION_MENU:
			HandleConfirmationMenu(evt);
			break;
		default:
			break;
	}
	needsRedraw = 1;
}
//Ekraani joonistus
void UI_Render(void){
	if (systemState != STATE_VOLUME_MENU && systemState != STATE_AUTOEQ_MENU) {
	        if ((HAL_GetTick() - lastEventTick) > UI_TIMEOUT_MS) {
	            SetState(STATE_VOLUME_MENU);
	        }
	    }
	if(systemState != renderedState){
		LCD_Fill_Color(BLACK);
		Draw_Banner();
		renderedState = systemState;
		needsRedraw = 1;
	}
	if (systemState == STATE_AUTOEQ_MENU) {
		RenderAutoEQ_UI();      //autotune muutub ise -> RenderAutoEQ_UI otsustab ise, kas joonistada
		return;
	}
	if(!needsRedraw){
		return;
	}
	needsRedraw = 0;
	switch(systemState){
	case STATE_VOLUME_MENU:
		RenderVolumeMenu();
		break;
	case STATE_MAIN_MENU:
		RenderMainMenu();
		break;
	case STATE_EQ_MENU:
		RenderEqMenu();
		break;
	case STATE_PRESET_MENU:
		RenderPresetMenu();
		break;
	case STATE_PRESET_SLOT_MENU:
		RenderPresetSlotMenu();
		break;
	case STATE_PRESET_CONFIRM_MENU:
		RenderPresetConfirm();
		break;
	case STATE_BAND_MENU:
		RenderBandMenu();
		break;
	case STATE_CONFIRMATION_MENU:
		RenderConfirmationMenu();
		break;
	default:
		break;
	}
}

void UI_DrawRow(uint8_t row, const char *label, const char *value,
                uint8_t selected, uint8_t editing)
{
    uint16_t y      = (uint16_t)(ROW_Y0 + row * ROW_STEP);
    uint16_t h      = Font_11x18.height;
    uint16_t charW  = Font_11x18.width;
    uint16_t labelW = (uint16_t)(strlen(label) * charW);
    uint16_t valueW;
    uint16_t spaceW;
    char     field[VALUE_COLS + 1];

    if (value[0] != '\0') {
        snprintf(field, sizeof(field), "%*s", VALUE_COLS, value);
        valueW = VALUE_COLS * charW;
        spaceW = charW;
    } else {
        field[0] = '\0';  //Ilma väärtuseta rida - ainult nimi.
        valueW = 0;
        spaceW = 0;
    }

    uint16_t totalW = labelW + spaceW + valueW;
    uint16_t labelX = (uint16_t)((LCD_WIDTH - totalW) / 2);
    uint16_t valueX = labelX + labelW + spaceW;

    LCD_Fill(0, y - PAD_Y, LCD_WIDTH - 1, y + h + PAD_Y, BLACK);

    if (selected) {
        LCD_Fill(labelX - PAD_X, y - PAD_Y, labelX + labelW + PAD_X, y + h + PAD_Y, WHITE);
        LCD_WriteString(labelX, y, label, Font_11x18, BLACK, WHITE);
    } else {
        LCD_WriteString(labelX, y, label, Font_11x18, WHITE, BLACK);
    }

    if (valueW == 0) {
        return;
    }

    if (selected && editing) {
        LCD_Fill(valueX - PAD_X, y - PAD_Y, valueX + valueW + PAD_X, y + h + PAD_Y, WHITE);
        LCD_WriteString(valueX, y, field, Font_11x18, BLACK, WHITE);
    } else {
        LCD_WriteString(valueX, y, field, Font_11x18, WHITE, BLACK);
    }
}
uint8_t UI_ScrollTop(uint8_t index, uint8_t topRow){
	if(index < topRow){
		//liigume üles
		return index;
	}
	//liigume alla
	if(index >= topRow + VISIBLE_ROWS){
		return index - VISIBLE_ROWS + 1;
	}
	return topRow; //jääb paigale
}
void UI_DrawListRow(uint8_t item, uint8_t topRow, const char *label, const char *value,
                    uint8_t selected, uint8_t editing){
	if((item < topRow) || (item >= topRow + VISIBLE_ROWS)){
		return;                                //pole ekraanil
	}
	UI_DrawRow((uint8_t)(item - topRow), label, value, selected, editing);
}
float UI_Clamp(float v, float min, float max)
{
    if (v < min) {
        return min;
    }
    if (v > max) {
        return max;
    }
    return v;
}

void UI_Init(void){
	systemState = STATE_VOLUME_MENU;
	renderedState = STATE_NONE;
	needsRedraw = 1;
}



