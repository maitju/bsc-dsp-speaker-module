/*
 * ui_volume.c
 *
 *  Created on: 11 Oct 2026
 *      Author: maitj
 */

#include "ui.h"
#include "dsp_state.h"

#define MASTER_GAIN_MIN    (-60.0f)
#define MASTER_GAIN_MAX      (0.0f)
#define MASTER_GAIN_STEP     (1.0f)

#define VALUE_Y 100 //Suure numbri Y
#define BAR_X 20 //Volume bari vasak serv
#define BAR_Y 160 //Volume bariülaserv
#define BAR_WIDTH (LCD_WIDTH - 2 * BAR_X)  //riba laius koos raamiga
#define BAR_HEIGHT 24          // Volume bari kõrgus (raamiga)
#define BAR_BORDER  2 //Raami paksus
static void ChangeValue(int8_t dir)
{
	dspState.masterGainDb = UI_Clamp(dspState.masterGainDb + dir * MASTER_GAIN_STEP,MASTER_GAIN_MIN, MASTER_GAIN_MAX);
	dspState.dirty |= DSP_DIRTY_MASTER;
}
void HandleVolumeMenu(EventType evt){
	switch(evt){
		case EVT_CW:
			if(!dspState.muted){
				ChangeValue(1);
			}
			break;
		case EVT_CCW:
			if(!dspState.muted){
				ChangeValue(-1);
			}
			break;
		case EVT_PRESS:
			SetState(STATE_MAIN_MENU);
			break;
		case EVT_LONG_PRESS:
			DSP_ToggleMute();
			break;
		default:
			break;
	}
}
static void DrawVolumeBar(float db, uint16_t color)
{
    uint16_t innerWidth = BAR_WIDTH - 2 * BAR_BORDER;
    uint16_t x0     = BAR_X + BAR_BORDER;
    uint16_t y0     = BAR_Y + BAR_BORDER;
    uint16_t y1     = BAR_Y + BAR_HEIGHT - BAR_BORDER - 1;

    float    frac   = (db - MASTER_GAIN_MIN) / (MASTER_GAIN_MAX - MASTER_GAIN_MIN);
    uint16_t fillW  = (uint16_t)(frac * innerWidth);

    LCD_DrawRectangle(BAR_X, BAR_Y, BAR_X + BAR_WIDTH - 1, BAR_Y + BAR_HEIGHT - 1, WHITE);

    // Joonistame täidetud osa
    if (fillW > 0) {
        LCD_Fill(x0, y0, x0 + fillW - 1, y1, color);
    }

    //kustutame pikema osa jäägi.
    if (fillW < innerWidth) {
        LCD_Fill(x0 + fillW, y0, x0 + innerWidth - 1, y1, BLACK);
    }
}
void RenderVolumeMenu(void){
	char text[12];
	uint16_t barColor;
	if(dspState.muted){
		snprintf(text, sizeof(text), " MUTED ");
		barColor = GRAY;
	}
	else{
		snprintf(text, sizeof(text), "%4.0f dB", dspState.masterGainDb);
		barColor = GREEN;
	}
	uint16_t textW = (uint16_t)(strlen(text) * Font_16x26.width);
	LCD_WriteString((uint16_t)((LCD_WIDTH - textW) / 2), VALUE_Y, text,
	                    Font_16x26, WHITE, BLACK);
	DrawVolumeBar(dspState.masterGainDb, barColor);


}
