/*
 * presets.h
 *
 *  Created on: 12 Oct 2026
 *      Author: maitj
 */

#ifndef INC_PRESETS_H_
#define INC_PRESETS_H_
#include <stdint.h>
#include "main.h"
#define PRESET_COUNT   4


void Preset_Init();
void Preset_Service();
void Preset_SaveNow();
uint8_t Preset_SlotUsed(uint8_t slot);
HAL_StatusTypeDef Preset_Save(uint8_t slot);
HAL_StatusTypeDef Preset_Load(uint8_t slot);
#endif /* INC_PRESETS_H_ */
