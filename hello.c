/*
 *  Copyright 2010 by Texas Instruments Incorporated.
 *  All rights reserved. Property of Texas Instruments Incorporated.
 *  Restricted rights to use, duplicate or disclose this code are
 *  granted through contract.
 *
 */
/***************************************************************************/
/*                                                                         */
/*     David Logr, 257232. Projekt - detekce zakladni periody hlasu        */
/*                                                                         */
/***************************************************************************/
#include <std.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <csl.h>
#include <c6x.h>
#include <dsk6416.h>
#include <dsk6416_led.h>
/*#include <c6x.h> pokud nepujdou intrincics*/
#include "hellocfg.h"
#include "inputdata.h"

#define N NUM_ELEMENTS
#define input data

#define FS 8000.0f
#define K_MIN 20
#define K_MAX 160
#define PI 3.14159265358979323846

static short preprocessed[N];
static double R[K_MAX + 1];

enum {LAG_SMPLS, PERIOD_MS, FREQ_HZ, CORR_NORM};
volatile float output[4];

/*kontrola min. potrebneho poctu vzorku a ochrana pred pretecenim*/
#if N <= K_MAX
#error Input must contain more than K_MAX samples
#elif N > (LONG_MAX / 32768L)
#error Input is too long for the mean accumulator
#elif N > 8388608L
#error Input is too long for exact double correlation sums
#endif

/*kontrola formatu dat*/
extern signed short data[NUM_ELEMENTS];
typedef char wavtocode_sample_must_be_16_bits[sizeof(data[0]) * CHAR_BIT == 16 ? 1 : -1];

static void preprocess(void)
{
    long sum = 0;
    int mean, n, mirror, q15, at_n, at_mirr;
    double weight;
    const double step = 2.0 * PI / (N-1);

    for(n = 0; n < N; ++n)
    {
        sum += input[n];
    }
    /*vypcoet DC slozky*/
    mean = (int)(sum/N);

    for (n = 0; n < (N+1) / 2; ++n)
    {
        mirror = N - 1 - n;
        weight = 0.54 - 0.46 * cos(step * n);
        q15 = (int)(weight * 32768.0 + 0.5);
        /*odstraneni DC slozky, skalovani hodnot*/
        at_n = (input[n] - mean) / 2;
        at_mirr = (input[mirror] - mean) / 2;

        if (q15 > 32767)
        {
            q15 = 32767;
        }
        /*aplikace okna*/
        preprocessed[n] = (short)(at_n * q15 / 32768);
        preprocessed[mirror] = (short)(at_mirr * q15 / 32768);
    }
}

static double autocorr(int k)
{
    double sum = 0.0;
    int count = N - k;
    int n, a12, b12;
    /*autokorelace, vypocet dvou produktu najednou*/
    for (n = 0; (n+1) < count; n += 2)
    {
        a12 = _pack2(preprocessed[n], preprocessed[n+1]);
        b12 = _pack2(preprocessed[n+k], preprocessed[n+k+1]);

        sum += _dotp2(a12, b12);
    }
    /*zpracovani posledniho vzorku v pripade licheho poctu*/
    if (n < count)
    {
        sum += preprocessed[n] * preprocessed[n+k];
    }

    return sum;
}

static void pitch_est(void)
{
    int k, best = K_MIN;
    float lag;
    double l, c, r, curve, delta, peak;

    preprocess();
    /*vypocet energie*/
    R[0] = autocorr(0);
    if (R[0] == 0)
    {
        printf("Soubor neobsahuje signál vhodný k analýze.\n");
        return;
    }
    /*hledani zpozdeni s max. kor.*/
    for (k = K_MIN; k <= K_MAX; ++k)
    {
        R[k] = autocorr(k);

        if (R[k] > R[best])
        {
            best = k;
        }
    }
    if (R[best] <= 0)
    {
        printf("Korelace je negativní nebo nulová. Základní perioda nenalezena.\n");
        return;
    }
    /*parabolicka interpolace*/
    lag = (float)best;
    if ((best > K_MIN) && (best < K_MAX))
    {
        l = R[best-1];
        c = R[best];
        r = R[best+1];

        curve = (l-c) + (r-c);
        if (curve < 0)
        {
            delta = (l-r) / (2.0*curve);
            lag = (float)(best+delta);
            peak = c + ((r-l) * delta) / 4.0;
        }
    }

    output[LAG_SMPLS] = lag;
    output[PERIOD_MS] = 1000.0f * (lag/FS);
    output[FREQ_HZ] = FS / lag;
    output[CORR_NORM] = (float)(peak/R[0]);

    printf("Zpoždìní:                           %.3f vzorkù\n"
           "Perioda:                            %.3f ms\n"
           "Kmitoèet                            %.3f Hz\n"
           "Normalizovaná hodnota autokorelace  %.3f\n",
           output[LAG_SMPLS],
           output[PERIOD_MS],
           output[FREQ_HZ],
           output[CORR_NORM]);
}


void idlLive(void)
{
	static int count = 0;

	if(500000 > ++count)
		return;

	DSK6416_LED_toggle(3);
	count = 0;
}

/*
 *  ======== main ========
 */
void main(void)
{
    int ver;

	CSL_init();
	DSK6416_init();
	DSK6416_LED_init();

    ver = DSK6416_getVersion();
    printf("Spuštìno v kitu verze %d.\n\n", ver);

    pitch_est();

    /* fall into DSP/BIOS idle loop */
    return;
}
