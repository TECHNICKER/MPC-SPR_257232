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
#include <log.h>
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

#define FS 8000.0f
#define K_MIN 20
#define K_MAX 160
#define PI 3.14159265358979323846f

static const short input[N];
input = data;
static short preprocessed[N];
static long long R[K_MAX + 1];

enum {LAG_SMPLS, PERIOD_MS, FREQ_HZ, CORR_NORM};
volatile float output[4];

#if N <= K_MAX
#error Input must contain more than K_MAX samples
#elif N > (LONG_MAX / 32768L)
#error Input is too long for the mean accumulator
#elif N > 8388608L
#error Input is too long for exact double correlation sums
#endif


static void preprocess(void)
{
    long long sum = 0;
    int mean, n, mirror, q15, first, last;
    float weight;
    const float step = 2.0f * PI / (float)(N-1);

    for(n = 0; n < N; ++n)
    {
        sum += input[n];
    }
    mean = (int)(sum/N);

    for (n = 0; n < (N+1) / 2; ++n)
    {
        mirror = N - 1 - n;
        weight = 0.54f - 0.46f * cosf(step * (float)n);
        q15 = (int)(weight * 32768.0f + 0.5f);
        first = (input[n] - mean) / 2;
        last = (input[mirror] - mean) / 2;

        if (q15 > 32767)
        {
            q15 = 32767;
        }

        preprocessed[n] = (short)(first * q15 / 32768);
        preprocessed[mirror] = (short)(last * q15 / 32768);
    }
}

static long long autocorr(int k)
{
    long long sum = 0;
    int count = N - k;
    int n, a12, b12;

    for (n = 0; (n+1) < count; n += 2)
    {
        a12 = _pack2(preprocessed[n], preprocessed[n+1]);
        b12 = _pack2(preprocessed[n+k], preprocessed[n+k+1]);

        sum += _dotp2(a12, b12);
    }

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
    long long l, c, r, curve;

    for (k = 0; k < 4; ++k)
    {
        output[k] = 0.0f;
    }

    preprocess();
    R[0] = autocorr(0);
    if (R[0] == 0)
    {
        return;
    }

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
        return;
    }

    lag = (float)best;
    if ((best > K_MIN) && (best < K_MAX))
    {
        l = R[best-1];
        c = R[best];
        r = R[best+1];

        curve = (l-c) + (r-c);
        if (curve < 0)
        {
            lag += (float)(l-r) / (2.0f * (float)curve);
        }
    }

    output[LAG_SMPLS] = lag;
    output[PERIOD_MS] = 1000.0f * (lag/FS);
    output[FREQ_HZ] = FS / lag;
    output[CORR_NORM] = (float)R[best] / (float)R[0];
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
Void main()
{
    int ver;

    LOG_printf(&trace, "beep boop");

	CSL_init();
	DSK6416_init();
	DSK6416_LED_init();

    ver = DSK6416_getVersion();
    printf("Spuštìno v kitu verze %d.\n", ver);

    pitch_est();

    /* fall into DSP/BIOS idle loop */
    return;
}
