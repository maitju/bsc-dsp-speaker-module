/*
 * ui_confirmation.c
 *
 *  Created on: 28 Nov 2026
 *      Author: maitj
 */
#include "ui.h"

enum{
	ROW_NO,
	ROW_YES,
	SLOT_ROWS
};
static uint8_t confirmationIndex = ROW_NO;
static uint8_t returnState = STATE_MAIN_MENU;
static void (*yesFunc)(void) = NULL;
void Confirmation_Open(SystemState from, void (*func)(void)){
	returnState = from;
	yesFunc = func;
	confirmationIndex = ROW_NO;
	SetState(STATE_CONFIRMATION_MENU);
}
void HandleConfirmationMenu(EventType evt){
	switch(evt){
	case EVT_CW: //Kuna identsed juhtumid ja ainult kaks valikut, siis hüppab edasi EVT_CCW peale.
	case EVT_CCW:
		if (confirmationIndex == ROW_NO) {
			confirmationIndex = ROW_YES;
		} else {
			confirmationIndex = ROW_NO;
		}
		break;
	case EVT_PRESS:
		if((confirmationIndex == ROW_YES) &&(yesFunc != NULL)){
			yesFunc();
		}
			SetState(returnState);
			break;
	default:
		break;
	}
}
void RenderConfirmationMenu(){
	UI_DrawRow(0, "No", "", confirmationIndex == ROW_NO, 0);
	UI_DrawRow(1, "Yes", "", confirmationIndex == ROW_YES, 0);
}
