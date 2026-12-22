/*
 * aeq_state.c
 *
 *  Created on: 22 Oct 2026
 *      Author: maitj
 */


#include "aeq_state.h"
#include "main.h"
#include "audio_io.h"
#include "autoeq.h"
#include "spectrum.h"
#include "dsp_state.h"
#include "link.h"
#include "presets.h"
#define AEq_BLOCKS(ms)      ((uint32_t)(ms) * (SAMPLE_RATE / 1000) / HOP_SIZE)
#define AEq_CHECK_BLOCKS    AEq_BLOCKS(1000)
#define AEq_MEASURE_BLOCKS  AEq_BLOCKS(10000)
#define AEq_MASTER_DB (-15)
#define AEq_NALIGN_MIN (AUTOEQ_BANDS/2) //pooled võiks olla valid
#define AEq_MIN_LVL_CHANGE 10
#define REF_DELAY_MAX 2048 //samplit, umbes 42 ms (13m).
static AEqState state = AEQ_STATE_IDLE;
static AEqError error = AEQ_ERR_NONE;
static uint32_t stateTime = 0;
static uint8_t pressEvent = 0;
static uint8_t stateEnter = 1;
static float silenceDb = 0.0f;
static float noiseDb = 0.0f;
//Enne autotune salvestame eelmise autotune ja eelmised seaded, et neid taastada peale autotune / katkestamise puhul / errori puhul.
static uint8_t saved = 0;
static uint8_t savedByPass;
static uint8_t savedMute;
static float savedMasterVol;
static EqBand_t savedAutoEq[AUTOEQ_FILTERS];
static float  xy[2 * AUDIO_BLOCK];   //x = ref, y = mikker
static float refDlyBuf[REF_DELAY_MAX]; //Viivitatud ref signaal.
static uint16_t refDlyWrite = 0; //ringpuhvri täitmiseks.
static uint16_t refDlySamples = 0; //delay samplites.
static AutoEqBands_t bands;
static AutoEqFilter_t filters[AUTOEQ_FILTERS];
//Helper functions begin
void AEq_SetState(AEqState newState){
	state = newState;
	pressEvent = 0;
	stateTime = HAL_GetTick();
	stateEnter = 1;
	//Tühjendame puhvrid, kui hakkame uuesti mõõtma.
	if ((newState == AEQ_STATE_CHECK) || (newState == AEQ_STATE_MEASURE) || (newState == AEQ_STATE_VERIFY)) {
		Spectrum_Reset();
	}
}
static void Prepare(){
	savedByPass = dspState.eqBypass;
	savedMasterVol = dspState.masterGainDb;
	savedMute = dspState.muted;
	for(uint8_t i = 0; i < AUTOEQ_FILTERS; i++){
		savedAutoEq[i] = dspState.autoEq[i];
	}
	dspState.autoEqBypass = 1;
	dspState.eqBypass = 1;
	dspState.masterGainDb = AEq_MASTER_DB;
	dspState.muted = 1; //Kuna tahame algul kontrollida mürasuhet ja kas mikrofon kuuleb müra, siis kõigepealt teeme vaikuseminuti ja seejärel kuulame pink noise taset.
	dspState.dirty |= DSP_DIRTY_ALL_EQ_BANDS | DSP_DIRTY_MASTER | DSP_DIRTY_AUTOEQ;
	refDlySamples = 0;
	if(dspState.noiseOn){
		DSP_SetNoise(0);
	}
	saved = 1;
}

static void Restore(uint8_t restore_filters){
	if(!saved){
		return;
	}
	dspState.muted = savedMute;
	dspState.eqBypass = savedByPass;
	dspState.masterGainDb = savedMasterVol;
	dspState.autoEqBypass = 0;
	dspState.dirty |= DSP_DIRTY_ALL_EQ_BANDS | DSP_DIRTY_MASTER | DSP_DIRTY_AUTOEQ;
	if(dspState.noiseOn){
		DSP_SetNoise(0);
	}
	if(restore_filters){
		for(uint8_t i = 0; i < AUTOEQ_FILTERS; i++){
			DSP_SetAutoEqBand(i, savedAutoEq[i].f0, savedAutoEq[i].Q, savedAutoEq[i].gainDb);
		}
	}
	saved = 0;
}

static void Fail(AEqError err){
	error = err;
	Restore(1);
	AEq_SetState(AEQ_STATE_ERROR);
}

static void Finish(){
	Restore(0);
	AEq_SetState(AEQ_STATE_IDLE);
}
static float MicLevel(){
	const float *pyy = &Spectrum_Data()[1*BINS];
	float sum = 0.0f;
	for(uint16_t i = 0; i < BINS; i++){
		sum += pyy[i];
	}
	return 10.0f * log10f(sum/(float)Spectrum_Count() + 0.000001);
}
//Tekitame viite referentssignaalile, kasutades ringpuhvrit.
//https://ccrma.stanford.edu/%7Ejos/pasp/Software_Delay_Line.html
static void DelayRef(float * x){
	for(uint16_t i = 0; i < AUDIO_BLOCK; i++){
		refDlyBuf[refDlyWrite] = x[i]; //loeme sisse x puhvri praeguse sampli puhvrisse.
		uint16_t readIndex = (refDlyWrite + REF_DELAY_MAX - refDlySamples) %REF_DELAY_MAX; // kus me üle kirjutame x puhvris
		x[i] = refDlyBuf[readIndex]; //kirjutame x puhvris üle.
		refDlyWrite = (refDlyWrite + 1) % REF_DELAY_MAX; //Wrapime indexit.

	}
}
static uint8_t Measure(uint16_t nBlocks){
	if(!DSP_IsIdle()){
		return 0;
	}
	if(Audio_GetBlock(xy, xy+AUDIO_BLOCK)){
		DelayRef(xy);
		Spectrum_AddBlock(xy, xy+AUDIO_BLOCK);
	}
	if(Spectrum_Count() >= nBlocks){
		return 1;
	}
	return 0;
}
static void sendDebug(uint8_t nAlign, uint8_t nFilters){
	Link_SendFrame(LINK_T_SPECTRA, NFFT, Spectrum_Count(), Spectrum_Data(), 4*BINS);
	Link_SendFrame(LINK_T_BANDS, AUTOEQ_BANDS, nAlign, (const float *)&bands, sizeof(bands)/sizeof(float));
	if(nFilters > 0){
		Link_SendFrame(LINK_T_FILTERS, nFilters, 0, (const float*)filters, 3*nFilters);
	}
}
//Helper functions end
//State machine begin
static void StateInit(){
	if(pressEvent){
		Prepare();
		AEq_SetState(AEQ_STATE_CHECK);
	}
}
static void StateCheck(){
	if(!dspState.noiseOn){ //kuulame vaikust
		if(Measure(AEq_CHECK_BLOCKS)){
			silenceDb = MicLevel();
			dspState.muted = 0;
			dspState.dirty |= DSP_DIRTY_MASTER;
			DSP_SetNoise(1);
			Spectrum_Reset();
		}
		return;
	}
	if(Measure(AEq_CHECK_BLOCKS)){
		noiseDb = MicLevel();
		if((noiseDb - silenceDb) < AEq_MIN_LVL_CHANGE){
			Fail(AEQ_ERR_NO_SIG);
			return;
		}
		refDlySamples = Spectrum_FindDelay();
		if(refDlySamples > REF_DELAY_MAX-1){
			Fail(AEQ_ERR_TOO_FAR);
			return;
		}
		AutoEQ_Smooth(Spectrum_Data(), NFFT, &bands);
		uint8_t nAlign = AutoEQ_CalcError(&bands);
		if(AEQ_DEBUG){
			sendDebug(nAlign, 0); 
		}
		if(nAlign < AEq_NALIGN_MIN){
			Fail(AEQ_ERR_NO_VALID_BANDS);
		}
		else{
			AEq_SetState(AEQ_STATE_MEASURE);
		}
	}
}
static void StateMeasure(){
	if(Measure(AEq_MEASURE_BLOCKS)){
		AEq_SetState(AEQ_STATE_CALC);
	}
}
static void StateCalc(){
	if(stateEnter){
		stateEnter = 0;
		if(dspState.noiseOn){
			DSP_SetNoise(0);
		}
		AutoEQ_Smooth(Spectrum_Data(), NFFT, &bands);
		uint8_t nAlign = AutoEQ_CalcError(&bands);
		uint8_t nFilters = AutoEQ_Filters(&bands, filters);
		if(AEQ_DEBUG){
			sendDebug(nAlign, nFilters);
		}
		if(nAlign < AEq_NALIGN_MIN){
			Fail(AEQ_ERR_NO_VALID_BANDS);
			return;
		}
		if(!AEQ_DEBUG){
			AEq_SetState(AEQ_STATE_WRITE); //Kui pole debugis, siis send it otse edasi write state.
		}
		return;
	}

	if(pressEvent){
		AEq_SetState(AEQ_STATE_WRITE);
	}

}
static void StateWrite(){
	if(stateEnter){
		for(uint8_t i = 0; i < AUTOEQ_FILTERS; i++){
				DSP_SetAutoEqBand(i, filters[i].f0, filters[i].Q, filters[i].gainDb);
			}
		dspState.autoEqBypass = 0;
		dspState.dirty |= DSP_DIRTY_AUTOEQ;
		stateEnter = 0;
	}

	if(DSP_IsIdle()){
#if AEQ_DEBUG
		AEq_SetState(AEQ_STATE_VERIFY);
#else
		AEq_SetState(AEQ_STATE_FINISH);
#endif
	}
}
static void StateVerify(){
	if(!dspState.noiseOn){
		DSP_SetNoise(1);
	}
	if(Measure(AEq_MEASURE_BLOCKS)){
		AutoEQ_Smooth(Spectrum_Data(), NFFT, &bands);
		uint8_t nAlign = AutoEQ_CalcError(&bands);
		sendDebug(nAlign, AUTOEQ_FILTERS);
		AEq_SetState(AEQ_STATE_FINISH);
	}
}
static void StateFinish(){
	if(dspState.noiseOn){
		DSP_SetNoise(0);
	}
	if(pressEvent){
		Finish();
		Preset_SaveNow();
	}
}
static void StateError(){
	if(dspState.noiseOn){
		DSP_SetNoise(0);
	}
	if(pressEvent){
		AEq_SetState(AEQ_STATE_INIT); //Lühikese vajutuse korral. Pika vajutuse korral saab abortida.
	}
}
void AEq_Service(){
	switch(state){
		case AEQ_STATE_IDLE:
			break;
		case AEQ_STATE_INIT:
			StateInit();
			break;
		case AEQ_STATE_CHECK:
			StateCheck();
			break;
		case AEQ_STATE_MEASURE:
			StateMeasure();
			break;
		case AEQ_STATE_CALC:
			StateCalc();
			break;
		case AEQ_STATE_WRITE:
			StateWrite();
			break;
		case AEQ_STATE_VERIFY:
			StateVerify();
			break;
		case AEQ_STATE_FINISH:
			StateFinish();
			break;
		case AEQ_STATE_ERROR:
			StateError();
			break;
		default:
			break;
	}
}
//Global functions
void AEq_PressEvent(){
	if((state == AEQ_STATE_INIT) || (state == AEQ_STATE_FINISH) || (state == AEQ_STATE_ERROR)){
		pressEvent = 1;
	}
	if(AEQ_DEBUG && state == AEQ_STATE_CALC){
		pressEvent = 1;
	}
}

void AEq_Start(){
	if(state == AEQ_STATE_IDLE){
		error = AEQ_ERR_NONE;
		AEq_SetState(AEQ_STATE_INIT);
	}
}

void AEq_Abort(){
	Finish();
}

AEqState AEq_GetState(){
	return state;
}

AEqError AEq_GetError(){
	return error;
}

uint16_t AEq_GetDelay(){
	return refDlySamples;
}
