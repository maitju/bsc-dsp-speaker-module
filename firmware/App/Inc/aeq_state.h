/*
 * atune_state.h
 *
 *  Created on: 22 Oct 2026
 *      Author: maitj
 */

#ifndef INC_AEQ_STATE_H_
#define INC_AEQ_STATE_H_
#include <stdint.h>
#define AEQ_DEBUG 1
typedef enum {
    AEQ_STATE_IDLE,
	AEQ_STATE_ERROR,
	AEQ_STATE_INIT,
	AEQ_STATE_SILENCE,
	AEQ_STATE_CHECK,
	AEQ_STATE_MEASURE,
	AEQ_STATE_CALC,
	AEQ_STATE_WRITE,
	AEQ_STATE_VERIFY,
	AEQ_STATE_FINISH
} AEqState;

typedef enum {
	AEQ_ERR_NONE,
	AEQ_ERR_NO_SIG,
	AEQ_ERR_NO_VALID_BANDS,
	AEQ_ERR_TOO_FAR
}AEqError;

void AEq_SetState(AEqState newState);
void AEq_Start();
void AEq_Service();
void AEq_UserOk();
void AEq_Abort();
void AEq_PressEvent();
AEqState AEq_GetState();
AEqError AEq_GetError();
uint16_t AEq_GetDelay();
#endif /* INC_AEQ_STATE_H_ */
