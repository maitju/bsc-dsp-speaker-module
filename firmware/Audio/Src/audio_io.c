/*
 * audio_io.c
 *
 *  Created on: 22 Oct 2026
 *      Author: maitj
 */

#include "audio_io.h"
#include <math.h>
#include "main.h"

#define AUDIO_CH		2
#define I2S_FRAME_BITS 32 //Mitu biti on ühes frames
#define I2S_HALFWORDS_PER_WORD (I2S_FRAME_BITS/16)
#define DMA_BUFFER_SIZE   (2* AUDIO_BLOCK * AUDIO_CH * I2S_HALFWORDS_PER_WORD)   //Kaks poolt (2) * Mitu frame võtan * Mitu kanalit on *Halfword/word
#define I2S_DMA_SIZE      (DMA_BUFFER_SIZE / 2)
#define Q_TO_FLOAT        (1.0f / 8388608.0f)   //1 / 2^23, Q1.23 formaat.
extern I2S_HandleTypeDef hi2s2;
static uint32_t i2s_buffer[I2S_DMA_SIZE];
enum {
    AUDIO_HALF_NONE,
    AUDIO_HALF_FIRST,
    AUDIO_HALF_SECOND
};
static volatile uint8_t readyHalf = AUDIO_HALF_NONE;
static uint32_t         overruns  = 0;

/*ADAU1701 saadab andmeid üle I2Si 24 biti/32 bit frame sees. Kuna DMA loeb sisse neid 16 biti kaupa SPI registrist, siis ta loeb half-wordi sisse saabumise järjekorras (MSB),
kuid cortex on little endian, mis tähendab et esimsesed bitid ajaliselt on justkui tagumised.
*/
static inline int32_t I2S_Unscramble24(uint32_t raw)
{
    int32_t clean = (int32_t)(((raw & 0xFFFFu) << 8) | (raw >> 24));

    if (clean & 0x00800000) { //if 23. bit == 1; 0x80 == 1000;
        clean |= (int32_t)0xFF000000;  //märgibitid, kui 23. bit on neg, siis ülemised 1ks. (two's complement - AAR flashbacks)
    }
    return clean;
}
static void ExtractBlock(const uint32_t *src, float *x, float *y){ //x -> ref signaal, y -> mõõtemikri signaal
    for (uint16_t i = 0; i < AUDIO_BLOCK; i++) {
        x[i] = (float)I2S_Unscramble24(src[i * 2])      * Q_TO_FLOAT;
        y[i] = (float)I2S_Unscramble24(src[i * 2 + 1])  * Q_TO_FLOAT;
    }
}


void HAL_I2S_RxHalfCpltCallback(I2S_HandleTypeDef *hi2s){
	if(readyHalf != AUDIO_HALF_NONE){
		overruns++;
	}
	readyHalf = AUDIO_HALF_FIRST;
}

void HAL_I2S_RxCpltCallback(I2S_HandleTypeDef *hi2s)
{
	if(readyHalf != AUDIO_HALF_NONE){
		overruns++;
	}
	readyHalf = AUDIO_HALF_SECOND;

}
//STM32F405 Erratast:
/* In Slave mode, the WS signal level is used only to start the communication. If the I2S (in Slave mode) is enabled
while the master is already sending the clock and the WS signal level is low (for the I2S protocol) or is high (for
the LSB or MSB-justified mode), the slave starts communicating data immediately. In this case, the master and
slave are desynchronized throughout the whole communication. Sisuliselt enne kui ma Audio_starti kutsun välja jookseb enne mitu initi aga ADAU1701 hakkab WSi genereerima pmst kohe, kui seade tööle läheb. Ja tekkis juhuslike hetki,
kus coherence oli täiesti null, sest samplid olid out of sync.*/
void     Audio_Start(void){
	uint32_t timeout = 1000000;
	readyHalf = AUDIO_HALF_NONE;
	overruns  = 0;
	__disable_irq();
	while((HAL_GPIO_ReadPin(ADAU1701_LRCLK_GPIO_Port, ADAU1701_LRCLK_Pin) == GPIO_PIN_SET) && (timeout > 0)){
		timeout--; //ootame, kuni WS on madal
	}
	while((HAL_GPIO_ReadPin(ADAU1701_LRCLK_GPIO_Port, ADAU1701_LRCLK_Pin) == GPIO_PIN_RESET) && (timeout > 0)){
		timeout--; //ootame tõusva frondi
	}
	HAL_I2S_Receive_DMA(&hi2s2, (uint16_t *)i2s_buffer, I2S_DMA_SIZE);
	__enable_irq();
}
void     Audio_Stop(void){
    HAL_I2S_DMAStop(&hi2s2);
    readyHalf = AUDIO_HALF_NONE;
}
uint8_t  Audio_GetBlock(float *x, float *y){
	uint8_t half;
	 __disable_irq();
	half      = readyHalf; //<3 volatiilsus.
	readyHalf = AUDIO_HALF_NONE;
	__enable_irq();
	if (half == AUDIO_HALF_FIRST){
		ExtractBlock(&i2s_buffer[0], x, y);
	}
	else if(half == AUDIO_HALF_SECOND){
		ExtractBlock(&i2s_buffer[I2S_DMA_SIZE/2], x, y);
	}
	else{
		return 0;
	}
	return 1;

}
uint32_t Audio_Overruns(void){
	return  overruns;
}
