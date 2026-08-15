/**
 *****************************************************************************
 *                                                                           *
 *                 FMSH CONFIDENTIAL AND PROPRIETARY                         *
 *                                                                           *
 * This source code is the sole property of Fudan Micro.  Reproduction or    *
 * utilization of this source code in whole or in part is forbidden without  *
 * the prior written consent of FMSH.                                        *
 *                                                                           *
 * (c) Copyright FMSH. 2022. All rights reserved.                            *
 *                                                                           *
 *****************************************************************************
**/

#include <mac.h>
#include <oemhwopts.h>
#include <string.h>

static struct macops* oemhwopts_macops;

/*******************************************************************************
 * NAME: oemhwopts_init
 * DESCRIPTION: This function simply checks the format identifier of the 
 *              OEMCFG's HWOPTIONS section to ensure that the code is new
 *              enough to interpret all the fields and settings.
 *
 * RETURNS:     0 = success
 *              1 = failure - macerrno set appropriately
 ******************************************************************************/
int oemhwopts_init(struct macops* macops) {
    int retval = 0;
    unsigned int oem_hwoptions_format;
    
    oemhwopts_macops = macops;
    
    /* Read the OEMCFG HWOPTIONS_FORMAT */
    if( (retval = oemhwopts_macops->oemcfg.local_read( OEMCFGADDR_HW_OPTIONS_FORMAT, &oem_hwoptions_format )) != 0 ) {
        return(retval);
    }
    if (oem_hwoptions_format > MAX_FORMAT_NUMBER) {
        char *stringOfStars = "**********************************************************************\n\r";
        oemhwopts_macops->dbg.pr_ser(stringOfStars);
        oemhwopts_macops->dbg.pr_ser("** ERROR! OEMCFG's HW_OPTIONS_FORMAT is too new (0x%X).\n\r",oem_hwoptions_format);
        oemhwopts_macops->dbg.pr_ser("** Max supported HW_OPTIONS_FORMAT for this FW is (0x%X).\n\r",MAX_FORMAT_NUMBER);
        oemhwopts_macops->dbg.pr_ser(stringOfStars);
        macerrno = RFTC_ERR_UNREC_HWOPTFORMAT;
        return(-1);
    }

    return retval;
}
