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
#include <string.h>
#include <rftc_profiles.h>

#define RFTC_PROFILE_DUMP_XCVR_TABLE    0

FM13RD_ADDR_RANGE_t xcvr_address_ranges[] = {
    { 0x0C01, 0x0C0C }, // 12
    { 0x0C10, 0x0C10 }, // 1
    { 0x0C20, 0x0C23 }, // 4
    { 0x0C31, 0x0C3E }, // 14
    { 0x0C40, 0x0C43 }, // 4
    { 0x0C50, 0x0C51 }, // 2
    { 0x0C54, 0x0C55 }, // 2
    { 0x0C58, 0x0C58 }, // 1
    { 0x0C60, 0x0C68 }, // 9
    { 0x0C70, 0x0C73 }, // 4
    { 0x0C76, 0x0C78 }, // 3
    { 0x0C7B, 0x0C7D }, // 3
    { 0x0C80, 0x0C82 }, // 3
    { 0x0C85, 0x0C87 }, // 3
    { 0x0C8A, 0x0C8C }, // 3
    { 0x0C90, 0x0CA0 }, // 17
    { 0x0CA2, 0x0CA3 }, // 2
    { 0x0CA5, 0x0CB3 }, // 15
    { 0x0CBF, 0x0CDF }, // 33
    { 0x0D00, 0x0D01 }, // 2
    { 0x0D20, 0x0D21 }, // 2
    { 0x0D30, 0x0D37 }, // 8
    { 0x0D3C, 0x0D45 }, // 10
    { 0x0D50, 0x0D75 }, // 38
    { 0x0D80, 0x0DA5 }, // 38
    { 0x0DB0, 0x0DD5 }, // 38
    { 0x0DE0, 0x0DE2 }, // 3
    { 0x0E21, 0x0E25 }, // 5
    { 0x0E30, 0x0E39 }, // 10
    { 0x0E61, 0x0E6E }, // 14
    { 0x0E81, 0x0E82 }, // 2
    { 0x0E87, 0x0E8A }, // 4
    { 0x0E8F, 0x0E92 }, // 4
    { 0x0EA0, 0x0EA3 }, // 4
    { 0x0EB0, 0x0EB6 }, // 7
    { 0x0EFD, 0x0EFF }, // 3
    { 0xFFFF, 0xFFFF }  // Table terminator
};

#include "rftc_profile_0.c"
#include "rftc_profile_1.c"
#include "rftc_profile_2.c"
#include "rftc_profile_3.c"
#include "rftc_profile_4.c"
#include "rftc_profile_5.c"
#include "rftc_profile_6.c"
#include "rftc_profile_7.c"
#include "rftc_profile_8.c"
#include "rftc_profile_9.c"
#include "rftc_profile_10.c"
#include "rftc_profile_11.c"
#include "rftc_profile_12.c"
#include "rftc_profile_13.c"
#include "rftc_profile_14.c"
#include "rftc_profile_15.c"
#include "rftc_profile_16.c"
#include "rftc_profile_17.c"
#include "rftc_profile_18.c"
#ifdef SUPPORT_6B
#include "rftc_profile_19.c"
#endif
/* Perform compile-time checks for the Xcvr RAM tables */
#if (XCVR_REG_PROFILE_0_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 0!"
#endif
#if (XCVR_REG_PROFILE_1_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 1!"
#endif
#if (XCVR_REG_PROFILE_2_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 2!"
#endif
#if (XCVR_REG_PROFILE_3_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 3!"
#endif
#if (XCVR_REG_PROFILE_4_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 4!"
#endif
#if (XCVR_REG_PROFILE_5_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 5!"
#endif
#if (XCVR_REG_PROFILE_6_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 6!"
#endif
#if (XCVR_REG_PROFILE_7_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 7!"
#endif
#if (XCVR_REG_PROFILE_8_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 8!"
#endif
#if (XCVR_REG_PROFILE_9_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 9!"
#endif
#if (XCVR_REG_PROFILE_10_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 10!"
#endif
#if (XCVR_REG_PROFILE_11_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 11!"
#endif
#if (XCVR_REG_PROFILE_12_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 12!"
#endif
#if (XCVR_REG_PROFILE_13_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 13!"
#endif
#if (XCVR_REG_PROFILE_14_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 14!"
#endif
#if (XCVR_REG_PROFILE_15_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 15!"
#endif
#if (XCVR_REG_PROFILE_16_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 16!"
#endif
#if (XCVR_REG_PROFILE_17_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 17!"
#endif
#if (XCVR_REG_PROFILE_18_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 18!"
#endif
#ifdef SUPPORT_6B
#if (XCVR_REG_PROFILE_19_COUNT > XCVR_REG_MAX_COUNT)
#error "Invalid number of Xcvr entries for Profile 19!"
#endif
#endif

/* Perform compile-time checks for the MAC register tables */
#if (MAC_REG_PROFILE_0_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 0!"
#endif
#if (MAC_REG_PROFILE_1_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 1!"
#endif
#if (MAC_REG_PROFILE_2_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 2!"
#endif
#if (MAC_REG_PROFILE_3_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 3!"
#endif
#if (MAC_REG_PROFILE_4_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 4!"
#endif
#if (MAC_REG_PROFILE_5_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 5!"
#endif
#if (MAC_REG_PROFILE_6_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 6!"
#endif
#if (MAC_REG_PROFILE_7_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 7!"
#endif
#if (MAC_REG_PROFILE_8_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 8!"
#endif
#if (MAC_REG_PROFILE_9_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 9!"
#endif
#if (MAC_REG_PROFILE_10_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 10!"
#endif
#if (MAC_REG_PROFILE_11_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 11!"
#endif
#if (MAC_REG_PROFILE_12_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 12!"
#endif
#if (MAC_REG_PROFILE_13_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 13!"
#endif
#if (MAC_REG_PROFILE_14_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 14!"
#endif
#if (MAC_REG_PROFILE_15_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 15!"
#endif
#if (MAC_REG_PROFILE_16_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 16!"
#endif
#if (MAC_REG_PROFILE_17_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 17!"
#endif
#if (MAC_REG_PROFILE_18_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 18!"
#endif
#ifdef SUPPORT_6B
#if (MAC_REG_PROFILE_19_COUNT > PROFILE_MAC_REG_MAX_COUNT)
#error "Invalid number of MAC register entries for Profile 19!"
#endif
#endif

/*
 * Do NOT change the order of these profiles. The index of each
 * entry in this list MUST MATCH the profile selector!!!
 */
rftc_link_profile_xcvr_regs_t linkProfileXcvrRegsTable[] = {
    { XCVR_REG_PROFILE_0_COUNT, rftc_xcvr_regs_profile_0 },        /* number of valid entries, profile index 0 */
    { XCVR_REG_PROFILE_1_COUNT, rftc_xcvr_regs_profile_1 },        /* number of valid entries, profile index 1 */
    { XCVR_REG_PROFILE_2_COUNT, rftc_xcvr_regs_profile_2 },        /* number of valid entries, profile index 2 */
    { XCVR_REG_PROFILE_3_COUNT, rftc_xcvr_regs_profile_3 },        /* number of valid entries, profile index 3 */
    { XCVR_REG_PROFILE_4_COUNT, rftc_xcvr_regs_profile_4 },        /* number of valid entries, profile index 4 */
    { XCVR_REG_PROFILE_5_COUNT, rftc_xcvr_regs_profile_5 },        /* number of valid entries, profile index 5 */
    { XCVR_REG_PROFILE_6_COUNT, rftc_xcvr_regs_profile_6 },          /* number of valid entries, profile index 6 */
    { XCVR_REG_PROFILE_7_COUNT, rftc_xcvr_regs_profile_7 },          /* number of valid entries, profile index 7 */
    { XCVR_REG_PROFILE_8_COUNT, rftc_xcvr_regs_profile_8 },          /* number of valid entries, profile index 8 */
    { XCVR_REG_PROFILE_9_COUNT, rftc_xcvr_regs_profile_9 },          /* number of valid entries, profile index 9 */
    { XCVR_REG_PROFILE_10_COUNT, rftc_xcvr_regs_profile_10 },        /* number of valid entries, profile index 10 */
    { XCVR_REG_PROFILE_11_COUNT, rftc_xcvr_regs_profile_11 },        /* number of valid entries, profile index 11 */
    { XCVR_REG_PROFILE_12_COUNT, rftc_xcvr_regs_profile_12 },        /* number of valid entries, profile index 12 */
    { XCVR_REG_PROFILE_13_COUNT, rftc_xcvr_regs_profile_13 },        /* number of valid entries, profile index 13 */
    { XCVR_REG_PROFILE_14_COUNT, rftc_xcvr_regs_profile_14 },        /* number of valid entries, profile index 14 */
    { XCVR_REG_PROFILE_15_COUNT, rftc_xcvr_regs_profile_15 },        /* number of valid entries, profile index 15 */
    { XCVR_REG_PROFILE_16_COUNT, rftc_xcvr_regs_profile_16 },        /* number of valid entries, profile index 16 */
    { XCVR_REG_PROFILE_17_COUNT, rftc_xcvr_regs_profile_17 },        /* number of valid entries, profile index 17 */
    { XCVR_REG_PROFILE_18_COUNT, rftc_xcvr_regs_profile_18 },        /* number of valid entries, profile index 18 */
#ifdef SUPPORT_6B
    { XCVR_REG_PROFILE_19_COUNT, rftc_xcvr_regs_profile_19 },        /* number of valid entries, profile index 19 */
#endif
    { 0xFFFFFFFF, 0 }                                              /* table terminator */
};

/* local function prototypes */
static int rftc_linkprofile_verify(struct macops* themacops);
#if (RFTC_PROFILE_DUMP_XCVR_TABLE)
static int rftc_linkprofile_dumpxcvrreglist(struct macops* themacops, unsigned int nSelector);
#endif

/******************************************************************************
 * NAME:    rftc_GetXcvrRegCount
 * DESC:    This function takes a pointer to a list of transceiver address
 *          ranges and tallies up the total number of addresses.
 *
 * USES:    Uses the following MAC virtual registers:
 *          none
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_GetXcvrRegCount(FM13RD_ADDR_RANGE_t *pAddrRangeList, unsigned int *pAddrCount) {
    int i;
    *pAddrCount = 0;
    for (i=0; pAddrRangeList[i].addrRangeStart != 0xFFFF; i++) {
        *pAddrCount += (pAddrRangeList[i].addrRangeEnd - pAddrRangeList[i].addrRangeStart) + 1;
    }
    return(0);
}

/******************************************************************************
 * NAME:    rftc_loadxcvrregs
 * DESC:    This function takes a pointer to a list of registers and loads
 *          that list into the transceiver.
 *
 * USES:    Uses the following MAC virtual registers:
 *          none
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_loadxcvrregs(struct macops *themacops,rftc_xcvrregs_t *pRegList) {
    int i;
    int retval=0;
    unsigned short t1;
    for (i=0; pRegList[i].address != 0xFFFF; i++) {
        if ((retval = themacops->FM13RDif.wr_reg(pRegList[i].address,pRegList[i].data)) != 0) {
            /* Return the retval without modifying macerrno */
            return(retval);
        }

        if(pRegList[i].address == 0xD20)
        {
            for(uint8_t count = 0; count < 100; count++)
            {
                /* Bug 10001: check 0x0D20 */
                themacops->FM13RDif.rd_reg(FM13RD_REG_DEC_CFG, &t1);

                if(t1 != pRegList[i].data)
                {
                    themacops->FM13RDif.wr_reg(FM13RD_REG_DEC_CFG, pRegList[i].data); // ³ö´íÂÊ1/10000
                }
                else
                {
                    break;
                }
            }
        }

        if(pRegList[i].address == 0xC33)
        {
            if(themacops->rftc.api.EnableDrmFilter == 1)
            {
                themacops->FM13RDif.wr_reg(FM13RD_REG_DCOC_CTL1, pRegList[i].data|0x18);
            }
        }
        if(pRegList[i].address == 0xCC0)
        {
            for(uint8_t x = 0; x < 32; x++)
            {
                rxFirCoeff[x] =  pRegList[i+x].data;
            }
        }
    }
    return(retval);
}

/******************************************************************************
 * NAME:    rftc_init_predistortion
 * DESC:    This function reads a MAC register to determine whether or not to
 *          enable predistortion (if the board was not calibrated for predistortion,
 *          it shouldn't have predistortion enabled.
 *
 * USES:    Uses the following MAC virtual registers:
 *          MAC_RFTC_PREDIST_COEFF0
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
#if defined(RFTC_ENABLE_PREDISTORTION_FOR_RIPPLE_REDUCTION)
int rftc_init_predistortion(struct macops* themacops) {
    return 0;
}
#endif // if defined(RFTC_ENABLE_PREDISTORTION_FOR_RIPPLE_REDUCTION)

/******************************************************************************
 * NAME:    rftc_updatelinkprofile
 * DESC:    This function loads the RF transceiver with all the registers
 *          associated with a given "link profile". The registers associated
 *          with a given link profile are stored in a table.
 *
 * USES:    Uses the following MAC virtual registers:
 *          HST_RFTC_CURRENT_PROFILE
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          MAC_PROF_CFG
 *          MAC_PROF_ID_HI
 *          MAC_PROF_ID_LO
 *          MAC_PROF_R2TMODTYPE
 *          MAC_PROF_TARI
 *          MAC_PROF_X
 *          MAC_PROF_PW
 *          MAC_PROF_RTCAL
 *          MAC_PROF_TRCAL
 *          MAC_PROF_DIVIDERATIO
 *          MAC_PROF_MILLERNUM
 *          MAC_PROF_T2RLINKFREQ
 *          MAC_PROF_VART2DELAY
 *          MAC_PROF_RXDELAY
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_updatelinkprofile(struct macops* themacops) {
    int retval=0;
    unsigned int vregCurProfile;
    unsigned int vregProfileCfg;
    rftc_link_profile_hdr_t linkProfHdr;
    rftc_link_profile_xcvr_regs_t linkProfXcvrRegs;

    /* Make sure CW is off when we do this... */
    if ((retval = themacops->rftc.api.CarrierWave_Off(themacops)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    /* Bug 10729                                                                   */
    /* Set the profile select to the current active profile, so it can be disabled */
    /* If this is the first time through, none are active and the default active   */
    /* profile value is used, and that's ok.                                       */
    if ((retval = themacops->hostif.loc_wr_reg(HST_RFTC_PROF_SEL, themacops->rftc.activeLinkProfile)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    /* Read MAC_RFTC_PROF_CFG from the host interface */
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_CFG, &vregProfileCfg)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    /* Mark the profile that is currently pointed to by the MAC's selector as being inactive */
    if ((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_PROF_CFG, vregProfileCfg & ~RFTC_LINKPROF_CFG_FLAG_ACTIVE)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    /* Read MAC_PROF_CURRENT_PROFILE from the host interface */
    if ((retval = themacops->hostif.loc_rd_reg(HST_RFTC_CURRENT_PROFILE, &vregCurProfile)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    vregCurProfile&=0xff;

    /* The current profile indicates which selector into the MAC_PROF* banked registers to use */
    if ((retval = themacops->rftc.api.GetLinkProfile(themacops,vregCurProfile,&linkProfHdr,&linkProfXcvrRegs)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    themacops->rftc.api.tx_prop_latency_usecs = linkProfHdr.prot.iso_18k6c.tx_prop_latency_usecs;

    /* Load the Link Profile into the RF Transceiver (FM13RD) if the table is not empty */
    if (0 < linkProfXcvrRegs.number_valid_entries) {
        if ((retval = themacops->rftc.LoadXcvrRegs(themacops,linkProfXcvrRegs.reglist)) != 0) {
            /* return the error, leaving macerrno unadulterated */
            return(retval);
        }
    } else {
        /* Attempting to load an invalid profile - error out */
        macerrno = RFTC_ERR_PROFILE_INVALID;
        return (-1);
    }

    /* Make sure the IRQ_MASK is set up correctly */
    if ((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_INTMASK1, 0x3000)) != 0) {
        /* Return the error without interfering with macerrno */
        return(retval);
    }

    /* Update the MAC's view of the selector (already done in GetLinkProfile, but don't rely */
    /* on the side effect)                                                                   */
    if ((retval = themacops->hostif.loc_wr_reg(HST_RFTC_PROF_SEL, vregCurProfile)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    /* Read MAC_RFTC_PROF_CFG from the host interface */
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_CFG, &vregProfileCfg)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    /* Mark the profile that is currently pointed to by the MAC's selector as being active */
    if ((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_PROF_CFG, vregProfileCfg | RFTC_LINKPROF_CFG_FLAG_ACTIVE)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    // Bug 10729 - Refresh the activeLinkProfile cache so we always know with certainty what was last
    //             written to the transceiver, without having to iterate through the bank of
    //             profile config registers to find which one is active.

    /* Set the active profile MAC register and the cache copy */
    if ((retval = themacops->hostif.loc_wr_reg(HST_RFTC_ACTIVE_PROFILE, vregCurProfile)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    themacops->rftc.activeLinkProfile = vregCurProfile;

    /* Some of the init files turn on carrier wave - make sure it's off when we leave. */
    if ((retval = themacops->rftc.api.CarrierWave_Off(themacops)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

#if defined(RFTC_ENABLE_PREDISTORTION_FOR_RIPPLE_REDUCTION)
//    if ((retval = rftc_init_predistortion(themacops)) != 0) {
//            /* return without modifying macerrno */
//            return(retval);
//    }
#endif

    return(retval);
}

/******************************************************************************
 * NAME:    rftc_get_linkprofile_xcvrregs
 * DESC:    This function returns a pointer to the list of transceiver
 *          registers associated with a given link profile selector
 *
 * USES:    Uses the following MAC virtual registers:
 *          none
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_get_linkprofile_xcvrregs(struct macops* themacops,
                                  unsigned int nSelector,
                                  rftc_link_profile_xcvr_regs_t *pLinkProfileXcvrRegs) {
    /* Find the corresponding LinkProfile register set. Do a little validation
     * by starting at the beginning of the table and making sure that the table-
     * terminator is not hit before the reg-list is found
     */
    int i;

    for (i=0; themacops->rftc.LinkProfileXcvrRegsTable[i].reglist != 0; i++) {
        if (i == nSelector) {
            *pLinkProfileXcvrRegs = themacops->rftc.LinkProfileXcvrRegsTable[i];
            return(0);
        }
    }
    /* If we get here, it means we didn't find a matching register set for the link profile */
    macerrno = RFTC_ERR_LPROFBADSELECTOR;
    return(-1);
}

/******************************************************************************
 * NAME:    rftc_getlinkprofile
 * DESC:    This function returns information about the specified link profile
 *
 * USES:    Uses the following MAC virtual registers:
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_getlinkprofile(struct macops* themacops,
                        unsigned int nSelector,
                        rftc_link_profile_hdr_t *pLinkProfileHdr,
                        rftc_link_profile_xcvr_regs_t *pLinkProfileXcvrRegs) {
    int retval=0;

    // Bug 10729 - Since the MAC firmware maintains a local copy of all select registers
    //             there is no need to worry about saving and restoring on behalf of
    //             the host interface.  They have their own view/copy of the selector

    /* set the selector to that which was passed into the function */
    if ((retval = themacops->hostif.loc_wr_reg(HST_RFTC_PROF_SEL, nSelector)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    /* Read the values from mac virtual regs into the pLinkProfileHeader structure */
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_CFG, &pLinkProfileHdr->Cfg)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    /* Read the values from mac virtual regs into the pLinkProfileHeader structure */
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_ID_HIGH, &pLinkProfileHdr->ID_high)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_ID_LOW, &pLinkProfileHdr->ID_low)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &pLinkProfileHdr->protocol)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_R2TMODTYPE, &pLinkProfileHdr->prot.iso_18k6c.R2T_mod_type)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_TARI, &pLinkProfileHdr->prot.iso_18k6c.Tari_nsecs)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_X, &pLinkProfileHdr->prot.iso_18k6c.X)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_PW, &pLinkProfileHdr->prot.iso_18k6c.PW_nsecs)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_RTCAL, &pLinkProfileHdr->prot.iso_18k6c.RTCal_nsecs)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_TRCAL, &pLinkProfileHdr->prot.iso_18k6c.TRCal_nsecs)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_DIVIDERATIO, &pLinkProfileHdr->prot.iso_18k6c.divide_ratio)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_MILLERNUM, &pLinkProfileHdr->prot.iso_18k6c.miller_num)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_T2RLINKFREQ, &pLinkProfileHdr->prot.iso_18k6c.T2R_link_freq)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_VART2DELAY, &pLinkProfileHdr->prot.iso_18k6c.var_T2_delay_usecs)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_RXDELAY, &pLinkProfileHdr->prot.iso_18k6c.RX_delay)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_TXPROPDELAY, &pLinkProfileHdr->prot.iso_18k6c.tx_prop_latency_usecs)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }


    if ((retval = rftc_get_linkprofile_xcvrregs(themacops,nSelector,pLinkProfileXcvrRegs)) != 0) {
        // Bug 10729 - No need to restore profile select on error since firmware has its own
        //             view/copy of the selector independent of the host interface view/copy.

        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    /* If we get here, it means we didn't encounter any errors - return success */
    return(0);
}

/******************************************************************************
 * NAME:    rftc_profile_validate_xcvr_addr
 * DESC:    This function checks the given transceiver register address to
 *          determine whether it is valid or not.
 *
 * USES:    Uses the following MAC virtual registers:
 *          none
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_profile_validate_xcvr_addr(unsigned short xcvraddr) {
    int i;
    for (i=0; xcvr_address_ranges[i].addrRangeStart != 0xFFFF; i++) {
        if (    (xcvraddr >= xcvr_address_ranges[i].addrRangeStart) &&
                (xcvraddr <= xcvr_address_ranges[i].addrRangeEnd)) {
            return(0);
        }
    }
    macerrno = RFTC_ERR_BADXCVRADDR;
    return(-1);
}

/******************************************************************************
 * NAME:    rftc_linkprofile_readfromxcvrreglist
 * DESC:    This function reads the data at the given transceiver address
 *          from a list of transceiver registers.
 *
 * USES:    Uses the following MAC virtual registers:
 *          none
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_linkprofile_readfromxcvrreglist(struct macops* themacops,
        unsigned int nSelector,
        unsigned short addr,
        unsigned short *pData) {
    unsigned int i;
    rftc_link_profile_xcvr_regs_t *pLinkProfileXcvrRegs;

    /* sanity check the selector */
    if (    !RFTC_DEFAULT_PROFILE_INDEX_CHECK(nSelector)
            && !RFTC_CUSTOM_PROFILE_INDEX_CHECK(nSelector) )
    {
        macerrno = RFTC_ERR_LPROFBADSELECTOR;
        return (-1);
    }

    pLinkProfileXcvrRegs = &(themacops->rftc.LinkProfileXcvrRegsTable[nSelector]);

    for (i=0; pLinkProfileXcvrRegs->reglist[i].address != 0xFFFF; i++)
    {
        if (pLinkProfileXcvrRegs->reglist[i].address == addr)
        {
            *pData = pLinkProfileXcvrRegs->reglist[i].data;
            return(0);
        }
    }

    macerrno = RFTC_ERR_XCVRADDRNOTINLIST;
    return(-1);
}

/******************************************************************************
 * NAME:    rftc_linkprofile_writetoxcvrreglist
 * DESC:    This function writes the given transceiver address and data to a
 *          list of transceiver registers.
 *
 * USES:    Uses the following MAC virtual registers:
 *          none
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_linkprofile_writetoxcvrreglist(struct macops* themacops,
                                        unsigned int nSelector,
                                        unsigned short addr,
                                        unsigned short data) {
    int retval = 0;
    unsigned int i;
    rftc_link_profile_xcvr_regs_t *pLinkProfileXcvrRegs;

    /* sanity check the selector */
    if (    !RFTC_DEFAULT_PROFILE_INDEX_CHECK(nSelector)
            && !RFTC_CUSTOM_PROFILE_INDEX_CHECK(nSelector) )
    {
        macerrno = RFTC_ERR_LPROFBADSELECTOR;
        return (-1);
    }

    pLinkProfileXcvrRegs = &(themacops->rftc.LinkProfileXcvrRegsTable[nSelector]);

    for (i=0; pLinkProfileXcvrRegs->reglist[i].address != 0xFFFF; i++)
    {
        if (pLinkProfileXcvrRegs->reglist[i].address == addr)
        {
            /* The address is already in the list, write the data */
            pLinkProfileXcvrRegs->reglist[i].data = data;
            return(0);
        }
    }

    /* Address is not in the list yet, add to the list if there is enough space */
    if ( XCVR_REG_MAX_COUNT > pLinkProfileXcvrRegs->number_valid_entries )
    {
        /* Add the (address,data) pair to the end of the table,
         * then do a post-increment on the number of valid entries.
         */
        pLinkProfileXcvrRegs->reglist[ pLinkProfileXcvrRegs->number_valid_entries   ].address = addr;
        pLinkProfileXcvrRegs->reglist[ pLinkProfileXcvrRegs->number_valid_entries++ ].data    = data;

        /* Move the table terminator to its new location */
        pLinkProfileXcvrRegs->reglist[ pLinkProfileXcvrRegs->number_valid_entries ].address = 0xFFFF;
        pLinkProfileXcvrRegs->reglist[ pLinkProfileXcvrRegs->number_valid_entries ].data    = 0xFFFF;
    }
    else
    {
        /* This is an ERROR case!
         * If the address was not found in the initial search, and there is no
         * more space in the table, then we must be adding an address
         * not supported by the chip.
         */
        macerrno = RFTC_ERR_XCVRADDRNOTINLIST;
        retval = -1;
    }

    return (retval);
}

/******************************************************************************
 * NAME:    rftc_linkprofile_flagasmodified
 * DESC:    This function flags the link profile associated with the given selector
 *          as having been modified.
 *
 * USES:    Uses the following MAC virtual registers:
 *          HST_RFTC_PROF_SEL
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          MAC_RFTC_PROF_CFG
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_linkprofile_flagasmodified(struct macops* themacops,unsigned int nSelector) {
    unsigned int nProfCfgReg;
    int retval=0;

    // Bug 10729 - Since the MAC firmware maintains a local copy of all select registers
    //             there is no need to worry about saving and restoring on behalf of
    //             the host interface.  They have their own view/copy of the selector


    /* set the selector to that which was passed into the function */
    if ((retval = themacops->hostif.loc_wr_reg(HST_RFTC_PROF_SEL, nSelector)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    /* Read/modify/write the MAC_RFTC_PROF_CFG reg to indicate that the profile is dirty */
    if ((retval = themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_CFG, &nProfCfgReg)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }
    nProfCfgReg |= RFTC_LINKPROF_CFG_FLAG_HOSTMOD;
    if ((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_PROF_CFG, nProfCfgReg)) != 0) {
        /* return the error, leaving macerrno unadulterated */
        return(retval);
    }

    // Bug 10729 - No need to restore profile select since firmware has its own
    //             view/copy of the selector independent of the host interface view/copy.

    return(0);
}

/******************************************************************************
 * NAME:    rftc_profile_readxcvrreg
 * DESC:    This function implements the CMD_LPROF_RDXCVRREG command.
 *
 * USES:    Uses the following MAC virtual registers:
 *          HST_RFTC_PROF_SEL
 *          HST_LPROF_ADDR
 *
 * UPDATES: Updates the following MAC virtual registers:
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_profile_readxcvrreg(struct macops* themacops) {
    int retval;
    unsigned int txlen;
    unsigned int lprof_sel_reg;
    unsigned int lprof_addr_reg;
    unsigned short rdsel;
    unsigned short rddata;
    unsigned short rdaddr;
    struct hostpkt_lprof_read_reg lprofrdpkt;
    struct hostif_txflags txflags;

    retval = 0;

    /* pull in the HST_LPROF_SEL register */
    if ((retval = themacops->hostif.loc_rd_reg(HST_LPROF_SEL, &lprof_sel_reg)) != 0) {
        themacops->dbg.pr_ser("%s BAD - failed to read HST_LPROF_SEL register???\r\n",
                              __FUNCTION__);
        return(retval);
    }

    /* pull in the HST_LPROF_ADDR register */
    if((retval = themacops->hostif.loc_rd_reg(HST_LPROF_ADDR, &lprof_addr_reg)) != 0) {
        themacops->dbg.pr_ser("%s BAD - failed to read HST_LPROF_ADDR register???\r\n",
                              __FUNCTION__);
        return(retval);
    }

    /* setup the 8 bit selector and 12 bit address */
    rdsel = lprof_sel_reg & 0x000000FF;
    rdaddr = lprof_addr_reg & 0x00000FFF;
    rddata = 0;

    /* sanity check FM13RD address */
    if ((retval = themacops->rftc.api.ValidateXcvrAddr(rdaddr)) != 0) {
        return(retval);
    }

    /* read from the link profile xcvr register list */
    if ((retval = rftc_linkprofile_readfromxcvrreglist(themacops, rdsel, rdaddr, &rddata)) != 0) {
        themacops->dbg.pr_ser("%s BAD - failed to read link-profile selector = 0x%x, reg addr = 0x%x\r\n",
                              __FUNCTION__, rdsel, rdaddr);
        return(retval);
    }

    /* setup and transmit a packet to the host containing the data */
    lprofrdpkt.cmn.pkt_ver  = RFID_PACKET_VER_LPROF_READ_REG;
    lprofrdpkt.cmn.flags    = 0;
    lprofrdpkt.cmn.pkt_type = RFID_PACKET_TYPE_LPROF_READ_REG;
    lprofrdpkt.cmn.pkt_len  = RFID_PACKET_LEN_LPROF_READ_REG;
    lprofrdpkt.sel = rdsel;
    lprofrdpkt.addr = rdaddr;
    lprofrdpkt.data = rddata;

    txflags.flags = HOSTTX_NONE;
    txlen = RFID_PACKET_FULL_BYTE_LEN(lprofrdpkt.cmn.pkt_len);
    if ((retval = themacops->hostif.tx((unsigned char*)&lprofrdpkt, &txlen, &txflags)) != HOSTIF_IO_OK) {
        /* we consider this critical*/
        return(retval);
    }

    return(0);

}

/******************************************************************************
 * NAME:    rftc_profile_writexcvrreg
 * DESC:    This function implements the CMD_LPROF_WRXCVRREG command.
 *
 * USES:    Uses the following MAC virtual registers:
 *          HST_RFTC_PROF_SEL
 *          HST_LPROF_ADDR
 *          HST_LPROF_DATA
 *
 * UPDATES: Updates the following MAC virtual registers:
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_profile_writexcvrreg(struct macops* themacops) {
    int retval, tmpret;
    unsigned int lprof_sel_reg;
    unsigned int lprof_addr_reg;
    unsigned int lprof_data_reg;
    unsigned short wrsel;
    unsigned short wrdata;
    unsigned short wraddr;

    retval = 0;

    /* pull in the LPROF, SELECTOR, ADDRESS and DATA registers fron the host interface */
    if ((retval = themacops->hostif.loc_rd_reg(HST_LPROF_SEL, &lprof_sel_reg)) != 0) {
        /* this is BAD */
        themacops->dbg.pr_ser("%s BAD - failed to read HST_LPROF_SEL register???\r\n",
                              __FUNCTION__);
        /* don't need to override macerrno */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(HST_LPROF_ADDR, &lprof_addr_reg)) != 0) {
        /* this is BAD */
        themacops->dbg.pr_ser("%s BAD - failed to read HST_LPROF_ADDR register???\r\n",
                              __FUNCTION__);
        return(retval);
    }
    if ((retval = themacops->hostif.loc_rd_reg(HST_LPROF_DATA, &lprof_data_reg)) != 0) {
        /* this is BAD */
        themacops->dbg.pr_ser("%s BAD - failed to read HST_LPROF_DATA register???\r\n",
                              __FUNCTION__);
        return(retval);
    }

    /* setup the 8 bit selector, 12 bit address & 16bit data */
    wrsel = lprof_sel_reg & 0x000000FF;
    wraddr = lprof_addr_reg & 0x00000FFF;
    wrdata = lprof_data_reg & 0x0000FFFF;

    /* sanity check tilden address */
    if ((retval = themacops->rftc.api.ValidateXcvrAddr(wraddr)) != 0) {
        return(retval);
    }

    /* Write to the CFG reg to indicate that profile was tampered with */
    if ((tmpret = rftc_linkprofile_flagasmodified(themacops,wrsel)) != 0) {
        // Return without perturbing macerrno
        return(tmpret);
    }

    /* Write the data to the reglist */
    if ((tmpret = rftc_linkprofile_writetoxcvrreglist(themacops,wrsel,wraddr,wrdata)) != 0) {
        // Return without perturbing macerrno
        return(tmpret);
    }

#if (RFTC_PROFILE_DUMP_XCVR_TABLE)
    rftc_linkprofile_dumpxcvrreglist(themacops, wrsel);
#endif

    return retval;
}

/******************************************************************************
 * NAME:    rftc_profile_init_custom_profile_tables
 * DESC:    This initializes the Xcvr RAM tables for the custom profiles.
 *
 * USES:    Uses the following MAC virtual registers:
 *          None.
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          None.
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_profile_init_custom_profile_tables(struct macops* themacops)
{
    int retval = 0;
    int i, j;
    unsigned int regList;
    unsigned short address,data;
    LINKPROFILE_HEADER0 profileHeader;
    rftc_link_profile_xcvr_regs_t *pLinkProfileXcvrRegs;
    unsigned int startAddress;

    for(i = 0; i < RFTC_NUM_CUSTOM_PROFILES; i++)
    {
        /* Determine the start address in the OEM config section */
        startAddress = OEMCFGBASE_CUSTOM_LPROF0 + (i * OEMCFG_LPROF_SIZE);

        /* Get the RAM table entry from the list of Xcvr tables */
        pLinkProfileXcvrRegs = &(themacops->rftc.LinkProfileXcvrRegsTable[i+RFTC_CUSTOM_LPROF_START_INDEX]);

        /* memset the Xcvr table */
        memset(pLinkProfileXcvrRegs->reglist, 0xFF, ( (XCVR_REG_MAX_COUNT+1) * sizeof(rftc_xcvrregs_t)));

        /* Read the profile header to determine if this profile is activated */
        if ((retval = themacops->oemcfg.local_read(startAddress, (unsigned int*)&profileHeader)) != 0)
        {
            /* Could not read from OEM - just exit */
            return(retval);
        }

        if (profileHeader.valid_flag == 0)
        {
            /* Empty custom profile - just continue */
            continue;
        }

        if (OEMCFG_LPROF_XCVR_SIZE < profileHeader.xcvr_size)
        {
            /* This is an indication of an invalid profile... just continue */
            macerrno = RFTC_ERR_INVALID_OEM_PROFILE_HEADER;
            continue;
        }

        for(j = 0; j < profileHeader.xcvr_size; j++)
        {
            if ((retval = themacops->oemcfg.local_read(startAddress + OEMCFG_LPROF_HEAD_SIZE + OEMCFG_LPROF_VREG_SIZE + j, &regList)) != 0)
            {
                /* Could not read from OEM - just exit */
                return(retval);
            }

            address = regList>>16;
            data = regList &0xffff;

            if(address == 0xffff)
            {
                break;
            }

            /* Validate the address */
            if ((retval = themacops->rftc.api.ValidateXcvrAddr(address)) != 0)
            {
                /* Invalid address found - just exit with a good error code so we don't enter the debug shell */

                /* memset the Xcvr table */
                memset(pLinkProfileXcvrRegs->reglist, 0xFF, ( (XCVR_REG_MAX_COUNT+1) * sizeof(rftc_xcvrregs_t)));

                /* Invalidate the number of entries - set to zero */
                pLinkProfileXcvrRegs->number_valid_entries = 0;

                /* Return good error code so we don't drop into debug shell */
                return(0);
            }

            /* Write the data to the reglist */
            if ((retval = rftc_linkprofile_writetoxcvrreglist(themacops,(i+RFTC_CUSTOM_LPROF_START_INDEX),address,data)) != 0) {
                /* Could not write to the Xcvr reglist - just exit */
                return(retval);
            }
        }
    }

    return (retval);
}

/******************************************************************************
 * NAME:    rftc_linkprofile_verify
 * DESC:    This function verifies the (default) link profiles.
 *          Currently this function only verifies if the Xcvr address is valid.
 *          As an optimization, this validation is not done for the custom
 *          profiles since this is already being done by the function
 *          rftc_profile_init_custom_profile_tables().
 *
 * USES:    Uses the following MAC virtual registers:
 *          none
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_linkprofile_verify(struct macops* themacops)
{
    int retval = 0;
    int i,j;
    rftc_link_profile_xcvr_regs_t *pLinkProfileXcvrRegs;
    unsigned short address;

    for (i = 0; i < RFTC_NUM_DEFAULT_PROFILES; i++)
    {
        /* Get the RAM table entry from the list of Xcvr tables */
        pLinkProfileXcvrRegs = &(themacops->rftc.LinkProfileXcvrRegsTable[i]);

        /* Validate the addresses */
        for (j = 0; pLinkProfileXcvrRegs->reglist[j].address != 0xFFFF; j++)
        {
            address = pLinkProfileXcvrRegs->reglist[j].address;
            if ((retval = themacops->rftc.api.ValidateXcvrAddr(address)) != 0)
            {
                return(retval);
            }
        }

    }

    return (retval);
}

#if (RFTC_PROFILE_DUMP_XCVR_TABLE)
/******************************************************************************
 * NAME:    rftc_linkprofile_dumpxcvrreglist
 * DESC:    This function outputs a Xcvr register list using debug packets.
 *          Only used for debugging purposes.
 *
 * USES:    Uses the following MAC virtual registers:
 *          none
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          none
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_linkprofile_dumpxcvrreglist(struct macops* themacops, unsigned int nSelector)
{
    unsigned int i;
    rftc_link_profile_xcvr_regs_t *pLinkProfileXcvrRegs;

    /* sanity check the selector */
    if (    !RFTC_DEFAULT_PROFILE_INDEX_CHECK(nSelector)
            && !RFTC_CUSTOM_PROFILE_INDEX_CHECK(nSelector) )
    {
        macerrno = RFTC_ERR_LPROFBADSELECTOR;
        return (-1);
    }

    pLinkProfileXcvrRegs = &(themacops->rftc.LinkProfileXcvrRegsTable[nSelector]);

    for (i=0; pLinkProfileXcvrRegs->reglist[i].address != 0xFFFF; i++)
    {
        AddDebugPacket32(themacops,DEBUG_ID_GENERIC_1, (pLinkProfileXcvrRegs->reglist[i].address << 16)
                         |(pLinkProfileXcvrRegs->reglist[i].data) );
    }

    /* Ouput one more time - so we can see the table terminator */
    AddDebugPacket32(themacops,DEBUG_ID_GENERIC_1, (pLinkProfileXcvrRegs->reglist[i].address << 16)
                     |(pLinkProfileXcvrRegs->reglist[i].data) );

    SendDebugPacket(themacops,DEBUG_ID_GENERIC_1);

    return(0);
}
#endif

/******************************************************************************
 * NAME:    rftc_profile_init
 * DESC:    This function initializes the RFTC Profiles module.
 *
 * USES:    Uses the following MAC virtual registers:
 *          None.
 *
 * UPDATES: Updates the following MAC virtual registers:
 *          None.
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_profile_init(struct macops* themacops) {
    int retval = 0;

    themacops->rftc.LoadXcvrRegs = rftc_loadxcvrregs;
    themacops->rftc.LinkProfileXcvrRegsTable = linkProfileXcvrRegsTable;
    themacops->rftc.api.UpdateLinkProfile = rftc_updatelinkprofile;
    themacops->rftc.api.GetLinkProfile = rftc_getlinkprofile;
    themacops->rftc.api.ReadLinkProfXcvrReg = rftc_profile_readxcvrreg;
    themacops->rftc.api.WriteLinkProfXcvrReg = rftc_profile_writexcvrreg;
    themacops->rftc.api.ValidateXcvrAddr = rftc_profile_validate_xcvr_addr;
    /* Default the activeLinkProfile to 0, since it's initial value is only used in
     * rftc_update_link_profile to disable the current active profile. During init
     * there is no active profile (we call rftc_update_link_profile to load and establish
     * the active profile, so the disable logic is benign, no matter what initial value we
     * use here
    */
    themacops->rftc.activeLinkProfile = 0;

    /* Initialize the Xcvr RAM tables for the custom profiles */
    if ((retval = rftc_profile_init_custom_profile_tables(themacops)) != 0) {
        return(retval);
    }

    /* Verify the default profiles */
    if ((retval = rftc_linkprofile_verify(themacops)) != 0) {
        return(retval);
    }

    /* Load the initial profile into FM13RD and update the associated
     * local variables.
     */
    if ((retval = rftc_updatelinkprofile(themacops)) != 0) {
        return(retval);
    }

    return(0);
}
