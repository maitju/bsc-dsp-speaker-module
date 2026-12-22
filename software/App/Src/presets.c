/*
 * settings.c
 *
 *  Created on: 12 Oct 2026
 *      Author: maitj
 *
 * Siin koodis toimub flashi kirjutamine. Sisuliselt on idee selles, et meie UI-l on 4 preseti sloti. Lisaks tahame ka programmi jooksul tehtud muudatusi salvestada, ilma et kasutaja seda tegema peaks.
 * Presetid on mõeldud kastuajale kui mingi kindla ruumiseadistuse salvestamiseks, aga loeme preseti slote 0st - aha. Aga mis see preset 0 olla võib? See on selle jaoks, et kui kasutaja näpib midagi sätetes, siis
 * automaatselt salvestab minut peale kasutaja eemalolekut. Ehk kasutaja sätted jäävad alles ka peale voolukaotust ;)
 */
//https://www.st.com/resource/en/application_note/an4056-eeprom-emulation-in-stm32f30xstm32f31xstm32f37xstm32f38x-microcontrollers-stmicroelectronics.pdf
//https://sourcevu.sysprogs.com/stm32/examples/STM324xG_EVAL/Examples/FLASH/FLASH_EraseProgram/files/Src/main.c
#include <string.h>
#include "presets.h"
#include "dsp_state.h"
#include "aeq_state.h"
#define PRESET_SECTOR_ADDR 0x080E0000
#define PRESET_SECTOR_NAME FLASH_SECTOR_11
#define PRESET_KEY 0x01234567
#define PRESET_SLOTS (PRESET_COUNT +1)
#define AUTOSAVE_DELAY 60000 //ms
#define MASTER_BOOT_VOL (-12)
typedef struct {
	DspState_t state;
	uint32_t size; //Kui kood muutub ja tuleb featuure juurde, mida salvestada, siis vanad slotid on kehtetud, seega kontrollime dspstate_t suurust.
	uint32_t key;
} PresetSlot_t;

static PresetSlot_t image[PRESET_SLOTS];
static DspState_t lastState; //viimane dspstate olek enne servicet.
static DspState_t lastSave; //viimane dspstate olek slot 0-is
static uint32_t changeTime; //möödunud aeg viimasest muutusest

static PresetSlot_t* SlotLocation(uint8_t slot){
	return (PresetSlot_t *)PRESET_SECTOR_ADDR + slot;
}
static uint8_t SlotValid(PresetSlot_t *slot){
	if ((slot->key != PRESET_KEY) ||(slot->size != sizeof(DspState_t))){
		return 0;
	}
	return 1;
}

uint8_t Preset_SlotUsed(uint8_t slot){
	return SlotValid(SlotLocation(slot));
}
HAL_StatusTypeDef Preset_Save(uint8_t slot){
	if(slot >= PRESET_SLOTS){
		return HAL_ERROR; //et memset ei kirjutaks massiivist välja.
	}
	FLASH_EraseInitTypeDef EraseStruct;
	uint32_t sectorError;
	//EraseStructi setup - nende magic konstandite kohta saab rohkem lugeda hal_flash_ex all.
	EraseStruct.TypeErase = FLASH_TYPEERASE_SECTORS;
	EraseStruct.VoltageRange = FLASH_VOLTAGE_RANGE_3; //Device operating range: 2.7V to 3.6
	EraseStruct.NbSectors = 1;
	EraseStruct.Sector = PRESET_SECTOR_NAME;
	//Loeme mällu sisse terve sektori
	memcpy(image, (void*)PRESET_SECTOR_ADDR, sizeof(image));
	//Kirjutame sloti üle
    memset(&image[slot], 0, sizeof(PresetSlot_t));
    image[slot].state = dspState;
    image[slot].size = sizeof(DspState_t);
    image[slot].key = PRESET_KEY;

    HAL_FLASH_Unlock();
	HAL_StatusTypeDef eraseStatus;
    eraseStatus = HAL_FLASHEx_Erase(&EraseStruct, &sectorError);
    if (eraseStatus == HAL_OK) {
    		//Kuna HAL_Flash_Program tahab korraga
            uint32_t *w = (uint32_t *)image;
            for (uint32_t i = 0; i < (sizeof(image) / 4u); i++) {
                 if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, PRESET_SECTOR_ADDR + (4* i), w[i]) != HAL_OK){
                	 HAL_FLASH_Lock();
                	 return HAL_ERROR;
                 }
            }
        }
    else{
    	HAL_FLASH_Lock();
    	return HAL_ERROR;
    }
    HAL_FLASH_Lock();
	return HAL_OK;
}
HAL_StatusTypeDef Preset_Load(uint8_t slot){
	if(Preset_SlotUsed(slot) == 0){
		return HAL_ERROR; //Tühja sloti edge case.
	}
	 dspState = SlotLocation(slot)-> state;
	 dspState.noiseOn = 0;
	 dspState.dirty = DSP_DIRTY_ALL;
	 return HAL_OK;
}

void Preset_Init(){
	if(Preset_Load(0) == HAL_OK){
		if(dspState.masterGainDb > MASTER_BOOT_VOL){
			dspState.masterGainDb = MASTER_BOOT_VOL;
		}
	}
	memcpy(&lastState, &dspState, sizeof(lastState));
	lastState.dirty = 0;
	lastSave = lastState;
	changeTime = HAL_GetTick();
}

void Preset_Service(){
	DspState_t now;
	if (AEq_GetState() != AEQ_STATE_IDLE){
		return; //Ei taha salvestada ajakriitlisel momendil (nt audio lugemisel). Seda seetõttu, et kustutamisele ja salvestamisele kulub omajagu aega (typical erase time 1.3s).
	}
	memcpy(&now, &dspState, sizeof(now));
	now.dirty  = 0;
	if(memcmp(&now, &lastState, sizeof(now)) != 0){
		lastState = now;
		changeTime = HAL_GetTick();
		return; //Kasutaja alles muudab sätteid, alustame ootamist otsast.
	}
	if((HAL_GetTick() - changeTime) < AUTOSAVE_DELAY){
		return; //Piisavalt aega pole möödas viimasest muudatusest.
	}
	if(memcmp(&now, &lastSave, sizeof(now)) == 0){
		return; //juba mälus, ei pea savema.
	}
	if(Preset_Save(0) == HAL_OK){
		lastSave = now;
	}
}
void Preset_SaveNow(void){
	DspState_t now;
	memcpy(&now, &dspState, sizeof(now));
	now.dirty = 0;
	if(memcmp(&now, &lastSave, sizeof(now)) == 0){
		return; //juba flashis
	}
	if(Preset_Save(0) == HAL_OK){
		lastSave = now;
		lastState = now;
		changeTime = HAL_GetTick();
	}
}
