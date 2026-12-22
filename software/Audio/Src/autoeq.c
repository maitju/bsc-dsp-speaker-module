/*
 * autoeq.c
 *
 *  Created on: 9 Apr 2026
 *      Author: maitj
 */
#include "audio_io.h"
#include "autoeq.h"
#include <math.h>
#include <complex.h>
#define EPS 1e-10f
#define AUTOEQ_SCHROEDER 20000.0f //Schroederi sagedus, võtan ligikaudu 250hz. Update: Kuna tahame näidata protsessi tööd, siis korrekteerime tervet sagedusalat. Legacy mõistes jätan selle kontrolli ikkagi sisse.
#define AUTOEQ_ITERATIONS 5 //mitu korda loopime filtrite mõjusid
#define AUTOEQ_MAX_HF 16000.0f
#define AUTOEQ_MIN_LF 45.0f
/*#
 * Kuna meil adaus mälu on ja 1/3 oktaavi puhul on meil kokku 31 sagedusriba, siis me ei pea keerukaid algoritme leiutama, et filtrilaiust leida.
 * Selle asemel saame määrata Q konstandiks 1/3 oktaavi, mis tuleneb valemist Q = sqrt(2**N) / (2**N -1), kus N on oktaavisuurus.
 * Sisuliselt on tegu GEQu moodi filtriga, kus Q on fikseeritud.
 */
#define Q_1_3_OCTAVE 4.32f //Q
//B&K Curve - https://housecurve.com/curves/B&K.txt kasutatud ideena, modifitseeritud.
static const float targetFreq[] = { 20.0f, 31.0f, 63.0f, 125.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f, 20000.0f};
static const float targetdB[] = {5.0f, 5.0f, 5.0f, 4.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -3.0f, -3.0f, -3.0f};
#define TARGET_POINTS  ((uint8_t)(sizeof(targetFreq) / sizeof(targetFreq[0])))
#define AUTOEQ_GAUSS_FC         1000.0f  //Kaalu keskpunkt on 1kHz.
#define AUTOEQ_GAUSS_SIGMA_OCT  1.5f //standardhälve log teljel
#define AUTOEQ_MAX_BOOST_DB 5.0f //dB
#define AUTOEQ_MAX_CUT_DB -12.0f
uint8_t AutoEQ_BandValid(const AutoEqBands_t *band, uint8_t i)
{
    if (band->coh[i] >= AUTOEQ_COH_MIN) {
        return 1;
    }
    return 0;
}
/*
 * const float *spec - spektrumi info, kus on nii ref, mic signaali power spectrumid kui ka nende ristspektrumid
 * nfft - fft punktide arv
 * band - väljund, kuhu
 * Funktsioon teisendab kogu bin info 1/3 oktaavilistesse bandidesse, mis sisuliselt silub meie spektrumit.
 */
uint8_t AutoEQ_Smooth(const float *spec, uint16_t nfft, AutoEqBands_t *bands){
    uint16_t     bins = nfft / 2u + 1u;
    //Spec tuleb spectrum.cst. 4 Järjestikust osa.
    const float *pxx  = &spec[0u * bins];
    const float *pyy  = &spec[1u * bins];
    const float *pxyRe  = &spec[2u * bins];
    const float *pxyIm  = &spec[3u * bins];

    float   binWidth = (float)SAMPLE_RATE / (float)nfft;   //bin width
    float   halfBand = powf(2.0f, 1.0f / (2.0f * AUTOEQ_BANDS_PER_OCT)); //Keskpunktist servani
    uint8_t nValid   = 0;

    for(uint8_t band = 0; band < AUTOEQ_BANDS; band++){
    	//bandi keskpunkt ja ääred
    	int16_t bandNo = (int16_t)(AUTOEQ_K_MIN + band);
    	float fc = 1000.0f * powf(2.0f, (float)bandNo / (float)AUTOEQ_BANDS_PER_OCT); //Kesksagedus selles bandis.
    	float fLo = fc / halfBand; //riba alumine ots
    	float fHi = fc * halfBand; //riba ülemine ots
    	uint16_t binLo = (uint16_t)ceilf(fLo/binWidth);
    	uint16_t binHi = (uint16_t)ceilf(fHi/binWidth - 1.0f);
    	float sumH1Mag2 = 0.0f;
    	float sumCoh = 0.0f;
		uint16_t n = 0;
    	for(uint16_t bin = binLo; bin <= binHi;bin++){ 
    		if(pxx[bin] <= EPS || pyy[bin] <= EPS){ //et signaalita bini puhul ei toimuks nulliga jagamist.
				continue;
			}
			float pxy2= pxyRe[bin] * pxyRe[bin] + pxyIm[bin] * pxyIm[bin];
			sumH1Mag2 += pxy2 / (pxx[bin]* pxx[bin]);
			sumCoh += pxy2/(pxx[bin] * pyy[bin]);
			n++;
    	}
    	bands-> fc[band] = fc;
    	if (n == 0) { 
    	        bands->levelDb[band] = 0.0f;
    	        bands->coh[band]     = 0.0f;
    	        continue;
    	 }
		bands-> levelDb[band] = 10.0f * log10f(sumH1Mag2 / (float)n); //|H1|**2 keskmine. 10 * mitte 20 * kuna welch meetodiga saame power spektrumi (ruut abs of fft) mitte tava magnituudi. https://www.dsprelated.com/thread/3064/average-fft-magnitude-in-bins
		bands-> coh[band] =  sumCoh/ (float)n ;  //https://www.bksv.com/media/doc/bv0013.pdf Lk 30
		nValid++;
    }
    return nValid;
}
//Interpoleerime bandide sageduse targetcurve sagedusega vastavusse, et saada target dB väärtuse.
static float Target_Interpolation(float f){
	//Kontrollime, kas antud bandi sagedus on väiksem target curve väikseimast elemendist.
	if (f < targetFreq[0]){
		return targetdB[0];
	}
	//Muidu jätkame vaatamast, mis on talle lähim ülemine piir.
	for (uint8_t point = 1; point < TARGET_POINTS; point++){
		if(f <= targetFreq[point]){
			float target = log10f(f/ targetFreq[point-1u]) / log10f(targetFreq[point]/targetFreq[point-1u]); //X telg - logaritmiline.
			return targetdB[point-1u] + (targetdB[point]-targetdB[point-1]) * target;
		}
	}
	return targetdB[TARGET_POINTS - 1u];
}
//Normaaljaotusega viime mõõdetud süsteemi sageduskoste ja target curve kohakuti. Seda seetõttu, et error ei oleks konstandiga liigetud.
static uint8_t AlignTarget(AutoEqBands_t *bands){
	float sumW = 0.0f;
	float sumWdelta = 0.0f;
	uint8_t n = 0;
	for(uint8_t band = 0; band < AUTOEQ_BANDS; band++){
		if(AutoEQ_BandValid(bands, band)){
			float x= log2f(bands->fc[band]/AUTOEQ_GAUSS_FC) / AUTOEQ_GAUSS_SIGMA_OCT;
			float w = expf(-0.5f * powf(x,2));
			sumWdelta += w * (bands->levelDb[band] - Target_Interpolation(bands->fc[band]));
			sumW += w;
			n++;
		}
	}
	if(n == 0){
		return 0;
	}
	float shift = sumWdelta / sumW;
	for(uint8_t band = 0; band < AUTOEQ_BANDS; band++){
		bands->targetDb[band] = Target_Interpolation(bands->fc[band]) + shift;
	}
	return n;
}

uint8_t AutoEQ_CalcError(AutoEqBands_t *bands){
  	uint8_t nAlign = AlignTarget(bands); //Joondamisel kehtivad bandid.
  	for(uint8_t band = 0; band < AUTOEQ_BANDS; band++){
  		float error = 0.0f;
  		if(AutoEQ_BandValid(bands, band)){
  			error = bands->targetDb[band] - bands->levelDb[band];
  		}
  		if(error > AUTOEQ_MAX_BOOST_DB){
  			error = AUTOEQ_MAX_BOOST_DB;
  		}
  		else if(error < AUTOEQ_MAX_CUT_DB){
  			error = AUTOEQ_MAX_CUT_DB;
  		}
  		bands->errorDb[band] = error;
  	}
  	return nAlign;
  }
//Sama peaking filter mis EQ_CalcPeaking (Adau1701_eq.c), ainuke erinevus, et selle funktsiooniga saame teada, kuidas argumentidena kaasa antud peaking filter (f0, q ja gaindb) mõjutab sagedust f-i.
//Allikas: https://www.w3.org/TR/audio-eq-cookbook/
//Floadite asemel doubled, kuna double annab suurema komakoha täpsuse, seega ka suurema täpsuse madalate sageduste juures, kus b0+b1+b2 annavad väga väikse numbri.
static float CalcFilterResponse(float f0, float Q, float gainDb, float f){
	double b0,b1,b2,a0,a1,a2;
	double A = pow(10, (gainDb/40.0f));
	double w0 = 2.0f*(float)M_PI*f0/SAMPLE_RATE;
	double alpha = sin(w0)/(2.0f*Q);

	b0 = 1 + alpha * A;
	b1 = -2 * cos(w0);
	b2 = 1 - alpha*A;
	a0 = 1 + alpha/A;
	a1 = -2*cos(w0);
	a2 = 1 - alpha/A;

	double w = 2.0 * M_PI * f / SAMPLE_RATE;
	double num = b0*b0 + b1*b1 + b2*b2 + 2*(b0*b1 + b1*b2)*cos(w) + 2*b0*b2*cos(2*w);
	double den = a0*a0 + a1*a1 + a2*a2 + 2*(a0*a1 + a1*a2)*cos(w) + 2*a0*a2*cos(2*w);
	return (float)(10 * log10(num/den));
}
uint8_t AutoEQ_Filters(AutoEqBands_t *bands, AutoEqFilter_t *filters){
	/*kuna bandi parameeter error on püsiv muutuja ja me tahame kuidagi jälgida, kuidas tehtud parandused on muutnud meie seisu,
	* siis loome ajutise massiivi, kuhu jooksvalt loopides liidame filtri mõju peale. Siis algoritm teab, millal töö lõpetada.
	*/
	//Init - iga bandi keskele üks filter
	for(uint8_t band = 0; band < AUTOEQ_FILTERS; band++){
			filters[band].f0 = bands->fc[band];
			filters[band].Q = Q_1_3_OCTAVE;
			filters[band].gainDb = 0.0f;
		}
	//Gainide leidmine
	for(uint8_t i = 0; i < AUTOEQ_ITERATIONS; i++){
		float total_effect_db[AUTOEQ_FILTERS]; //kõikide filtrite mõju ühel sagedusel
		for(uint8_t filter = 0; filter < AUTOEQ_FILTERS; filter ++){
			total_effect_db[filter] = 0;
			for(uint8_t source = 0; source < AUTOEQ_FILTERS; source++){
				total_effect_db[filter] += CalcFilterResponse(filters[source].f0, filters[source].Q, filters[source].gainDb, filters[filter].f0);
			}
		}
		//lisame iga filtri gainile filtrite mõju.
		for(uint8_t filter = 0; filter < AUTOEQ_FILTERS; filter++){
			float f0 = filters[filter].f0;
			if((AutoEQ_BandValid(bands, filter)) && (f0 >= AUTOEQ_MIN_LF) && (f0 <= AUTOEQ_MAX_HF)){
				float correction = bands-> errorDb[filter] - total_effect_db[filter];
				float corr_gain = filters[filter].gainDb + correction;
				if(corr_gain > AUTOEQ_MAX_BOOST_DB){
					corr_gain = AUTOEQ_MAX_BOOST_DB;
				}
				else if(corr_gain < AUTOEQ_MAX_CUT_DB){
					corr_gain = AUTOEQ_MAX_CUT_DB;
				}
				filters[filter].gainDb = corr_gain;
			}
		}
	}
	return AUTOEQ_FILTERS;

}

