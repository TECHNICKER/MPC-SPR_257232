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

#include "hellocfg.h"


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

    LOG_printf(&trace, "beep boop");

	CSL_init();
	DSK6416_init();
	DSK6416_LED_init();

    ver = DSK6416_getVersion();
    printf( "Spuštìno v kitu verze %d.\n", ver);

    /* fall into DSP/BIOS idle loop */
    return;
}
