/*
 * spectrum.c
 *
 *  Created on: 22 Oct 2026
 *      Author: maitj
 */


#include "spectrum.h"
#include "main.h"
#define ARM_MATH_CM4
#include "arm_math.h"
#include <complex.h>
#include <string.h>
/*Kasutame Welch meetodit, sisuliselt lõigume ajalises domeenis oleva signaali väiksemateks kaadriteks ning teeme nende peal fft, seejuures võttes need kaadrid 50%-lise overlapiga.
Seda tehes vähendame juhuslikku kõikumist ja keskmistame mõõtmistulemust. Aknafunktsiooniks on Hann aken.
*/
//Hop ütleb meile, mitu uut sämplit tuleb kahe FFT vahel.Ehk palju aken iga tsükliga edasi liigub.Iga FFT kutsung sisuliselt saab 4 blocki, 2 nendest on uus signaal, 2 vana.
#define BLOCKS_PER_HOP  (HOP_SIZE / AUDIO_BLOCK) // = 2
//https://community.st.com/stm32-mcus-products-25/how-to-use-ccm-ram-within-stm32-microcontroller-for-functions-and-variables-100539
#define CCM             __attribute__((section(".ccmram")))

static arm_rfft_fast_instance_f32 fft;
//Sisuliselt 1 massiiv, kus on järjest nii ref signaal kui ka mõõdetud mic signaal. Seda kõike selle jaoks, et oleks mugavam andmeid saata üle CDC (ei pea puhverdama või kopeerima). Sama ka siis spectrumi massiivis.
static struct {
	float ref[NFFT];
	float mic[NFFT];
} hist;
//Pxx ja Pyy on periodogrammide summad (|X|**2). Pxy on ristspekter, et teada saada, kui palju on mic signaal refiga seotud. Lisaks saame saame sellest arvutada lõpliku süsteemi sagedusvastuse ja koherentsuse.
static float spec[4 * BINS];  // Pxx | Pyy | PxyRe | PxyIm.
#define PXX   (&spec[0 * BINS])
#define PYY   (&spec[1 * BINS])
#define PXYR  (&spec[2 * BINS])
#define PXYI  (&spec[3 * BINS])
//3 x 16kB CCMRAMis, mälu optimiseerimiseks kasutame CCMRAMi, kuna me nagunii FFT juures ei kasuta DMA-d, mis välistaks CCMRAMi kasutamise.
static CCM float bufA[NFFT];
static CCM float bufB[NFFT];
static CCM float bufC[NFFT];
//Mitu plokki praegusesse hop'i on kirjutatud
static uint8_t  blocksInHop;
//Esimese akna vahelejätmiseks, kuna andmeid pole piisavalt peale tulnud
static uint32_t blocksTotal;
//Summeeritud akende arv
static uint32_t count;

static void ProcessWindow(void){
	//Hann aken
	for(uint32_t i = 0; i < NFFT; i++){
		// 0.5 - 0.5*np.cos((2*np.pi*i)/(N)); Võetud Digitaalse Signaalitöötluse kursuse materjalist.
		float w = 0.5f - 0.5f*arm_cos_f32((2.0f * PI * (float)i/(float)NFFT));
		bufA[i] = w * hist.ref[i];
		bufC[i] = w * hist.mic[i];
	}
	//arm_rfft_fast_f32(&fft_instance, fft_in, fft_out, 0) - 0 tähendab siin FFT'd, 1 oleks IFFT.
	arm_rfft_fast_f32(&fft, bufA, bufB, 0); // X-> bufB, bufA on kasutu;
	arm_rfft_fast_f32(&fft, bufC, bufA, 0); //Kuna eelmises reas kasutasime ära bufA, siis saame siin seda puhvrit taaskasutada. MÄLU OPTIMISEERIMINE!
	const float *X = bufB;
	const float *Y = bufA;
	//Igast aknast võimsus (amplituudi**2)
	/*"It happens that the first complex number of the RFFT output is actually all real. Its real part represents the DC offset. The value at Nyquist frequency is also real."
	"the last real is packaged in the imaginary part of the first complex." Seega:
	DC (bin 0): out[0], ainult reaalosa:*/
	PXX[0] += X[0] * X[0];
	PYY[0] += Y[0] * Y[0];
	PXYR[0] += X[0] * Y[0];
	//Nyquist (bin BINS-1 = 2048): out[1], samuti ainult reaalosa:
	PXX[BINS-1] += X[1] * X[1];
	PYY[BINS-1] += Y[1] * Y[1];
	PXYR[BINS-1] += X[1] * Y[1];

    // binid 1-2047: re = out[2k], im = out[2k+1]
    for (uint32_t k = 1; k < BINS - 1; k++){
    	float complex Xk = X[2*k] + X[2*k+1]*I;
    	float complex Yk = Y[2*k] + Y[2*k+1]*I;

    	float complex xx = conjf(Xk) * Xk;
    	float complex yy = conjf(Yk) * Yk;
    	float complex xy = conjf(Xk) * Yk;

        PXX[k]  += crealf(xx);   //|X|**2
        PYY[k]  += crealf(yy);   //|Y|**2
        PXYR[k] += crealf(xy);	//Re(conj(X)*Y)
        PXYI[k] += cimagf(xy);	//Im(conj(X)*Y)
    }
    count++;

}
//https://support.rationalacoustics.com/support/solutions/articles/150000188314
//https://dsp.stackexchange.com/questions/44244/finding-audio-signal-time-delay-cross-correlation-vs-impulse-response
//Sisuliselt meie leitud transfer functionist võtame IFFT, saades impulsskoste ja siis leiame suurima peaki ja boom - 
// oleme leidnud enda ajalise viite kõlarist mikrofonini sämplites.
uint16_t Spectrum_FindDelay(void){
	bufA[0] = 0.0f;   //DC
	bufA[1] = 0.0f;   //nyquist
	for(uint32_t k = 1; k < BINS - 1; k++){
		if(PXX[k] > 1e-10f){
			bufA[2*k]     = PXYR[k] / PXX[k];
			bufA[2*k + 1] = PXYI[k] / PXX[k];
		}
		else{
			bufA[2*k]     = 0.0f;
			bufA[2*k + 1] = 0.0f;
		}
	}
	arm_rfft_fast_f32(&fft, bufA, bufB, 1);   //1 = IFFT

	uint16_t peak = 0;
	float peakVal = 0.0f;
	for(uint16_t n = 0; n < NFFT / 2; n++){
		if(fabsf(bufB[n]) > peakVal){
			peakVal = fabsf(bufB[n]);
			peak = n;
		}
	}
	return peak;
}

void Spectrum_Init(void){
	arm_rfft_fast_init_f32(&fft, NFFT);
	Spectrum_Reset();
}
void Spectrum_Reset(void){
	memset(&hist, 0, sizeof(hist));
	memset(&spec, 0, sizeof(spec));
	blocksInHop = 0;
	blocksTotal = 0;
	count = 0;
}
void Spectrum_AddBlock(const float *x, const float *y){
	//Uus hop, nihutan eelmised hopid esimesse otsa
	if(blocksInHop==0){
		memcpy(&hist.ref[0], &hist.ref[HOP_SIZE], HOP_SIZE * sizeof(float));
		memcpy(&hist.mic[0], &hist.mic[HOP_SIZE], HOP_SIZE * sizeof(float));
	}
	uint32_t offset = HOP_SIZE + blocksInHop * AUDIO_BLOCK;
	memcpy(&hist.ref[offset], x, AUDIO_BLOCK *sizeof(float));
	memcpy(&hist.mic[offset], y, AUDIO_BLOCK*sizeof(float));
	blocksInHop++;
	blocksTotal++;
	if(blocksInHop == BLOCKS_PER_HOP){
		blocksInHop = 0;
		if(blocksTotal > BLOCKS_PER_HOP){
			ProcessWindow();
		}
	}

}
uint32_t Spectrum_Count(void){
	return count;
}
const float *Spectrum_Data(void){
	return spec;
}
const float *Spectrum_Raw(void)   {
	return hist.ref;
}

