/*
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
#include <rftc_init.h>
#include "rftc_chanctl.h"

#include "socket.h"
#include "w5500_spi.h"
#include "w5500.h"
#include "w5500_conf.h"

static int targetPowerTenthDbm;
int pa_pwr_offset = 0;
static uint32_t pa_apc_adc = 0;

//=========LG===========
unsigned short net_cnt;
uint8_t channel_cnt;

uint8_t  antID_channel;
uint8_t  rx_channel_high_freq_flag=1;
//外置天线高电平
unsigned char   receiverIDantenna=2;//1:内置天线，CLEAR_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);；2外置天线，SET_BIT(GPIOC->PDOR, LL_GPIO_PIN_4);
unsigned char	  freq = 0x01;
unsigned char   rev_freq = 0x81;
unsigned char   tx_helper_cmd;
unsigned short  cur_helper_id_num=0,upload_helper_id_num;
extern unsigned char  Helper_ID[128];  //[num_id];
extern uint8_t antID[128];
extern uint8_t antPWR[128];
extern void networkFunction(uint8_t helperID, uint8_t helperFreq, uint8_t sel);

unsigned char helper_id_cnt;
extern unsigned char    re_helper_ID_num;
extern uint8_t  W5500_flag;
extern uint8_t  MCU_tx_flag;
void delay_time_1nop(uint32_t n);
//=========LG===========

#define GET_LOWER_16BITS(uint32Word) ((unsigned short)(uint32Word & 0xFFFF))
#define GET_UPPER_16BITS(uint32Word) ((unsigned short)((uint32Word >> 16) & 0xFFFF))

#define PLL_LOCK_READ_WAIT_TIME_US           100
#define PLL_LOCK_GUARD_BAND_WAIT_TIMEOUT_US  500
#define PLL_LOCK_GUARD_BAND_DIVIDER_VALUE    24

typedef struct LockChanRegs_s {
    unsigned int vreg_pllDivMultFactor;
    unsigned int vreg_pllCDACCTL;
    unsigned int vreg_pllLockTimeout;
    unsigned int pllMultiplyFactor;
    unsigned short pllDivideRatio;
    unsigned char pllCDACBandMin;
    unsigned char pllCDACBandMax;
    unsigned char pllCDACBandLast;
    unsigned char pllCDACMinGuardBand;
    unsigned int pllCDACLowGuardBandMult;
    unsigned int pllCDACHighGuardBandMult;
    unsigned int pllLockTimeout_ns;
    unsigned int frqChan;
    unsigned int frqChanCfg;
} LockChanRegs_t;

#define MAX_SIZE_GROSS_GAIN_TABLE 95

/* Warning - do not change the order of this table!! */
GrossGain_t gross_gain_table[] =
{
    { 0x6f81, 0x810f, 0x0431, 0xC000}, //dbm 0
    { 0x6f81, 0x810f, 0x0431, 0xC000}, //dbm 5
    { 0x6f81, 0x810f, 0x0431, 0xC000}, //dbm 0
    { 0x6f81, 0x810f, 0x0431, 0xC000}, //dbm 5
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 0
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 5
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 0
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 5
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 0
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 5
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 0
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 5
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 0
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 5
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 0
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 5
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 0
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 5
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 10
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 15
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 20
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 25
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 30
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 35
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 40
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 45
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 50
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 55
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 60
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 65
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 70
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 75
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 80
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 85
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 90
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //dbm 95
    { 0x6f81, 0x810f, 0x0430, 0xC000 }, //-26.7dbm 100
    { 0x6f81, 0x810f, 0x0430, 0xC000 }, //-26.7dbm 105
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //-23.3dbm 110
    { 0x6f81, 0x810f, 0x0431, 0xC000 }, //-23.3dbm 115
    { 0x6f81, 0x810f, 0x0432, 0xC000 }, //-20.8dbm 120
    { 0x6f81, 0x810f, 0x0432, 0xC000 }, //-20.8dbm 125
    { 0x6f81, 0x810f, 0x0433, 0xC000 }, //-18.9dbm 130 -->16.7
    { 0x6f81, 0x810f, 0x0433, 0xC000 }, //-18.9dbm 135 -->16.7
    { 0x6f82, 0x810f, 0x0430, 0xC000 }, //-17.9dbm 140 -->17.6
    { 0x6f82, 0x810f, 0x0430, 0xC000 }, //-17.9dbm 145 -->17.6
    { 0x6f83, 0x810f, 0x0430, 0xC000 }, //-16.0dbm 140 -->19.4
    { 0x6f84, 0x810f, 0x0430, 0xC000 }, //-15.6dbm 145 -->19.5
    { 0x6f88, 0x810f, 0x0430, 0xC000 }, //-15.0dbm 150 -->20.2
    { 0x6f90, 0x810f, 0x0430, 0xC000 }, //-14.4dbm 155 -->20.5
    { 0x6f89, 0x810f, 0x0430, 0xC000 }, //-14.0dbm 160 -->21.3
    { 0x6f91, 0x810f, 0x0430, 0xC000 }, //-13.5dbm 165 -->21.5
    { 0x6f91, 0x810f, 0x0430, 0xC000 }, //-13.5dbm 170 -->21.5
    { 0x6f86, 0x810f, 0x0430, 0xC000 }, //-12.5dbm 175 -->22.6
    { 0x6f82, 0x810f, 0x0432, 0xC000 }, //-12.0dbm 180 -->23.0
    { 0x6f88, 0x810f, 0x0431, 0xC000 }, //-11.5dbm 185 -->23.3
    { 0x6f90, 0x810f, 0x0431, 0xC000 }, //-11.0dbm 190 -->23.7
    { 0x6f89, 0x810f, 0x0431, 0xC000 }, //-10.4dbm 195 -->24.4
    { 0x6f91, 0x810f, 0x0431, 0xC000 }, //-10.0dbm 200 -->24.6
    { 0x6f84, 0x810f, 0x0432, 0xC000 }, //-09.7dbm 205 -->24.9
    { 0x6f86, 0x810f, 0x0431, 0xC000 }, //-09.0dbm 200 -->25.7
    { 0x6f8A, 0x810f, 0x0431, 0xC000 }, //-08.5dbm 205 -->25.9
    { 0x6f8B, 0x810f, 0x0431, 0xC000 }, //-08.0dbm 210 -->26.4
    { 0x6f98, 0x810f, 0x0431, 0xC000 }, //-07.5dbm 215 -->26.7
    { 0x6f88, 0x810f, 0x0433, 0xC000 }, //-07.0dbm 220 -->27.1
    { 0x6f85, 0x810f, 0x0433, 0xC000 }, //-06.5dbm 225 -->27.7
    { 0x6f89, 0x810f, 0x0433, 0xC000 }, //-06.0dbm 230 -->28.2
    { 0x6f91, 0x810f, 0x0433, 0xC000 }, //-05.5dbm 235 -->28.4
    { 0x6f85, 0x810f, 0x0434, 0xC000 }, //-05.0dbm 240 -->29
    { 0x6f89, 0x810f, 0x0434, 0xC000 }, //-04.5dbm 245
    { 0x6f91, 0x810f, 0x0434, 0xC000 }, //-04.0dbm 250
    { 0x6f8C, 0x810f, 0x0433, 0xC000 }, //-03.5dbm 255
    { 0x6f86, 0x810f, 0x0434, 0xC000 }, //-03.0dbm 260
    { 0x6fA2, 0x810f, 0x0434, 0xC000 }, //-02.5dbm 265
    { 0x6f8C, 0x810f, 0x0434, 0xC000 }, //-02.0dbm 270
    { 0x6f8A, 0x810f, 0x0435, 0xC000 }, //-01.5dbm 275
    { 0x6f87, 0x810f, 0x0435, 0xC000 }, //-01.0dbm 280
    { 0x6f93, 0x810f, 0x0435, 0xC000 }, //-00.5dbm 285
    { 0x6f92, 0x810f, 0x0436, 0xC000 }, //+00.0dbm 290
    { 0x6fA3, 0x810f, 0x0436, 0xC000 }, //+00.5dbm 295
    { 0x6f92, 0x810f, 0x0437, 0xC000 }, //+01.0dbm 300
    { 0x6fA3, 0x810f, 0x0437, 0xC000 }, //+01.5dbm 305
    { 0x6f87, 0x810f, 0x0438, 0xC000 }, //+02.0dbm 310
    { 0x6f93, 0x810f, 0x0438, 0xC000 }, //+02.5dbm 315
    { 0x6f8C, 0x810f, 0x0439, 0xC000 }, //+03.0dbm 320
    { 0x6f98, 0x810f, 0x0439, 0xC000 }, //+03.5dbm 325
    { 0x6f93, 0x810f, 0x043a, 0xC000 }, //+04.0dbm 330
    { 0x6f8b, 0x810f, 0x043b, 0xC000 }, //+04.5dbm 335
    { 0x6fb0, 0x810f, 0x043b, 0xC000 }, //+05.0dbm 340
    { 0x6f99, 0x810f, 0x043b, 0xC000 }, //+05.5dbm 345
    { 0x6fa9, 0x810f, 0x043c, 0xC000 }, //+06.0dbm 350
    { 0x6fa5, 0x810f, 0x043d, 0xC000 }, //+06.5dbm 355
    { 0x6f8f, 0x810f, 0x043c, 0xC000 }, //+07.0dbm 360
    { 0x6fb2, 0x810f, 0x043d, 0xC000 }, //+07.5dbm 365
    { 0xFFFF, 0xFFFF, 0xFFFF, 0xC000 }, //79
};


GrossGain_t power_dbm_table[] =
{   //	  0xc50   0xc51   0xc54   0xc58
    { 0xFFFF, 0xFFFF, 0xFFFF, 0xC000}, //dbm 0
    { 0xFFFF, 0xFFFF, 0xFFFF, 0xC000}, //dbm 1
    { 0xFFFF, 0xFFFF, 0xFFFF, 0xC000}, //dbm 2
    { 0xFFFF, 0xFFFF, 0xFFFF, 0xC000}, //dbm 3
    { 0xFFFF, 0xFFFF, 0xFFFF, 0xC000}, //dbm 4
    { 0x6F81, 0x810F, 0x0430, 0xC000}, //dbm 5
    { 0x6F81, 0x810F, 0x0430, 0xC100}, //dbm 6
    { 0x6F81, 0x810F, 0x0430, 0xC200}, //dbm 7
    { 0x6F81, 0x810F, 0x0430, 0xC300}, //dbm 8
    { 0x6F81, 0x810F, 0x0430, 0xC400}, //dbm 9
    { 0x6F81, 0x810F, 0x0430, 0xC500}, //dbm 10
    { 0x6F81, 0x810F, 0x0432, 0xC100}, //dbm 11
    { 0x6F81, 0x810F, 0x0432, 0xC200}, //dbm 12
    { 0x6F81, 0x810F, 0x0432, 0xC300}, //dbm 13
    { 0x6F81, 0x810F, 0x0432, 0xC400}, //dbm 14
    { 0x6F81, 0x810F, 0x0432, 0xC500}, //dbm 15
    { 0x6F81, 0x810F, 0x0432, 0xC500}, //dbm 16
    { 0x6F81, 0x810F, 0x0432, 0xC500}, //dbm 17
    { 0x6F82, 0x810F, 0x0430, 0xC500}, //dbm 18
    { 0x6F81, 0x810F, 0x0434, 0xC500}, //dbm 19
    { 0x6F84, 0x810F, 0x0430, 0xC500}, //dbm 20
    { 0x6F90, 0x810F, 0x0430, 0xC500}, //dbm 21
    { 0x6F81, 0x810F, 0x0436, 0xC500}, //dbm 22
    { 0x6F8A, 0x810F, 0x0430, 0xC500}, //dbm 23
    { 0x6F88, 0x810F, 0x0431, 0xC500}, //dbm 24
    { 0x6FAC, 0x810F, 0x0430, 0xC500}, //dbm 25
    { 0x6F82, 0x810F, 0x0433, 0xC500}, //dbm 26
    { 0x6FBF, 0x810F, 0x0430, 0xC500}, //dbm 27
    { 0x6f99, 0x810F, 0x0431, 0xC500}, //dbm 28
    { 0x6f9c, 0x810F, 0x0431, 0xC500}, //dbm 29
    { 0x6f8a, 0x810F, 0x0432, 0xC500}, //dbm 30 //OEM 1076+3*30
    { 0x6FA9, 0x810F, 0x0432, 0xC500}, //dbm 31 //OEM 1076+3*31 = 10D3
    { 0x6F9D, 0x810F, 0x0432, 0xC500}, //dbm 32 //OEM 1076+3*32 = 10D6
    { 0x6F85, 0x810F, 0x0436, 0xC500}, //dbm 33 //OEM 1076+3*31 = 10D9
    { 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF}, //
};

typedef union
{
    unsigned int raw;
    struct
    {
        unsigned int    pa_pabias : 5,
                 vco_band : 3,
                 vco_bias : 9,
                 rfu      : 15;
    } fld;
} PLLLockStat0Value_t;


static short ncosine_regs[76];

static unsigned short original_cosine_regs[76] =
{
    0xFFEF, 0xFFDD, 0xFFCC, 0xFFBE, 0xFFB5, 0xFFB4, 0xFFBC, 0xFFCF,
    0xFFEE, 0x0015, 0x0045, 0x0078, 0x00AB, 0x00D6, 0x00F0, 0x00F1,
    0x00D0, 0x0083, 0x0000, 0xFF3F, 0xFE39, 0xFCEA, 0xFB50, 0xF96B,
    0xF741, 0xF4D8, 0xF23D, 0xEF7E, 0xECAA, 0xE9D6, 0xE715, 0xE47C,
    0xE220, 0xE014, 0xDE69, 0xDD2D, 0xDC6B, 0xDC2A, 0x0020, 0x0033,
    0x0039, 0x003E, 0x003F, 0x0040, 0x0042, 0x0049, 0x0059, 0x0078,
    0x00AA, 0x00F5, 0x015E, 0x01EA, 0x029C, 0x0378, 0x047D, 0x05AA,
    0x06FB, 0x0869, 0x09EB, 0x0B77, 0x0CFF, 0x0E75, 0x0FC9, 0x10EB,
    0x11CC, 0x125E, 0x1294, 0x1265, 0x11CC, 0x10C4, 0x0F50, 0x0D76,
    0x0B40, 0x08BA, 0x05F5, 0x0305
};

/* 0.5db step - 1.06^n */
static float power_steps[41] =
{
    1.00,
    1.12, 1.21, 1.33, 1.38, 1.42, 1.52, 1.61, 1.69,
    1.79, 1.91, 2.01, 2.13, 2.26, 2.42, 2.54, 2.69,
    2.85, 3.03, 3.21, 3.40, 3.60, 3.82, 4.04, 4.29,
    4.55, 4.82, 5.11, 5.42, 5.74, 6.09, 6.45, 6.84,
    7.25, 7.69, 8.15, 8.64, 9.15, 9.70, 10.28,10.91
};

int get_target_powerdbm(struct macops *themacops,float *pTargetPowerDBm,unsigned int cwon_flag)
{
    unsigned int targetPowerTenthDbm;
    int retval = 0;

    /* Get the desired power setting from the host */
    if(cwon_flag & RFTC_CWON_FLAG_USE_TEST_RFPOWER)
    {
        retval |= themacops->hostif.loc_rd_reg(HST_TEST_RFPOWER, &targetPowerTenthDbm);
    }
    else
    {
        retval |= themacops->hostif.loc_rd_reg(HST_ANT_DESC_RFPOWER, &targetPowerTenthDbm);
    }
    /* Target power is in 0.1dBm units when it is read from the MAC VReg.
     * Convert it to dBm for use in power-control routines.
     */
    *pTargetPowerDBm = ((float)targetPowerTenthDbm) / 10.0;

    return retval;
}

int set_target_powerdbm(struct macops *themacops, float targetPowerDBm)
{
    int retval = 0;
    int i, step;
    int16_t tmpval;
    float fval;

    if(targetPowerDBm < 10)
    {
        targetPowerDBm = 10;
        themacops->hostif.loc_wr_reg(HST_ANT_DESC_RFPOWER, 100);
    }

    step = (int)((30.0 - targetPowerDBm) * 2 + 0.5);

    if(step < 0) return retval;

    for(i = 0; i < 76; i++)
    {
        tmpval = original_cosine_regs[i];
        fval = tmpval;
        fval = fval / power_steps[step];
        ncosine_regs[i] = (signed short)fval;
    }

    retval = themacops->FM13RDif.wr_regs(0xD50, (unsigned short*)ncosine_regs, 38);
    if(retval != 0) return retval;

    retval = themacops->FM13RDif.wr_regs(0xD80, (unsigned short*)&ncosine_regs[38], 38);

    fval = 200.0;
    fval = fval / power_steps[step];

    themacops->FM13RDif.wr_reg(FM13RD_REG_RAMP_LEN, (unsigned short)fval);

    retval = themacops->FM13RDif.wr_reg(0x0D43, (unsigned short)(fval*50));

    return retval;
}


typedef enum
{
    STATE_INITIALIZE = 1,
    STATE_FAIL,
    STATE_SUCCESS,
    STATE_DONE
} StateLockFreqChannel_e;


int rftc_lock_frequency(struct macops* themacops, int kHertz)
{
    int retval = 0;
    int div, mult;
    unsigned int algoTime;
    unsigned int algoStartTime;
    int freqkHz;
    int tmpval;
    unsigned short regLo1, regLo2, regVco2;
    int locked;
    unsigned int freqRegion = REGION_CHINA_920;

    freqkHz = kHertz;

    if((freqkHz < 840000) || (freqkHz > 960000)) {
        return -1;
    }

    if((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT1, 0)) != 0) {
        /* return error without modifying macerrno */
        return retval;
    }

    /* pll enable */
    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_PLL_EN, 0x1FF)) != 0) {
        return retval;
    }

    /* setup the Regulatory Region */
    if((retval = themacops->hostif.loc_rd_reg(HST_REGULATORY_REGION, &freqRegion)) != 0)
    {
        return retval;
    }

    themacops->dbg.pr_ser("freqRegion = %d\r\n",freqRegion);
    if(freqRegion == REGION_FCC) {
        div = 48;  // 1MHz
    } else if(freqRegion == REGION_CHINA_840) {
        div = 96;  // 500kHz
    } else if(freqRegion == REGION_CHINA_920) {
        div = 96;  // 500kHz
    } else if(freqRegion == REGION_ETSI) {
        div = 120; // 400kHz
    } else {
        div = 96;  // 500kHz, china
    }
    //
    tmpval = 12000/div;
    mult = freqkHz/tmpval;

    regLo1 = (mult>>16)<<15 | div;
    regLo2 = mult&0xffff;
    //regLo1:regLo1=48/分频间隔*4 例如：ETSI分频间隔100Khz regLo1=120=0x78;
    //regLo2:regLo2=freqkHz/分频间隔 例如：ETSI频率865.6   regLo2= 865.6Mhz/0.1Mhz=8656=21D0
    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_LO_FREQ1, regLo1)) != 0) {
        return retval;
    }

    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_LO_FREQ2, regLo2)) != 0) {
        return retval;
    }

    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x4030)) != 0) {
        return retval;
    }

    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL2, 0x1408)) != 0) {
        return retval;
    }


    if ((retval = themacops->cpu.get_lltimer(&algoStartTime)) != 0) {
        return retval;
    }

    locked = 0;
    /* wait pll locked, timeout 500us */
    while((!locked) && (themacops->cpu.diff_us(algoStartTime) < 500))
    {
        themacops->FM13RDif.rd_reg(FM13RD_REG_VCO_CTL2, &regVco2);
        locked = regVco2>>15;
    }

    if(locked == 0) {
        return -1;
    }

    algoTime = themacops->cpu.diff_us(algoStartTime);

    if ((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT0, regVco2)) != 0) {
        return retval;
    }

    if ((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT1,algoTime)) != 0) {
        return retval;
    }

    if ((retval = themacops->hostif.loc_wr_reg(HST_RFTC_PLL_LAST_LOCK_FREQ, freqkHz)) != 0) {
        return retval;
    }

    return retval;
}

int rftc_unlock_frequency(struct macops* themacops)
{
    return 0;
}


int rftc_is_set_freq_active(struct macops *themacops, unsigned int *result_p)
{
    int retval = 0;
    unsigned int pllDivMult = 0;
    unsigned int pllDacCtl = 0;

    /* Read the HST_SET_FREQUENCY_PLLDIVMULT and HST_SET_FREQUENCY_PLLDACCTL
     * registers. If they are zero, then this means that the command has not executed yet.
     */

    retval |= themacops->hostif.loc_rd_reg(HST_TEST_FREQUENCY_PLLDIVMULT, &pllDivMult);
    retval |= themacops->hostif.loc_rd_reg(HST_TEST_FREQUENCY_PLLDACCTL,  &pllDacCtl);

    if (0 != pllDivMult && 0 != pllDacCtl)
    {
        /* SET_FREQUENCY has been executed. */
        *result_p = 1;
    }
    else
    {
        /* SET_FREQUENCY has not been executed yet. */
        *result_p = 0;
    }

    return (retval);
}

static int collect_lockchanvregs(struct macops *themacops,LockChanRegs_t *pLockchanregs) {
    int retval = 0;
    unsigned int freqKHz;
    unsigned int setFreqActiveCheck = 0;

    /* Write the "NextFreqChan" to the selector so that the correct banked PLLDIVMULT reg
     * becomes available to us.
     */
    retval |= themacops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, themacops->rftc.pll.NextFreqChan);

    /* Update the HST_RFTC_FRQCHINDEX register to indicate which channel is currently
     * in use.
     */
    retval |= themacops->hostif.loc_wr_reg(HST_RFTC_FRQCHINDEX, themacops->rftc.pll.NextFreqChan);

    retval |= themacops->hostif.loc_rd_reg(HST_RFTC_FRQCH_CFG, &pLockchanregs->frqChanCfg);

    /* Determine whether to use the Default or Test frequencies.
     * This will determine which set of MAC registers to look at.
     */
    retval |= rftc_is_set_freq_active(themacops, &setFreqActiveCheck);

    if ( setFreqActiveCheck )
    {
        /* The test frequency should have already been configured using the MAC command CMD_SET_FREQUENCY */
        retval |= themacops->hostif.loc_rd_reg(HST_TEST_FREQUENCY_PLLDIVMULT, &pLockchanregs->vreg_pllDivMultFactor);

        retval |= themacops->hostif.loc_rd_reg(HST_TEST_FREQUENCY_PLLDACCTL, &pLockchanregs->vreg_pllCDACCTL);
    }
    else
    {
        /* Else case - make sure to at least read from the default frequency config registers */
        retval |= themacops->hostif.loc_rd_reg(HST_RFTC_FRQCH_DESC_PLLDIVMULT, &pLockchanregs->vreg_pllDivMultFactor);

        retval |= themacops->hostif.loc_rd_reg(HST_RFTC_FRQCH_DESC_PLLDACCTL, &pLockchanregs->vreg_pllCDACCTL);
    }

    retval |= themacops->hostif.loc_rd_reg(HST_RFTC_PLLLOCKTIMEOUT, &pLockchanregs->vreg_pllLockTimeout);

    /* While we're here, split the packed values out into more useable chunks and otherwise massage regs */
    pLockchanregs->pllMultiplyFactor    = GET_LOWER_16BITS(pLockchanregs->vreg_pllDivMultFactor);
    pLockchanregs->pllDivideRatio       = GET_UPPER_16BITS(pLockchanregs->vreg_pllDivMultFactor);
    pLockchanregs->pllCDACBandMin       = GET_LOWER_16BITS(pLockchanregs->vreg_pllCDACCTL) & 0xFF;
    pLockchanregs->pllCDACBandLast      = (GET_LOWER_16BITS(pLockchanregs->vreg_pllCDACCTL)) >> 8;
    pLockchanregs->pllCDACBandMax       = GET_UPPER_16BITS(pLockchanregs->vreg_pllCDACCTL) & 0xFF;
    pLockchanregs->pllCDACMinGuardBand  = (GET_UPPER_16BITS(pLockchanregs->vreg_pllCDACCTL)) >> 8; // guard band in MHz

    // Compute the multipliers for the guard bands
    // The range of multipliers are computed as follows:
    // Freq(hz) = (24MHz / 4) * (multiplier/divider)
    // or
    // Freq(hz) = 6MHz * multiplier / divider
    // or
    // multiplier = Freq(hz) * divider / 6MHz.
    // if freq is expressed in Mhz (as the  pLockchanregs->pllCDACMinGuardBand field is)
    // then the multiplier can be calculated as:
    // multiplier = Freq(Mhz) * divider / 6.
    // And so, the frequencies of the guard bands are
    // lower_freq = Freq - guard_band
    // higher_freq = Freq + guard_band
    // and the corresponding multipliers are
    // lower_mult = lower_freq * (divider / 6)
    // higher_mult = higher_freq * (divider / 6)
    // For faster settling times, use R=24 as the divider value when checking the guardbands regardless of region.
    if (0 == pLockchanregs->pllDivideRatio)
    {
        macerrno = RFTC_ERR_INVALID_PLL_DIVIDER_VALUE;
        retval = -1;
        return(retval);
    }
    else
    {
        freqKHz = (12000 * pLockchanregs->pllMultiplyFactor) / pLockchanregs->pllDivideRatio;
        pLockchanregs->pllCDACLowGuardBandMult  = (freqKHz-pLockchanregs->pllCDACMinGuardBand*1000) * PLL_LOCK_GUARD_BAND_DIVIDER_VALUE / 6000;
        pLockchanregs->pllCDACHighGuardBandMult = (freqKHz+pLockchanregs->pllCDACMinGuardBand*1000) * PLL_LOCK_GUARD_BAND_DIVIDER_VALUE / 6000;
    }

    /* This virtual reg is in usec, but we need it in nsec */
    pLockchanregs->pllLockTimeout_ns    = pLockchanregs->vreg_pllLockTimeout * 1000;

    return(retval);
}

int rftc_waitforplllock1(struct macops* themacops,LockChanRegs_t *pLc_vregs,int *pLocked) {
    int done=0;
    int retval;
    unsigned int startTickCnt;
    FM13RD_VCO_CTL2_t rfidReg_FM13RD_VCO_CTL2 = { 0 };

#define REG_ADDR_TILDEN_LOCK_DET TILDEN_LOCK_DET_VAL

    *pLocked = 0;

    if ((retval = themacops->cpu.get_lltimer(&startTickCnt)) != 0) {
        return(retval); /* return without modifying macerrno */
    }

    /* Wait for 100 us before checking LOCK_DET */
    themacops->cpu.delay_us(PLL_LOCK_READ_WAIT_TIME_US);

#if RFTC_DBGPLLLOCK
    themacops->dbg.pr_ser("rftc_lockfreqchan(): Waiting for PLL to lock\r\n");
#endif
    while(!done) {
        if((retval = themacops->FM13RDif.rd_reg(FM13RD_REG_VCO_CTL2, &rfidReg_FM13RD_VCO_CTL2.raw)) != 0) {
            return retval;
        }
        /* Determine whether PLL lock was achieved */
        if (rfidReg_FM13RD_VCO_CTL2.fld.lock_detect) {
            *pLocked = 1;
            done = 1;
        } else {
            /* we're not locked yet - determine whether we've exceeded the timeout */
            /* if timeout has expired, this CDAC band is no good - we're done with it */
            /* Note that this does NOT constitute an error condition */

            if (1000*themacops->cpu.diff_us(startTickCnt) > pLc_vregs->pllLockTimeout_ns) {
#if RFTC_DBGPLLLOCK
                themacops->dbg.pr_ser("rftc_lockfreqchan(): PLL timed out waiting to lock\r\n");
#endif
                done=1;
                *pLocked = 0;
            }
        }
    }
    return(0);
}

/******************************************************************************
 * NAME:    rftc_SetPll_Divider_and Multiplier
 * DESC:    Programs the PLL Divider and multiplier
 *******************************************************************************/
int rftc_SetPll_Divider_Multiplier(struct macops* themacops,unsigned int nDiv,unsigned int nMult) {
    int retval = 0;

    FM13RD_ANA_PLL_CTRL1_t rfidReg_FM13RD_ANA_PLL_CTRL1 = { 0 };
    FM13RD_ANA_PLL_CTRL2_t rfidReg_FM13RD_ANA_PLL_CTRL2 = { 0 };

    rfidReg_FM13RD_ANA_PLL_CTRL1.fld.pll_n_bit16 = (nMult >> 16) & 0x0001;
    rfidReg_FM13RD_ANA_PLL_CTRL1.fld.pll_r = nDiv;
    rfidReg_FM13RD_ANA_PLL_CTRL2.fld.pll_n_bits15_0 = nMult & 0xFFFF;

    if((hw_ver_flag&0x1000) == 0x1000)
    {
        rfidReg_FM13RD_ANA_PLL_CTRL1.raw = rfidReg_FM13RD_ANA_PLL_CTRL1.raw/2;
    }
    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_LO_FREQ1, rfidReg_FM13RD_ANA_PLL_CTRL1.raw)) != 0) {
        return retval;
    }

    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_LO_FREQ2, rfidReg_FM13RD_ANA_PLL_CTRL2.raw)) != 0) {
        return retval;
    }

    return retval;
}

int rftc_lockfreqchan(struct macops* themacops,int pllmultoff)
{
    int retval = 0;
    static int lastNextFreqChan = -1;
    int locked;
    unsigned int algoTime;

    LockChanRegs_t lc_vregs;
    unsigned int algoStartTime;

    unsigned int freqKHz;
    unsigned int tmpregval = 0;
    unsigned int setFreqActiveCheck = 0;

    PLLLockStat0Value_t    pllLockStat0Val = { 0 };
    StateLockFreqChannel_e currState = STATE_INITIALIZE;

    unsigned int freqRegion = REGION_CHINA_920;
#if RFTC_DBGPLLLOCK
    themacops->dbg.pr_ser("rftc_lockfreqchan(): Next Channel To Lock %d\r\n", themacops->rftc.pll.NextFreqChan);
#endif

    if ((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT1,0)) != 0) {
        /* return error without modifying macerrno */
        return(retval);
    }

    /* Determine if the test frequencies are enabled */
    retval |= rftc_is_set_freq_active(themacops, &setFreqActiveCheck);

    /* Collect the relevant MAC Vregs from the host interface. Put them
     * all in a structure to keep them tidy.
     */
    if ((retval = collect_lockchanvregs(themacops,&lc_vregs)) != 0) {
        return(retval);
    }
    /* now update based on pll mult offset arg.
       Note a negative value is valid!
       Added for 1.3 and new ETSI LBT side channel scanning */
    lc_vregs.pllMultiplyFactor += pllmultoff;

    if ((retval = themacops->cpu.get_lltimer(&algoStartTime)) != 0) {
        return(retval); /* return without modifying macerrno */
    }

    /* pll enable */
    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_PLL_EN, 0x1FF)) != 0) {
        return retval;
    }
    /************************
     * Set frequency
     ************************/
    /* Set up the register copies for FM13RD before writing to the chip */
    if (0 == lc_vregs.pllDivideRatio)
    {
        macerrno = RFTC_ERR_INVALID_PLL_DIVIDER_VALUE;
        retval = -1;
        return(retval);
    }
    else
    {
        freqKHz = (12000 * lc_vregs.pllMultiplyFactor) / lc_vregs.pllDivideRatio;
    }


    /* set the divider and multiplier */
    if ((retval = rftc_SetPll_Divider_Multiplier(themacops,lc_vregs.pllDivideRatio,lc_vregs.pllMultiplyFactor)) != 0) {
        return(retval);
    }

    if((retval = themacops->hostif.loc_rd_reg(HST_REGULATORY_REGION, &freqRegion)) != 0)
    {
        return retval;
    }
    //if(0 == setFreqActiveCheck)
    {
        if(freqKHz <= 778000)//band_111
        {
            if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0xE030)) != 0) {
                return retval;
            }
        }
        else if(freqKHz > 778000 && freqKHz <=803000)//band_110
        {
            themacops->dbg.pr_ser("freqKHz = %d\r\n",freqKHz);
            if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0xC030)) != 0) {
                return retval;
            }
        }
        else if(freqKHz > 803000 && freqKHz <= 839000)//band_101
        {
            themacops->dbg.pr_ser("freqKHz = %d\r\n",freqKHz);
            if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0xA030)) != 0) {
                return retval;
            }
        }
        else if(freqKHz > 839000 && freqKHz <= 868000)//band_100
        {
            themacops->dbg.pr_ser("freqKHz = %d\r\n",freqKHz);
            if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x8030)) != 0) {
                return retval;
            }
        }
        else if(freqKHz > 868000 && freqKHz <= 892000)//band_011
        {
            themacops->dbg.pr_ser("freqKHz = %d\r\n",freqKHz);
            if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x6030)) != 0) {
                return retval;
            }
        }
        else if(freqKHz > 892000 && freqKHz <= 935000)//band_010
        {
            themacops->dbg.pr_ser("freqKHz = %d\r\n",freqKHz);
            if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x4030)) != 0) {
                return retval;
            }
        }
        else if(freqKHz > 935000 && freqKHz <= 992000)//band_001
        {
            themacops->dbg.pr_ser("freqKHz = %d\r\n",freqKHz);
            if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x2030)) != 0) {
                return retval;
            }
        }
        else if(freqKHz > 992000)//band_000
        {
            themacops->dbg.pr_ser("freqKHz = %d\r\n",freqKHz);
            if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL1, 0x0030)) != 0) {
                return retval;
            }
        }
        if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_VCO_CTL2, 0x1008)) != 0) {
            return retval;
        }
    }

#if RFTC_DBGPLLLOCK
    themacops->dbg.pr_ser("freqKHz NextFreqChan %d %d\r\n",freqKHz, themacops->rftc.pll.NextFreqChan);
#endif

    /* If PLL is already locked to the desired frequency, then skip the algorithm.
         * However, do not skip algorithm if test frequency is active.
         */
    if ((retval = themacops->hostif.loc_rd_reg(HST_RFTC_PLL_LAST_LOCK_FREQ,&tmpregval)) != 0) {
        /* return error without modifying macerrno */
        return(retval);
    }

    if ( (freqKHz == tmpregval) && (0 == setFreqActiveCheck) && (lastNextFreqChan == themacops->rftc.pll.NextFreqChan) )
    {
#if RFTC_DBGPLLLOCK
        themacops->dbg.pr_ser("rftc_lockfreqchan(): PLL already locked to desired frequency!\r\n");
#endif

        /* Algorithm is done */
        currState = STATE_DONE;

        /* Although we are on the same frequency, need to relock PLL since the
         * registers could have been overwritten (such as after a profile update).
         */
        /* Wait for the lock */
        locked = 0;
        if ((retval = rftc_waitforplllock1(themacops,&lc_vregs,&locked)) != 0) {
            return(retval);
        }
    }

    if( currState != STATE_DONE )
    {
#if RFTC_DBGPLLLOCK
        themacops->dbg.pr_ser("rftc_lockfreqchan(): Run PLL Locking state machine\r\n");
#endif

        locked = 0;
        if ((retval = rftc_waitforplllock1(themacops,&lc_vregs,&locked)) != 0) {
            return(retval);
        }
    }
    if(locked==0)
    {
        pllLockStat0Val.fld.rfu = 0;
    }
    else
    {
        pllLockStat0Val.fld.rfu = 1;
    }
    /* Record end time of algorithm */
    algoTime = themacops->cpu.diff_us(algoStartTime);

    if ((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT0,pllLockStat0Val.raw)) != 0) {
        /* return error without modifying macerrno */
        return(retval);
    }
    if ((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_FRQCH_DESC_PLLLOCKSTAT1,algoTime)) != 0) {
        /* return error without modifying macerrno */
        return(retval);
    }

    if ((retval = themacops->hostif.loc_wr_reg(HST_RFTC_PLL_LAST_LOCK_FREQ,freqKHz)) != 0) {
        /* return error without modifying macerrno */
        return(retval);
    }

    // Update lastNextFreqChan after succesfully locking to channel
    lastNextFreqChan = themacops->rftc.pll.NextFreqChan;
    (void)lastNextFreqChan;
#if RFTC_DBGPLLLOCK_ENABLE_DEBUG_PACKETS
    SendDebugPacket(themacops,DEBUG_ID_GENERIC_1);
#endif

    return retval;
}

void rftc_set_externalpabias(float v)
{
    if (v > 2) v = 2;
    DAC0->CTRL = 0;  // disable dac
    DAC0->CFG = DAC_CFG_VSEL | DAC_CFG_HPEN;
    DAC0->WORK = 0;
    DAC0->TRIG = 0xE; // software trig
    DAC0->DPTR = 0; // use data0
    DAC0->CTRL = 1;  // enable dac

    DAC0->DATA[0] = (uint16_t) (v / 3.3 * 4096);
    DAC0->SWTRIG = 1 << DAC_SWTRIG_CTRL_Pos;
}

/*******************************************************************************
 * NAME:    set_GrossGains()
 * DESC:    Sets the gross gain settings in fm13rd
 * RETURNS: 0 on success
 *          -1 on failure, with macerrno set as appropriate
 ******************************************************************************/
int set_GrossGains(struct macops *themacops,
                   unsigned short pa_ctrl_1,
                   unsigned short pa_ctrl_2,
                   unsigned short mixerPwr,
                   unsigned short txlpf_ctl) {
    int retval = 0;
    retval |= themacops->FM13RDif.wr_reg(0xc50, pa_ctrl_1);
    retval |= themacops->FM13RDif.wr_reg(0xc51, pa_ctrl_2);
    retval |= themacops->FM13RDif.wr_reg(0xc54, mixerPwr);
    retval |= themacops->FM13RDif.wr_reg(0xc58, txlpf_ctl);

    return(retval);
}

/*******************************************************************************
 * NAME:    get_TargetPowerDBm()
 * DESC:    Retrieves the target output power in dBm
 * RETURNS: 0 on success
 *          -1 on failure, with macerrno set as appropriate
 ******************************************************************************/
int get_TargetPowerDBm(struct macops *themacops,float *pTargetPowerDBm,unsigned int cwon_flag) {

    int retval = 0;
    unsigned int cal_pa_pwr_gear_offset = 0;
    unsigned int curr_cmd;
    /* Get the desired power setting from the host */
    if ( cwon_flag & RFTC_CWON_FLAG_USE_TEST_RFPOWER )
    {
        retval |= themacops->hostif.loc_rd_reg(HST_TEST_RFPOWER, (unsigned int *)&targetPowerTenthDbm);

    }
    else
    {
        retval |= themacops->hostif.loc_rd_reg(HST_ANT_DESC_RFPOWER, (unsigned int *)&targetPowerTenthDbm);
        retval |= themacops->hostif.loc_rd_reg(HST_CMD,&curr_cmd);

        if(curr_cmd == CMD_18K6CINV || curr_cmd == CMD_18K6CREAD )
        {
            targetPowerTenthDbm = targetPowerTenthDbm&0x0000FFFF;
        }
#ifdef SUPPORT_29K	
				else if(curr_cmd == CMD_29KINV || curr_cmd == CMD_29KREAD )
				{
				    targetPowerTenthDbm = targetPowerTenthDbm&0x0000FFFF;
				}
#endif
				
        else
        {
            if( (targetPowerTenthDbm>>16) == 0)
            {
                targetPowerTenthDbm = targetPowerTenthDbm&0x0000FFFF;
            }
            else
            {
                targetPowerTenthDbm = targetPowerTenthDbm>>16;
            }
        }
        themacops->dbg.pr_ser("curr_cmd = %d targetPowerTenthDbm = %d\r\n",curr_cmd,targetPowerTenthDbm);
    }


    if(oem_hwoptions0.format0.fwd_rfpwr_det_option!=2)
    {
        retval |= themacops->oemcfg.local_read(OEMCFGADDR_CAL_PA_GEAR_OFFSET,&cal_pa_pwr_gear_offset);
        pa_pwr_offset = (int)cal_pa_pwr_gear_offset;
        themacops->dbg.pr_ser("pa_pwr_offset = %d\r\n",pa_pwr_offset);

        switch(hw_ver_flag&0xFFF)
        {
        default:
            for(int i = 0; i < 94; i++)
            {
                if(((targetPowerTenthDbm + pa_pwr_offset)/5) <= i )
                {
                    if ((retval = set_GrossGains(themacops,gross_gain_table[i].pa_ctrl_1,gross_gain_table[i].pa_ctrl_2,
                                                 gross_gain_table[i].txmix_pwr, gross_gain_table[i].txlpf_ctl)) != 0) {
                        return(retval);
                    }
                    break;
                }
            }
            break;
        }
    }
    else
    {
        if(power_dbm_table[targetPowerTenthDbm/10].pa_ctrl_1 != 0xFFFF)
        {
            if ((retval = set_GrossGains(themacops,power_dbm_table[targetPowerTenthDbm/10].pa_ctrl_1,
                                         power_dbm_table[targetPowerTenthDbm/10].pa_ctrl_2,power_dbm_table[targetPowerTenthDbm/10].txmix_pwr,
                                         power_dbm_table[targetPowerTenthDbm/10].txlpf_ctl)) != 0) {
                return(retval);
            }
            return(retval);
        }
    }

    /* Target power is in 0.1dBm units when it is read from the MAC VReg.
     * Convert it to dBm for use in power-control routines.
     */
    *pTargetPowerDBm = ((float)targetPowerTenthDbm) / 10.0;

    return(retval);
}


/******************************************************************************
 * NAME:    rftc_initializeGrossGains
 * DESC:    This function reads in the gross-gain calibration data from the
 *          MAC vregs, reads in the target power, and uses that information
 *          to set the gross-gains appropriately.
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 * WARNING: The CW should be OFF before calling this function!!
 ******************************************************************************/
int rftc_initializeGrossGains(struct macops* macops, unsigned int cwon_flag) {
    int retval;
    float targetOutputPowerDbm;
    unsigned short paPwr;
    unsigned short mixerPwr;
    unsigned short paMidMatch;
    unsigned short txlpf_ctl;
    if ((retval = get_TargetPowerDBm(macops,&targetOutputPowerDbm,cwon_flag)) != 0) {
        return(retval);
    }
    if ((retval = set_GrossGains(macops,paPwr,mixerPwr,paMidMatch, txlpf_ctl)) != 0) {
        return(retval);
    }
    return(0);
}

void SetSIR(struct macops* themacops,u16 scaling)
{
    uint8_t capI, capQ, biasI, biasQ;
    uint16_t capMO, biasMO;


    biasI = scaling & 0xF;
    biasQ = (scaling>>8) & 0xF;
    if(scaling & 0x10)   {
        capI = biasI<<4;
    }
    else                 {
        capI = biasI;
    }
    if(scaling & 0x1000) {
        capQ = biasQ << 4;
    }
    else                 {
        capQ = biasQ;
    }

    capMO = capQ<<8|capI;
    biasMO = biasI<<4|biasQ;
    biasMO |= 0x300;
    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_CAP_MO, capMO);
    themacops->FM13RDif.wr_reg(FM13RD_REG_SIR_BIAS_MO, biasMO);
}

int rftc_set_power(struct macops* themacops)
{
    int retval;
    int i;
    int16_t val;
    float nval;

    // 0d50-0d75  0d80-0da5
    for(i = 0x0d50; i <= 0x0D75; i++)
    {
        themacops->FM13RDif.rd_reg(i, (uint16_t*)&val);
        nval = val/1.125;
        val  = nval;
        themacops->FM13RDif.wr_reg(i, val);
    }

    for(i = 0x0d80; i <= 0x0DA5; i++)
    {
        themacops->FM13RDif.rd_reg(i, (uint16_t*)&val);
        nval = val/1.125;
        val  = nval;
        themacops->FM13RDif.wr_reg(i, val);
    }

    themacops->FM13RDif.rd_reg(FM13RD_REG_RAMP_LEN, (uint16_t*)&val);
    nval = val/1.125;
    val  = (int16_t)nval;
    themacops->FM13RDif.wr_reg(FM13RD_REG_RAMP_LEN, val);
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_FIR_OFFSET, val*30);

    return retval;
}

/******************************************************************************
 * NAME:    rftc_adjust_rf_power
 * DESC:    This function adjusts the amplitude of the RF carrier wave. It is
 *          used for adjustments to the output power AFTER CW has already ramped.
 *          This function relies on the current gross-gain settings, and makes
 *          alterations to the power-scaler setting to bring the output power
 *          back to the target power.
 *          This function WILL NOT:
 *              modify gross gain settings
 *              enable transmitter
 *              update power-control statistics MAC registers
 *
 * USES:    Uses the following MAC virtual registers:
 *
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_ramp_rf_power(struct macops* themacops,
                       unsigned int minHoldTime,
                       unsigned int *pTimeStampAt90Percent,
                       unsigned int cwon_flag) {
    int retval;
    int forwardPAPower;
    unsigned int adcVal;
    unsigned int R_adcVal;
    int rfRevPowerLevel;
    unsigned int pa_pwr_gear;
    static uint32_t startTickCnt = 0;

    if (themacops->rftc.sens.ReadPAPower(&forwardPAPower,&adcVal,RFTC_RDPAPWR_FLAG_HPREAD) != 0) {
        themacops->dbg.pr_ser("ReadPAPower() returned error! macerrno=0x%X\r\n",macerrno);
    }
    themacops->dbg.pr_ser("forwardPAPower = %d;adcVal = %d\r\n",forwardPAPower,adcVal);
    //themacops->dbg.pr_ser("Vol: %d\r\n",adcVal*3300/4095);
    themacops->cpu.get_lltimer(&startTickCnt);
    pa_pwr_gear = (targetPowerTenthDbm + pa_pwr_offset)/5;
    if (cwon_flag & RFTC_CWON_FLAG_SAVE_POWER_CAL)
    {
        themacops->dbg.pr_ser("power calibration*****\r\n");
    }
    while( (forwardPAPower > targetPowerTenthDbm) && (themacops->cpu.diff_ms(startTickCnt) < 50))
    {
        pa_pwr_gear--;
        if ((retval = set_GrossGains(themacops,gross_gain_table[pa_pwr_gear].pa_ctrl_1,gross_gain_table[pa_pwr_gear].pa_ctrl_2,
                                     gross_gain_table[pa_pwr_gear].txmix_pwr, gross_gain_table[pa_pwr_gear].txlpf_ctl)) != 0) {
            return(retval);
        }
        themacops->dbg.pr_ser("pa_pwr_gear = %d\r\n",pa_pwr_gear);
        /********************************/
        //rftc_set_power(themacops);
        if (themacops->rftc.sens.ReadPAPower(&forwardPAPower,&adcVal,RFTC_RDPAPWR_FLAG_HPREAD) != 0) {
            themacops->dbg.pr_ser("ReadPAPower() returned error! macerrno=0x%X\r\n",macerrno);
        }

        if ((retval = themacops->rftc.sens.ReadRevRfPower(&rfRevPowerLevel,&R_adcVal)) != 0) {
            /* return without corrupting macerrno */
            return(retval);
        }
        themacops->dbg.pr_ser("forwardPAPower = %d;adcVal = %d\r\n",forwardPAPower,adcVal);
    }

    while( (forwardPAPower < targetPowerTenthDbm) && (themacops->cpu.diff_ms(startTickCnt) < 50))
    {
        pa_pwr_gear++;
        if(pa_pwr_gear>=84)
        {
            pa_pwr_gear = 84;
        }
        if ((retval = set_GrossGains(themacops,gross_gain_table[pa_pwr_gear].pa_ctrl_1,gross_gain_table[pa_pwr_gear].pa_ctrl_2,
                                     gross_gain_table[pa_pwr_gear].txmix_pwr, gross_gain_table[pa_pwr_gear].txlpf_ctl)) != 0) {
            return(retval);
        }
        themacops->dbg.pr_ser("pa_pwr_gear = %d\r\n",pa_pwr_gear);
        //rftc_set_power(themacops);
        if (themacops->rftc.sens.ReadPAPower(&forwardPAPower,&adcVal,RFTC_RDPAPWR_FLAG_HPREAD) != 0) {
            themacops->dbg.pr_ser("ReadPAPower() returned error! macerrno=0x%X\r\n",macerrno);
        }
        if ((retval = themacops->rftc.sens.ReadRevRfPower(&rfRevPowerLevel,&R_adcVal)) != 0) {
            /* return without corrupting macerrno */
            return(retval);
        }
        themacops->dbg.pr_ser("forwardPAPower = %d;F_adcVal = %d\r\n",forwardPAPower,adcVal);

    }
    if (cwon_flag & RFTC_CWON_FLAG_SAVE_POWER_CAL)
    {
        themacops->oemcfg.local_write(OEMCFGADDR_CAL_PA_PWR_0+3*(targetPowerTenthDbm/10)+0,gross_gain_table[pa_pwr_gear].pa_ctrl_1);
        themacops->oemcfg.local_write(OEMCFGADDR_CAL_PA_PWR_0+3*(targetPowerTenthDbm/10)+1,gross_gain_table[pa_pwr_gear].pa_ctrl_2);
        themacops->oemcfg.local_write(OEMCFGADDR_CAL_PA_PWR_0+3*(targetPowerTenthDbm/10)+2,gross_gain_table[pa_pwr_gear].txmix_pwr);
        power_dbm_table[targetPowerTenthDbm/10].pa_ctrl_1 = gross_gain_table[pa_pwr_gear].pa_ctrl_1;
        power_dbm_table[targetPowerTenthDbm/10].pa_ctrl_2 = gross_gain_table[pa_pwr_gear].pa_ctrl_2;
        power_dbm_table[targetPowerTenthDbm/10].txmix_pwr = gross_gain_table[pa_pwr_gear].txmix_pwr;
    }

    return(retval);
}
/******************************************************************************
 * NAME:    rftc_slam_rf_power_to_given_settings
 * DESC:    This function sets the amplitude of the RF carrier wave in an
 *          open-loop fashion. The amplitude is not fixed, but rather can be
 *          configured through MAC register 0xB15 (HST_RFTC_OPENLOOPPWRCTRL).
 *
 * USES:    Uses the following MAC virtual registers:
 *              0xB15 : HST_RFTC_OPENLOOPPWRCTRL.
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 * WARNING: This function does not populate the statistics registers
 * WARNING: This function does NOT perform validation on the settings!!!!
 ******************************************************************************/
int rftc_slam_rf_power_to_given_settings(  struct macops* themacops,
        unsigned int minHoldTime,
        unsigned int *pTimeStampAt90Percent,
        unsigned int cwon_flag) {
    int retval = 0;

    if(power_dbm_table[targetPowerTenthDbm/10].pa_ctrl_1 != 0xFFFF && power_dbm_table[targetPowerTenthDbm/10].pa_ctrl_2 != 0xFFFF && power_dbm_table[targetPowerTenthDbm/10].txmix_pwr != 0xFFFF )
    {
        if ((retval = set_GrossGains(themacops,power_dbm_table[targetPowerTenthDbm/10].pa_ctrl_1,
                                     power_dbm_table[targetPowerTenthDbm/10].pa_ctrl_2,power_dbm_table[targetPowerTenthDbm/10].txmix_pwr,
                                     power_dbm_table[targetPowerTenthDbm/10].txlpf_ctl)) != 0) {
            return(retval);
        }
        return(retval);
    }
    return(retval);
}

/******************************************************************************
 * NAME:    rftc_slam_power_off
 * DESC:    This function performs an immediate shutdown of the rf carrier.
 *          It makes sure to disable the transmitter before disabling the external PA
 *          to ensure that there is no power applied when the PA is off.
 *
 * USES:    Uses the following MAC virtual registers:
 *
 * RETURNS: 0 on success
 *          -1 on failure (macerrno set)
 ******************************************************************************/
int rftc_slam_power_off(struct macops* themacops) {

    int retval = 0;
    unsigned short regTxcfg;

    retval = themacops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
    if(retval != 0) return retval;

    /* disalbe tx rx */
    themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
    themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x8000);
    /* ramp down */
    regTxcfg |= 0x80;
    regTxcfg &= 0x4C5;//****
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg);
    themacops->cpu.delay_us(500);
    regTxcfg &= 0x478;
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg);

    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_EN, 0);//0x0FD8
    themacops->FM13RDif.wr_reg(FM13RD_REG_RX_EN, 0);//0x0737

    themacops->cpu.delay_us(50);

    // Now disable the external PA to prevent any damage to it.
    themacops->rftc.api.llcwops.DisableExternalPa(themacops);

    // Indicate that the carrier is now off.
    themacops->rftc.api.carrierWaveIsOn = 0;
    themacops->rftc.api.ExternalPaIsOn = 0;

    return(retval);
}

unsigned char* mergeArray(const unsigned char din1,const unsigned char din2){
	static unsigned char tmpArray[4] = {0};
	tmpArray[0] = din1;
	tmpArray[1] = din2;;
	return tmpArray;
}


int rftc_cw_on(struct macops* themacops, unsigned int flags)
{
    int retval = 0;
    unsigned short regTxcfg;
    unsigned short regtemp;

	//=====================LG=======================
	  uint8_t fdw_zgr_en=1;
	
		static unsigned char tx_helper_cmd;
		static unsigned char helper_id_cnt = 0;
		static unsigned short net_cnt = 1;	
	  unsigned char * paraBuf;
	//=====================LG=======================
	
    retval = themacops->FM13RDif.wr_reg(FM13RD_REG_TEMP_ALARM, 0x80C3);//en temp 70
    if(retval != 0) 
			return retval;

    retval = themacops->FM13RDif.rd_reg(FM13RD_REG_TEMP_ALARM, &regtemp);//en temp 70
    if(retval != 0) 
			return retval;

    if(regtemp&0x8000)
    {
#if RFTC_DBGCWON
        themacops->dbg.pr_ser("rftc_cw_on(): temp > 70 !!!!!!! regtemp= %x \r\n", regtemp);
#endif /* if RFTC_DBGCWON */
    }
    retval = themacops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
    if(retval != 0) 
			return retval;

//    if(themacops->rftc.api.ExternalPaIsOn == 0)
//    {
//        float pTargetPowerDBm;
//        /* Get the target power from the host */
//        if ((retval = get_TargetPowerDBm(themacops,
//                                         &pTargetPowerDBm,
//                                         flags)) != 0) {
//            /* return error without modifying macerrno */
//            return(retval);
//        }
//        /* step1: enable external PA */
//        //themacops->rftc.api.llcwops.EnableExternalPa(themacops);
//				
//				//themacops->cpu.delay_us(3000);//LG======
//        //themacops->rftc.api.ExternalPaIsOn = 1;
////        themacops->dbg.pr_ser("themacops->rftc.api.ExternalPaIsOn == 1\r\n");
//    }

    /* step1: lock the pll */
    if (flags & RFTC_CWON_FLAG_LOCKPLL) {
#if RFTC_DBGCWON
        themacops->dbg.pr_ser("rftc_cw_on(): locking PLL at target freq\r\n");
#endif /* if RFTC_DBGCWON */

        /**********************************************/
        /* Step 2: lock the PLL                       */
        if ((retval = rftc_lockfreqchan(themacops,0)) != 0) {
            //rftc_slam_power_off( themacops );
            /* return without modifying macerrno */
            return(retval);
        }
    }
#if RFTC_DBGCWON
    themacops->dbg.pr_ser("rftc_cw_on(): PLL locked successfully\r\n");
#endif /* if RFTC_DBGCWON */

    /* clear fifo */
    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x8044);//digit 载波
    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CHCFG2_RXFIF0, 0x8000);
    themacops->FM13RDif.wr_reg(FM13RD_REG_DP_CFG, 0x0044);
 
    /* step2: pre sir */
		//=========LG===========
   if(HW_Host_Parameter.is_sjc_fix)
		{
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_EN, 0x0FD8);
    themacops->rftc.api.sirops.PreRunAlgo(themacops);
		}
		//=========LG===========
		
    themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x8000);
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_EN, 0x7FD8); // field on, DSB:7fd8, ssb:7fdc

    themacops->cpu.delay_us(300);

    /*******此处检查模块功率,-20dbm pass，如果>-20dbm（调制深度浅）修改D32寄存器********/
//    if(flags & RFTC_CWON_FLAG_Depth_MODE)
//    {
//        return(retval);
//    }
    /* step4: ramp on */
    regTxcfg |= 0x645;
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg); // cwon
    regTxcfg |= 0x100;
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg); // rampup
		
    themacops->cpu.delay_us(100);
		
//    if(themacops->rftc.api.ExternalPaIsOn == 0)
//    {
//        if ((retval = themacops->rftc.api.llcwops.RampCW(themacops,1100,0,flags)) != 0)
//        {
//            //rftc_slam_power_off( themacops );
//            return(retval);
//        }
//    }
//======================LG============================		
		if( net_cnt>=180 )
		{
			net_cnt=0;
		}

		if( net_cnt<90 )
		{
			rx_channel_high_freq_flag = 1;
		}
		else
		{
			rx_channel_high_freq_flag = 0;
		}
		
		//rx_channel_high_freq_flag = 1;
		if( (net_cnt%10)==0 )
		 {
			//============组网 start===================
				uint8_t tmp[6];
			 	if(W5500_flag==0)	
				{					
//					if(MCU_tx_flag==1)
//					{
						tmp[0] = 0x11; /* reg. GPIO1_CONF (0x01) */
						tmp[1] = 0x0A; /* reg. GPIO1_CONF (0x01) */	
						S2LPSpiWriteRegisters(0x00, 2, tmp);//configure GPIO0 input
//					}
//					else
//					{
//						tmp[0] = 0x0A; /* reg. GPIO1_CONF (0x01) */
//						tmp[1] = 0x11; /* reg. GPIO1_CONF (0x01) */	
//						S2LPSpiWriteRegisters(0x00, 2, tmp);//configure GPIO0 input
//					}	
					
				}
				
				//LL_STIM_Reset( ST3 );//  __TIM_CC_VALUE_SET(TIM1, TIM_CHANNEL_2, 0);	
				if(HW_Host_Parameter.freq_sel == 0x81)
					tx_helper_cmd = 0x60 | antPWR[cur_helper_id_num]; //set helper tx power //0110
//				else if(HW_Host_Parameter.freq_sel == 0x82) 
//					tx_helper_cmd = 0x20 | antPWR[cur_helper_id_num]; //set helper tx power //0010
				else if(HW_Host_Parameter.freq_sel == 0x01) 
				{
					tx_helper_cmd = 0x40 | antPWR[cur_helper_id_num]; //set helper tx power //0100
				  rx_channel_high_freq_flag = 1;
		    }
				else if(HW_Host_Parameter.freq_sel == 0x02) 
					tx_helper_cmd = 0x00 | antPWR[cur_helper_id_num]; //set helper tx power //00
				
				antID_channel=(antID[cur_helper_id_num]<<1) | rx_channel_high_freq_flag;
			
				
				if(antID[cur_helper_id_num]==00)
					tx_helper_cmd = 0x20 | antPWR[cur_helper_id_num]; //set helper tx power //0010
				
			 	if(W5500_flag==0)	
	      {
					delay_time(30000);
				  networkFunction(tx_helper_cmd,Helper_ID[cur_helper_id_num],antID_channel);//与辅助基站组网
					delay_time(30000);
				  networkFunction(tx_helper_cmd,Helper_ID[cur_helper_id_num],antID_channel);//与辅助基站组网

				}
				else
				{
					paraBuf = mergeArray(Helper_ID[cur_helper_id_num],antID[cur_helper_id_num]);
					sendto(SOCK_UDPS,paraBuf,4,tx_helper_cmd);
					
					if(++helper_id_cnt==10){
						helper_id_cnt=0;
						if(++cur_helper_id_num>=re_helper_ID_num) cur_helper_id_num = 0;
						if(re_helper_ID_num > 1){//多个helper才切换
							paraBuf = mergeArray(0xFF,antID[cur_helper_id_num]);
							sendto(SOCK_UDPS,paraBuf,4,tx_helper_cmd);
							IINCHIP_WRITE( Sn_DIPR3(SOCK_UDPS), Helper_ID[cur_helper_id_num]);
						}
					}
	
					
				}
				upload_helper_id_num=cur_helper_id_num;
			
				cur_helper_id_num=cur_helper_id_num+1;
			
				if(cur_helper_id_num>=re_helper_ID_num)
				{
					cur_helper_id_num=0;
				}		
				
			 	if(W5500_flag==0)	
				{					
					if(MCU_tx_flag==1)
					{
						tmp[0] = 0x11; /* reg. GPIO1_CONF (0x01) */
						tmp[1] = 0x0A; /* reg. GPIO1_CONF (0x01) */	
						S2LPSpiWriteRegisters(0x00, 2, tmp);//configure GPIO0 input
					}
					else
					{
						tmp[0] = 0x0A; /* reg. GPIO1_CONF (0x01) */
						tmp[1] = 0x11; /* reg. GPIO1_CONF (0x01) */	
						S2LPSpiWriteRegisters(0x00, 2, tmp);//configure GPIO0 input
					}							
					
				}
				
				//switch
				if((net_cnt==0) | (net_cnt==90))
				{
					
						if(rx_channel_high_freq_flag==1)
					{
					// OPATH_920(OPATH_PORT->PDOR,  OPATH_PIN);		  //IPATH_923	; IPATH_921		
					// IPATH_923(IPATH_PORT->PDOR,  IPATH_PIN);		  //IPATH_923	; IPATH_921	
						
					tmp[0] = 0x44; /* reg. (0x05) */
					tmp[1] = 0x6C; /* reg. (0x06) */
					tmp[2] = 0x76; /* reg. (0x07) */	
					tmp[3] = 0x27; /* reg. (0x08) */ //freq:920.125MHz							
						
					}
					else if(rx_channel_high_freq_flag==0)
					{
				//	 OPATH_924(OPATH_PORT->PDOR,  OPATH_PIN);		  //IPATH_923	; IPATH_921		
					// IPATH_921(IPATH_PORT->PDOR,  IPATH_PIN);		  //IPATH_923	; IPATH_921
						
					tmp[0] = 0x44; /* reg. (0x05) */
					tmp[1] = 0x72; /* reg. (0x06) */
					tmp[2] = 0x4E; /* reg. (0x07) */	
					tmp[3] = 0xC4; /* reg. (0x08) */ //freq:924.875MHz							
					}
						
					
//					if(antID[cur_helper_id_num]==0)
//					  INTERNAL(SWIN_EX_PORT->PDOR, SWIN_EX_PIN);		//EXTERNAL	anttna; INTERNAL		
//					else
//						EXTERNAL(SWIN_EX_PORT->PDOR, SWIN_EX_PIN);		//EXTERNAL	anttna; INTERNAL		
//					
//					if(antID[cur_helper_id_num]==1)
//					{
//					 SET_BIT(RXSP4T_PORT->PDOR,   RXSP4T_PIN1);		//anttna	1\2\3\4     11=sma4;10=sma1;01=sma3;00=sma2
//					 CLEAR_BIT(RXSP4T_PORT->PDOR, RXSP4T_PIN2);		//anttna	1\2\3\4	
//					}
//					else if(antID[cur_helper_id_num]==2)
//					{
//					 CLEAR_BIT(RXSP4T_PORT->PDOR,   RXSP4T_PIN1);		//anttna	1\2\3\4     11=sma4;10=sma1;01=sma3;00=sma2
//					 CLEAR_BIT(RXSP4T_PORT->PDOR, RXSP4T_PIN2);		//anttna	1\2\3\4	
//					}
//					else if(antID[cur_helper_id_num]==3)
//					{
//					 CLEAR_BIT(RXSP4T_PORT->PDOR,   RXSP4T_PIN1);		//anttna	1\2\3\4     11=sma4;10=sma1;01=sma3;00=sma2
//					 SET_BIT(RXSP4T_PORT->PDOR, RXSP4T_PIN2);		//anttna	1\2\3\4	
//					}
//					else if(antID[cur_helper_id_num]==4)
//					{
//					 SET_BIT(RXSP4T_PORT->PDOR,   RXSP4T_PIN1);		//anttna	1\2\3\4     11=sma4;10=sma1;01=sma3;00=sma2
//					 SET_BIT(RXSP4T_PORT->PDOR, RXSP4T_PIN2);		//anttna	1\2\3\4	
//					}					
//						
					
					 tmp[4] = 0xB7; /* reg. (0x09) */
           tmp[5] = 0xB7; /* reg. (0x0A) */ 
          S2LPSpiWriteRegisters(0x05, 4, tmp);//
					
					
					S2_LP_SPI_command_sequence(COMMAND_SABORT); // set state sabort
					delay_time(1000);
					S2_LP_SPI_command_sequence(COMMAND_LOCKTX); // set state LOCK
					delay_time(1000);
					S2_LP_SPI_command_sequence(COMMAND_TX);//set state TX
					delay_time(1000);
					
					
				}				
				
			}
		 
			net_cnt=net_cnt+1;
	//============组网 end===================				
		
			delay_time_1nop(50000);  //44247=1ms
			
if(HW_Host_Parameter.is_sjc_fix)
{

	//================LG========================
		themacops->cpu.delay_us(100);
		
	//====================添加跳频命令======================//	
	CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_4);
	SET_BIT(GPIOA->PDOR, FDW_MCU_PA14_to_MCU);
	//delay_time(14000);
	
	/***************************接收从单片机的增益数据*****************************/
	CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_4);

	/*设置PF4为输入端口*/
	LL_GPIO_SetPinPull(GPIOF, LL_GPIO_PIN_4, LL_GPIO_PULL_DOWN);
	LL_GPIO_SetPinDir(GPIOF, LL_GPIO_PIN_4, LL_GPIO_DIRECTION_IN);

	uint32_t dataCountTime = 0, loopCount = 0;
	uint8_t  totalDecre    = 0;

	for(uint16_t i = 0; i < 30000; i++){
		if ((GPIOF->PDIR & LL_GPIO_PIN_4) != 0)
			dataCountTime = dataCountTime + 1 ;
		else 
			dataCountTime = 0 ;
		
    if (dataCountTime > 3)//
		{
			break;	
		}			
	
		delay_time(1);
	}

	LL_GPIO_SetPinDir(GPIOF, LL_GPIO_PIN_4, LL_GPIO_DIRECTION_OUT);//	/*设置PF4为output/
	CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_4);

	CLEAR_BIT(GPIOA->PDOR, FDW_MCU_PA14_to_MCU);	
	
	 //	CLEAR_BIT(GPIOE->PDOR, LL_GPIO_PIN_1);//CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_3); ======LG===========
		//SET_BIT(GPIOE->PDOR, LL_GPIO_PIN_1);//CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_3); ======LG===========

 //if(HW_Host_Parameter.is_sjc_fix)
	 

	//CLEAR_BIT(GPIOE->PDOR, LL_GPIO_PIN_1);//CLEAR_BIT(GPIOF->PDOR, LL_GPIO_PIN_3); ======LG===========
	
	themacops->cpu.delay_us(300);
}

//======================LG============================

		themacops->cpu.delay_us(100);

    /* Write the achieved power to the MAC VReg. */
    if ((retval = themacops->hostif.loc_wr_reg(MAC_RFTC_PAPWRLEV, targetPowerTenthDbm)) != 0) {
        /* return error without modifying macerrno */
        return(retval);
    }

//    if (!(flags & RFTC_CWON_FLAG_SKIPRFPWRCHK))  //=======LG======20241025==
//    {
//        if ((retval = themacops->rftc.sens.AntCheck()) != 0)
//        {
//            rftc_slam_power_off( themacops );
//            macerrno = RFTC_ERR_REVPWRLEVTOOHIGH;
//            return(-1);
//        }
//    }
		
		
		//=========LG===========
   if(HW_Host_Parameter.is_sjc_fix)
		{
        /* step5: run sir algo */
        if ((retval = themacops->rftc.api.sirops.RunFullAlgo(themacops)) != 0) {
            return retval;
        }

        /* step6: post sir */
        retval = themacops->rftc.api.sirops.PostRunAlgo(themacops);
    }

   // themacops->rftc.api.ExternalPaIsOn = 1; //=======LG==========
    themacops->rftc.api.carrierWaveIsOn = 1;

    themacops->FM13RDif.wr_reg(FM13RD_REG_RX_EN, 0x0737);//0x0737	***

		//=================LG=============
		if(0)
		{
    if (!(flags & RFTC_CWON_FLAG_SKIPRFPWRCHK)) {
#if RFTC_DBGCWON
        themacops->dbg.pr_ser("rftc_cw_on(): Checking reverse power\r\n");
#endif

        /********************************************************/
        /* Step 5: Check the reverse RF power against threshold */
        if ((retval = themacops->rftc.sens.CheckRevRfPowerAgainstThreshold()) != 0)
        {
            rftc_slam_power_off( themacops );
            return(retval);
        }

#if RFTC_DBGCWON
        themacops->dbg.pr_ser("rftc_cw_on(): Reverse power checked passed\r\n");
#endif
    }
	}
		
	if(1)
	{
    /***解决开场第一次指令偶发异常*****/
    uint16_t tx_fir_reg[38];
    for(uint8_t i = 0; i<38; i++)
    {
        themacops->FM13RDif.rd_reg(0x0D50+i, tx_fir_reg+i);
        themacops->FM13RDif.wr_reg(0x0D50+i, 0);
    }

    unsigned char firCmd[3];
    themacops->rftc.rfcomm.TxPreamble();
    themacops->rftc.rfcomm.TxBuffer(2, firCmd, 0);
    for(uint8_t i = 0; i<38; i++)
    {
        themacops->FM13RDif.wr_reg(0x0D50+i, tx_fir_reg[i]);
    }
    /****************************************/
	}
    return retval;
}

int rftc_cw_off(struct macops* themacops)
{
    int retval = 0;
    unsigned short regTxcfg;
    unsigned short regtemp;
    unsigned int selectTime;
    uint32_t profile_protocol;

    if(protsched_state.state == PROTSCHED_STATE_EXIT)
    {
        themacops->hostif.loc_rd_reg(MAC_RFTC_PROF_PROTOCOL, &profile_protocol);
        if(profile_protocol == PROFILE_PROT_6C)
        {
            if (xmitSelectCmd_S2_inventoriedA(themacops, &selectTime))
            {
                return -1;
            }
        }
    }
#if RFTC_DBGCWON
    themacops->dbg.pr_ser("rftc_cw_off:\r\n");
#endif /* if RFTC_DBGCWON */
    retval = themacops->FM13RDif.wr_reg(FM13RD_REG_TEMP_ALARM, 0x80C3);//en temp 70
    if(retval != 0) return retval;

    retval = themacops->FM13RDif.rd_reg(FM13RD_REG_TEMP_ALARM, &regtemp);//en temp 70
    if(retval != 0) return retval;
    if(regtemp&0x8000)
    {
#if RFTC_DBGCWON
        themacops->dbg.pr_ser("rftc_cw_off(): temp > 70 !!!!!!! regtemp= %x \r\n", regtemp);
#endif /* if RFTC_DBGCWON */

    }

    retval = themacops->FM13RDif.rd_reg(FM13RD_REG_TX_CFG, &regTxcfg);
    if(retval != 0) return retval;

    /* disalbe tx rx */
    themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x0);
    themacops->FM13RDif.wr_reg(FM13RD_REG_DF_CTL, 0x8000);
    /* ramp down */
    regTxcfg |= 0x80;
    regTxcfg &= 0x4C5;//****
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg);
    themacops->cpu.delay_us(500);
    regTxcfg &= 0x478;
    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_CFG, regTxcfg);

    themacops->FM13RDif.wr_reg(FM13RD_REG_TX_EN, 0);//0x0FD8
    themacops->FM13RDif.wr_reg(FM13RD_REG_RX_EN, 0);//0x0737

    themacops->cpu.delay_us(50);

    /* disable external pa */
    if(protsched_state.state == PROTSCHED_STATE_EXIT || protsched_state.state == PROTSCHED_STATE_IDLE)
    {
        themacops->rftc.api.llcwops.DisableExternalPa(themacops);
        //themacops->cpu.delay_us(3000);
        themacops->rftc.api.ExternalPaIsOn = 0;
        themacops->rftc.api.SelectIsOn = 0;
        STIM4_Int_Init(1000);
        themacops->dbg.pr_ser("themacops->rftc.api.ExternalPaIsOn == 0\r\n");
        themacops->dbg.pr_ser("disable external pa:\r\n");
    }

    /* pll disable */
    if((retval = themacops->FM13RDif.wr_reg(FM13RD_REG_PLL_EN, 0x0)) != 0) {
        return retval;
    }
    themacops->rftc.api.carrierWaveIsOn = 0;
    return retval;
}

int rftc_set_antenna(struct macops* themacops, unsigned int port, unsigned int flags)
{
    int retval = 0;

    /* Get Test Antenna is TEST flag is set */
    if ( (flags & RFTC_SET_ANTENNA_TEST) == RFTC_SET_ANTENNA_TEST )
    {
        retval = themacops->hostif.loc_rd_reg(HST_TEST_ANTENNA, &port);
        if ( retval != 0 )
        {
            retval = -1;
            goto done_exit;
        }
    }
    /* Range Check TxRx Antenna Selection */
    if( port > MAX_TX_RX_PORTDEF )
    {
#ifdef PROTSCHED_PORTDEF
        themacops->dbg.pr_ser("Set Antenna: Invalid Port (%d)\r\n", port);
#endif //PROTSCHED_PORTDEF
        macerrno = CSM_ERR_PROTSCHED_PORTDEF;
        retval = -1;
        goto done_exit;
    }

    /* Range Check TxRx Antenna Availability */
    if(!OEMCFG_IS_ANT_AVAIL(themacops->rftc.oem_ants_avail,port))
    {
        macerrno = CSM_ERR_ANT_NOTAVAIL;
        retval = -1;
        goto done_exit;
    }

    /* If VALIDATE_ONLY flag is set, return valid */
    if ( (flags & RFTC_SET_ANTENNA_VALIDATE_ONLY) == RFTC_SET_ANTENNA_VALIDATE_ONLY )
    {
        retval = 0;
        goto done_exit;
    }
    if((hw_ver_flag&0xFF0000) != 0x100000)//非16通道
    {
        if(port==0)//ant 0
        {
            // 0 1 1 , ant0
            themacops->cpu.wr_gpio(CPUPORT_ANT_V1, CPUIO_ANT_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_V2, CPUIO_ANT_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_V3, CPUIO_ANT_V3,1);

        }
        else if(port==1)//ant 1
        {
            // 0 0 1 , ant1
            themacops->cpu.wr_gpio(CPUPORT_ANT_V1, CPUIO_ANT_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_V2, CPUIO_ANT_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_V3, CPUIO_ANT_V3,1);
        }
        else if(port==2)//ant 2
        {
            // 0 0 0 , ant2
            themacops->cpu.wr_gpio(CPUPORT_ANT_V1, CPUIO_ANT_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_V2, CPUIO_ANT_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_V3, CPUIO_ANT_V3,0);
        }
        else //ant 3
        {
            // 0 1 0 , ant3
            themacops->cpu.wr_gpio(CPUPORT_ANT_V1, CPUIO_ANT_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_V2, CPUIO_ANT_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_V3, CPUIO_ANT_V3,0);
        }
    }
    else
    {
        if(port < 8)
        {
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_EN, CPUIO_ANT_A_EN,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_EN, CPUIO_ANT_B_EN,0);
        }
        else
        {
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_EN, CPUIO_ANT_A_EN,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_EN, CPUIO_ANT_B_EN,1);
        }
        if(port==0)//groupA
        {
            //011 groupA
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,1);
            // 1 1 1 , ant0
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V1, CPUIO_ANT_A_V1,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V2, CPUIO_ANT_A_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V3, CPUIO_ANT_A_V3,1);
        }
        else if(port==1)//groupA
        {
            //011 groupA
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,1);
            // 1 1 1 , ant0
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V1, CPUIO_ANT_A_V1,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V2, CPUIO_ANT_A_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V3, CPUIO_ANT_A_V3,1);
        }
        else if(port==2)//groupA
        {
            //011 groupA
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,1);
            // 1 1 1 , ant0
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V1, CPUIO_ANT_A_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V2, CPUIO_ANT_A_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V3, CPUIO_ANT_A_V3,1);
        }
        else if(port==3)//groupA
        {
            //011 groupA
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,1);
            // 1 1 1 , ant0
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V1, CPUIO_ANT_A_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V2, CPUIO_ANT_A_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V3, CPUIO_ANT_A_V3,1);
        }
        else if(port==4)//groupA
        {
            //011 groupA
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,1);
            // 1 1 1 , ant0
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V1, CPUIO_ANT_A_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V2, CPUIO_ANT_A_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V3, CPUIO_ANT_A_V3,0);
        }
        else if(port==5)//groupA
        {
            //011 groupA
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,1);
            // 1 1 1 , ant0
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V1, CPUIO_ANT_A_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V2, CPUIO_ANT_A_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V3, CPUIO_ANT_A_V3,0);
        }
        else if(port==6)//groupA
        {
            //011 groupA
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,1);
            // 1 1 1 , ant0
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V1, CPUIO_ANT_A_V1,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V2, CPUIO_ANT_A_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V3, CPUIO_ANT_A_V3,0);
        }
        else if(port==7)//groupA
        {
            //011 groupA
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,1);
            // 1 1 1 , ant0
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V1, CPUIO_ANT_A_V1,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V2, CPUIO_ANT_A_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_A_V3, CPUIO_ANT_A_V3,0);
        }
        else if(port==8)//groupB
        {
            //010 groupB
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,0);
            // 0 1 0 , ant3
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V1, CPUIO_ANT_B_V1,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V2, CPUIO_ANT_B_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V3, CPUIO_ANT_B_V3,1);
        }
        else if(port==9)//groupB
        {
            //010 groupB
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,0);
            // 0 1 0 , ant3
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V1, CPUIO_ANT_B_V1,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V2, CPUIO_ANT_B_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V3, CPUIO_ANT_B_V3,1);
        }
        else if(port==10)//groupB
        {
            //010 groupB
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,0);
            // 0 1 0 , ant3
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V1, CPUIO_ANT_B_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V2, CPUIO_ANT_B_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V3, CPUIO_ANT_B_V3,1);
        }
        else if(port==11)//groupB
        {
            //010 groupB
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,0);
            // 0 1 0 , ant3
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V1, CPUIO_ANT_B_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V2, CPUIO_ANT_B_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V3, CPUIO_ANT_B_V3,1);
        }
        else if(port==12)//groupB
        {
            //010 groupB
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,0);
            // 0 1 0 , ant3
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V1, CPUIO_ANT_B_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V2, CPUIO_ANT_B_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V3, CPUIO_ANT_B_V3,0);
        }
        else if(port==13)//groupB
        {
            //010 groupB
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,0);
            // 0 1 0 , ant3
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V1, CPUIO_ANT_B_V1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V2, CPUIO_ANT_B_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V3, CPUIO_ANT_B_V3,0);
        }
        else if(port==14)//groupB
        {
            //010 groupB
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,0);
            // 0 1 0 , ant3
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V1, CPUIO_ANT_B_V1,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V2, CPUIO_ANT_B_V2,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V3, CPUIO_ANT_B_V3,0);
        }
        else//groupB
        {
            //010 groupB
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL1, CPUIO_ANT_VCTL1,0);
            themacops->cpu.wr_gpio(CPUPORT_ANT_VCTL2, CPUIO_ANT_VCTL2,0);
            // 0 1 0 , ant3
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V1, CPUIO_ANT_B_V1,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V2, CPUIO_ANT_B_V2,1);
            themacops->cpu.wr_gpio(CPUPORT_ANT_B_V3, CPUIO_ANT_B_V3,0);
        }
    }

done_exit:
    return retval;
}


int rftc_enableexternalpa(struct macops *themacops)
{
    int retval = 0;
	  themacops->dbg.pr_ser("rftc_enableexternalpa!\r\n");
    /* Set GPIO_PIN_4 turn on PA power */

	//=========LG==============
    //retval = themacops->cpu.wr_gpio(CPUPORT_PA_PWREN, CPUIO_PA_PWREN, 1);
    //retval |= themacops->hostif.loc_rd_reg(HST_RFTC_CAL_PA_BIAS_DAC, &pa_apc_adc);
	 retval=0;
	//=========LG==============
	
    //pa_apc_adc = 0;
    switch(hw_ver_flag&0xFFF)
    {
    case 0x001://U01
        //pa_apc_adc = 1860;//2.7v
        //pa_apc_adc = 1930;//2.8v
        rftc_set_externalpabias((float)pa_apc_adc/1000);
        break;
    default:
        rftc_set_externalpabias((float)pa_apc_adc/1000);
        break;
    }
		themacops->cpu.delay_us(3000);//等待PA稳定
		
    return retval;
}

int rftc_disableexternalpa(struct macops *themacops)
{
    int retval = 0;
    /* Set the PA Bias to 0 */
    rftc_set_externalpabias(0);
    if((hw_ver_flag&0xFF0000) == 0x100000)//16通道
    {
        themacops->cpu.wr_gpio(CPUPORT_ANT_A_EN, CPUIO_ANT_A_EN,0);
        themacops->cpu.wr_gpio(CPUPORT_ANT_B_EN, CPUIO_ANT_B_EN,0);
    }
    return retval;
}

