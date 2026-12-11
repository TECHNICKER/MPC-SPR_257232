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

#include <log.h>
#include <sts.h>
#include <clk.h>

#include <stdlib.h>
#include <math.h>
#include <stdio.h>

#include <dsk6416.h>
#include <dsk6416_led.h>
#include <dsk6416_dip.h>

#include "hellocfg.h"

#include "aic23.h"

static AIC23_ConfigTab CodecCfg = AIC23_DEFAULTCONFIG;

#define LENGTH	(1 << 8)

void tskProcess( void)
{
	int k;
	Int32 sample;
	Int32 left, right;
	static Int32 delay[LENGTH];
	static int read = 0, write = 0;

	while( 1)
	{
		AIC23_Read( &sample);

		left = _ext( sample, 0, 16);
		right = _ext( sample, 16, 16);

		delay[write] = right;
		write = (write + 1) & (LENGTH - 1);

		TSK_sleep(1);
		/* simulace nároèného zpracování */
		if( !DSK6416_DIP_get(3) && rand() < 1000)
			for( k = 0; k < 50000; k++)
				;

        read = (read + 1) & (LENGTH - 1);

        sample = _extu( right, 16, 16);
        sample = sample | _extu( left, 16, 0);

        AIC23_Write( sample);
	}

	AIC23_CloseCodec();
}

void tskCheck( Arg par)
{
	static int last[2];

	while( 1){
		last[par] = !DSK6416_DIP_get(par);
		if( last[par]){
			DSK6416_LED_on(par);
		} else
			DSK6416_LED_off(par);

		switch(par){
		case 0:
			AIC23_Mute(last[par]);
			break;
		case 1:
			AIC23_Loopback(last[par]);
			break;
		}

		while( last[par] == !DSK6416_DIP_get(par))
			TSK_sleep(1000);
	}
}

void idlLive( void){
	static int count = 0;

	if( 500000 > ++count)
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

    LOG_printf(&trace, "hello world!");

	CSL_init();
	DSK6416_init();
	DSK6416_DIP_init();
	DSK6416_LED_init();

    ver = DSK6416_getVersion();
    printf( "Spuštìno v kitu verze %d.\n", ver);

	if( AIC23_OpenCodec( &CodecCfg) < 0)
		exit(-1);

	AIC23_SetFreq( AIC23_FREQ_8KHZ);

    /* fall into DSP/BIOS idle loop */
    return;
}
