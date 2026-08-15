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

#define RFTC_OPENLOOPPWRCTRL_INIT (0x7DFB0509)

/* local support functions */
int hostif_region_frqch_init(unsigned int region_sel);
static int hostif_region_txtime_init(unsigned int region_sel);
static int hostif_region_txtime_ovhd_init(unsigned int region_sel);
static int hostif_profile_defaults_init(void);
static int hostif_macreg_default_value_init(const hostif_macreg_default_value_init_table_t* p_master_table,
        unsigned int fw_default_value_index,
        unsigned int fw_default_value_max_index);

static int hostif_set_oem_as_default_value_src(unsigned int bit_shift);

int hostif_oem_mac_reg_init(void);
static int hostif_cal_pa_power_init(void);
//static int hostif_ant_para_init(void);

/* define a static const which will be located by the linker at
   specific location for cooperative version cross referencing with
   the boot loader firmware
*/
static const int mac_fw_version = MAC_VERSION;

/* externs used by the file */
extern const rftc_macregs_t rftc_mac_regs_profile_0[];
extern const rftc_macregs_t rftc_mac_regs_profile_1[];
extern const rftc_macregs_t rftc_mac_regs_profile_2[];
extern const rftc_macregs_t rftc_mac_regs_profile_3[];
extern const rftc_macregs_t rftc_mac_regs_profile_4[];
extern const rftc_macregs_t rftc_mac_regs_profile_5[];
extern const rftc_macregs_t rftc_mac_regs_profile_6[];
extern const rftc_macregs_t rftc_mac_regs_profile_7[];
extern const rftc_macregs_t rftc_mac_regs_profile_8[];
extern const rftc_macregs_t rftc_mac_regs_profile_9[];
extern const rftc_macregs_t rftc_mac_regs_profile_10[];
extern const rftc_macregs_t rftc_mac_regs_profile_11[];
extern const rftc_macregs_t rftc_mac_regs_profile_12[];
extern const rftc_macregs_t rftc_mac_regs_profile_13[];
extern const rftc_macregs_t rftc_mac_regs_profile_14[];
extern const rftc_macregs_t rftc_mac_regs_profile_15[];
extern const rftc_macregs_t rftc_mac_regs_profile_16[];
extern const rftc_macregs_t rftc_mac_regs_profile_17[];
extern const rftc_macregs_t rftc_mac_regs_profile_18[];
#ifdef SUPPORT_6B
extern const rftc_macregs_t rftc_mac_regs_profile_19[];
#endif
/* local pointer to mac operations struct - initialized in hostif_init*/
static struct macops* hostif_macops;

extern GrossGain_t gross_gain_table[];
extern GrossGain_t power_dbm_table[];
/*
  hostifregs_init

  Description:

  Returns on success:
  0

  Returns on failure:
  -1
*/
int hostifregs_init(struct macops* themacops)
{
    int retval;
    unsigned int region_sel = 0, platform_sel = 0, tmpoemcfgval = 0, tmpregval = 0;

    /* do this first*/
    hostif_macops = themacops;

#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("+%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS

    retval = 0;

    /* Initialize MAC Version Register */
    if((retval = hostif_macops->hostif.loc_wr_reg(MAC_VER, mac_fw_version)) != 0)
    {
        retval = -1;
        goto done_exit;
    }

    /* Initialize Mac Firmware CRC Register */
    if( (retval = hostif_macops->hostif.loc_wr_reg( MAC_FW_CRC, CalculateAppCrc() )) != 0 )
    {
        retval = -1;
        goto done_exit;
    }

    /* Initialize Last Error Register - if any */
    if((retval = hostif_macops->hostif.loc_wr_reg(MAC_LAST_ERROR, 0)) != 0)
    {
        retval = -1;
        goto done_exit;
    }


    /* Initialize RF Open Loop Control Register   */
    if((retval = hostif_macops->hostif.loc_wr_reg(HST_RFTC_OPENLOOPPWRCTRL, RFTC_OPENLOOPPWRCTRL_INIT )) != 0)
    {
        retval = -1;
        goto done_exit;
    }


    /* Set Print Host Access from OEM  */
    if( (retval = hostif_macops->oemcfg.local_read(OEMCFGADDR_BOOTOPTS, &tmpoemcfgval )) != 0 )
    {
        retval = -1;
        goto done_exit;
    }


    if( (retval = hostif_macops->hostif.loc_rd_reg(HST_DBG1, &tmpregval )) != 0 )
    {
        retval = -1;
        goto done_exit;
    }

    if( (retval = hostif_macops->hostif.loc_wr_reg(HST_DBG1, (tmpregval & 0xFFFFFFFE) | ((tmpoemcfgval >> 5) & 1) )) != 0 )
    {
        retval = -1;
        goto done_exit;
    }

    /* setup the Regulatory Region */
    if( (retval = hostif_macops->oemcfg.local_read(OEMCFGADDR_REGULATORY_REGION,
                  &region_sel )) == 0 )
    {
			    // 如果读取成功，但 region_sel 不是有效值（比如0或1/2/3），则强制改为中国920
    if (region_sel != REGION_FCC && region_sel != REGION_ETSI && 
        region_sel != REGION_CHINA_840 && region_sel != REGION_CHINA_920) {
        region_sel = REGION_CHINA_920;
					//zzh
#ifdef HOSTIF_DBG_INIT
        hostif_macops->dbg.pr_ser("HOSTIF INIT DBG:OEMCFGADDR_REGULATORY_REGION = %d\r\n", region_sel);
#endif //HOSTIF_DBG_INIT
        if( (retval = hostif_macops->hostif.loc_wr_reg( HST_REGULATORY_REGION, region_sel )) != 0 )
        {
            retval = -1;
            goto done_exit;
        }
    }
    else
    {
//zzh        retval = -1;
//zzh        goto done_exit;
			 // 读取失败（如OEM未配置），强制设为 REGION_CHINA_920
			region_sel = REGION_CHINA_920;
			retval = hostif_macops->hostif.loc_wr_reg( HST_REGULATORY_REGION, region_sel );
			if (retval) goto done_exit;//zzh
    }

    /* setup the Platform */
    if( (retval = hostif_macops->oemcfg.local_read(OEMCFGADDR_HW_OPTIONS4,
                  &platform_sel )) == 0 )
    {
#ifdef HOSTIF_DBG_INIT
        hostif_macops->dbg.pr_ser("HOSTIF INIT DBG:OEMCFGADDR_HW_OPTIONS4 = %d\r\n", platform_sel);
#endif //HOSTIF_DBG_INIT
    }
    else
    {
        retval = -1;
        goto done_exit;
    }

    /* MAC registers default value initialization
     * - Region based -
     */
    if (NUM_VALID_REGIONS > region_sel)
    {
        retval |= hostif_region_frqch_init(region_sel);
        retval |= hostif_region_txtime_init(region_sel);
        retval |= hostif_region_txtime_ovhd_init(region_sel);

        if (0 != retval)
        {
            goto done_exit;
        }
    }

    retval |= hostif_cal_pa_power_init();

    /* MAC registers default value initialization
     * - Platform based -
     */
    retval |= hostif_macreg_default_value_init(&hostif_platform_init_table_list[0], platform_sel, NUM_PLATFORMS);
    if (0 != retval)
    {
        goto done_exit;
    }


    /* MAC registers default value initialization
     * - Profile based -
     */
    retval |= hostif_profile_defaults_init();
    if (0 != retval)
    {
        goto done_exit;
    }

//    retval |= hostif_ant_para_init();

done_exit:
#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS
    return retval;
}
}
/*
  hostif_region_frqch_init

  Description:
  Initializes default values of the following MAC registers:
    HST_RFTC_FRQCH_CFG
    HST_RFTC_FRQCH_DESC_PLLDIVMULT
    HST_RFTC_FRQCH_DESC_PLLDACCTL

  Returns on Success:
    0

  Returns on Error:
    -1
 */
int hostif_region_frqch_init(unsigned int region_sel)
{
    int retval = 0;
    unsigned int x = 0;

    /* for reading freq config from oem config */
    OEMCFG_FREQCFG_ENT curr_ent;
    OEMCFG_FREQCFG_ENT *pcurr_ent = &curr_ent;

    /* Frequency Config Initialization based on selected region.
     * Add check to make sure that the number of OEM frequency config entries is correct.
     */
    for (x = 0; x < MAX_AVAILABLE_CHANNELS; x++)
    {
        unsigned int frqch_cfg = 0;
        unsigned int frqch_desc_plldivmult = 0;
        unsigned int frqch_desc_plldacctl = 0;

        /* fill each member of the data struct*/
        retval |= hostif_macops->oemcfg.local_read(OEMCFGBASE_FREQCFG + (x * (sizeof(OEMCFG_FREQCFG_ENT)/sizeof(INT32U))),
                  &curr_ent.chan_info);
        retval |= hostif_macops->oemcfg.local_read(OEMCFGBASE_FREQCFG + (x * (sizeof(OEMCFG_FREQCFG_ENT)/sizeof(INT32U)) + 1),
                  &curr_ent.plldivmult);
        retval |= hostif_macops->oemcfg.local_read(OEMCFGBASE_FREQCFG + (x * (sizeof(OEMCFG_FREQCFG_ENT)/sizeof(INT32U)) + 2),
                  &curr_ent.plldacctl);

        if (0 != retval)
        {
            retval = -1;
            goto done_exit;
        }

        if(FREQCFG_ENT_GET_ENT_EN(pcurr_ent))
        {
            /* only use the entry if it's actually enabled to override the defaults */
            frqch_cfg             = FREQCFG_ENT_GET_CHAN_EN(pcurr_ent);
            frqch_desc_plldivmult = FREQCFG_ENT_GET_PLLDIVMULT(pcurr_ent);
            frqch_desc_plldacctl  = FREQCFG_ENT_GET_PLLDACCTL(pcurr_ent);
        }
        else
        {
            /* Use default values depending on the region, only if the channel is enabled.
             * The channel is determined to be enabled if the current iterator index
             * is below the number of enabled channels.
             */
            if (x < host_region_defaults_hst_rftc_frqch_cfg[region_sel])
            {
                /* Do a sanity check on the region table for PLLDIVMULT */
                if (PLLDIVMULT_NULL == host_region_defaults_hst_rftc_frqch_desc_plldivmult[region_sel][x])
                {
                    /* Serious error here - bad region tables! */
                    macerrno = HOSTIF_ERR_BADREGIONINITVALUES;
                    retval = -1;
                    goto done_exit;
                }
                else
                {
                    /* Use values from the region dependent tables */
                    frqch_cfg             = CHANNEL_ENABLED;
                    frqch_desc_plldivmult = host_region_defaults_hst_rftc_frqch_desc_plldivmult[region_sel][x];
                }
            }
        }
#ifdef HOSTIF_DBG_INIT
        hostif_macops->dbg.pr_ser("HOSTIF INIT DBG:ETSI ch idx=%d, ch en=0x%X, plldivmult=0x%X, plldacctl=0x%X\r\n",
                                  x,
                                  frqch_cfg,
                                  frqch_desc_plldivmult);
#endif //HOSTIF_DBG_INIT
        /* write HST_RFTC_FRQCH_SEL */
        retval |= hostif_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, x);

        // write HST_RFTC_FRQCH_CFG
        retval |= hostif_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_CFG,
                  frqch_cfg);

        // write HST_RFTC_FRQCH_DESC_PLLDIVMULT
        retval |= hostif_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_DESC_PLLDIVMULT,
                  frqch_desc_plldivmult);

        // write HST_RFTC_FRQCH_DESC_PLLDACCTL
        retval |= hostif_macops->hostif.loc_wr_reg(HST_RFTC_FRQCH_DESC_PLLDACCTL,
                  frqch_desc_plldacctl);

        if (0 != retval)
        {
            retval = -1;
            goto done_exit;
        }
    }

done_exit:
#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS
    return retval;
}

/*
  hostif_region_txtime_init

  Description:
  Initializes default values of the following MAC registers:
    HST_PROTSCH_TXTIME_ON
    HST_PROTSCH_TXTIME_OFF

  Returns on Success:
    0

  Returns on Error:
    -1
 */
static int hostif_region_txtime_init(unsigned int region_sel)
{
    int retval = 0;
    unsigned int tmpoemcfgval = 0;
    unsigned int txtime_on = 0;
    unsigned int txtime_off = 0;

    /* load TX ON/OFF times */
    if(hostif_macops->oemcfg.local_read(OEMCFGADDR_PROTSCH_TXTIME,
                                        &tmpoemcfgval ) != 0)
    {
        retval = -1;
        goto done_exit;
    }

    txtime_on = ( (OEMCFG_PROTSCH_TXON_EN(tmpoemcfgval)) && (OEMCFG_PROTSCH_TXON_VALUE(tmpoemcfgval) != 0) )
                /* Only use the OEM Config value if it is enabled and non-zero */
                ? OEMCFG_PROTSCH_TXON_VALUE(tmpoemcfgval)
                /* Otherwise use the region specific value for the TX ON time */
                : host_region_defaults_hst_protsch_txtime_on[region_sel];

    txtime_off = (OEMCFG_PROTSCH_TXOFF_EN(tmpoemcfgval))
                 /* Only use the OEM Config value if it is enabled.
                 * TX OFF *can* be zero.
                 */
                 ? OEMCFG_PROTSCH_TXOFF_VALUE(tmpoemcfgval)
                 /* Otherwise use the region specific value for the TX OFF time */
                 : host_region_defaults_hst_protsch_txtime_off[region_sel];

#ifdef HOSTIF_DBG_INIT
    hostif_macops->dbg.pr_ser("HOSTIF INIT DBG:tx on time = %X\r\n", txtime_on);
    hostif_macops->dbg.pr_ser("HOSTIF INIT DBG:tx off time = %X\r\n", txtime_off);
#endif //HOSTIF_DBG_INIT

    retval |= hostif_macops->hostif.loc_wr_reg(HST_PROTSCH_TXTIME_ON, txtime_on);
    retval |= hostif_macops->hostif.loc_wr_reg(HST_PROTSCH_TXTIME_OFF, txtime_off);

    if (0 != retval)
    {
        retval = -1;
        goto done_exit;
    }


done_exit:
#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS
    return retval;
}

/*
  hostif_region_txtime_init

  Description:
  Initializes default values of the following MAC registers:
    HST_PROTSCH_TXTIME_ON
    HST_PROTSCH_TXTIME_OFF

  Returns on Success:
    0

  Returns on Error:
    -1
 */
static int hostif_cal_pa_power_init(void)
{
    int retval = 0;
    unsigned int x = 0;

    /* for reading freq config from oem config */
    OEMCFG_CAL_PA_PWR_ENT curr_ent;
    OEMCFG_CAL_PA_PWR_ENT *pcurr_ent = &curr_ent;

    /* Frequency Config Initialization based on selected region.
     * Add check to make sure that the number of OEM frequency config entries is correct.
     */
    for (x = 0; x < 34; x++)
    {
        unsigned int cal_pa_pwr_0 = 0;
        unsigned int cal_pa_pwr_1 = 0;
        unsigned int cal_pa_pwr_2 = 0;

        /* fill each member of the data struct*/
        retval |= hostif_macops->oemcfg.local_read(OEMCFGBASE_CAL_PA_PWR + (x * (sizeof(OEMCFG_CAL_PA_PWR_ENT)/sizeof(INT32U))),
                  &curr_ent.cal_pa_pwr_0);
        retval |= hostif_macops->oemcfg.local_read(OEMCFGBASE_CAL_PA_PWR + (x * (sizeof(OEMCFG_CAL_PA_PWR_ENT)/sizeof(INT32U)) + 1),
                  &curr_ent.cal_pa_pwr_1);
        retval |= hostif_macops->oemcfg.local_read(OEMCFGBASE_CAL_PA_PWR + (x * (sizeof(OEMCFG_CAL_PA_PWR_ENT)/sizeof(INT32U)) + 2),
                  &curr_ent.cal_pa_pwr_2);

        if (0 != retval)
        {
            retval = -1;
            goto done_exit;
        }

        if(CALPWR_CFG_ENT_GET_CAL_PA_PWR_0(pcurr_ent))
        {
            /* only use the entry if it's actually enabled to override the defaults */
            cal_pa_pwr_0  = CALPWR_CFG_ENT_GET_CAL_PA_PWR_0(pcurr_ent);
            cal_pa_pwr_1  = CALPWR_CFG_ENT_GET_CAL_PA_PWR_1(pcurr_ent);
            cal_pa_pwr_2  = CALPWR_CFG_ENT_GET_CAL_PA_PWR_2(pcurr_ent);
            power_dbm_table[x].pa_ctrl_1=cal_pa_pwr_0;
            power_dbm_table[x].pa_ctrl_2=cal_pa_pwr_1;
            power_dbm_table[x].txmix_pwr=cal_pa_pwr_2;
        }
#ifdef HOSTIF_DBG_INIT
        hostif_macops->dbg.pr_ser("hostif_cal_pa_power_init, cal_pa_pwr_0=0x%X, cal_pa_pwr_1=0x%X, cal_pa_pwr_2=0x%X\r\n",
                                  cal_pa_pwr_0,
                                  cal_pa_pwr_1,
                                  cal_pa_pwr_2);
#endif //HOSTIF_DBG_INIT

    }

done_exit:
#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS
    return retval;
}

/*
static int hostif_ant_para_init(void)
{
    int retval = 0;
    hstQueryCfg_t hstQueryCfg;
    uint32_t ant_para_temp[11];
    struct antenna_parameters ant_para;
    unsigned int oemaddress_ant_para = OEMCFGADDR_ANT_PARA;
    for(uint8_t i = 0; i < 11; i++)
    {
        hostif_macops->oemcfg.local_read(oemaddress_ant_para++,&ant_para_temp[i]);
    }
    memcpy(&ant_para,ant_para_temp,41);
    if(ant_para.save_flash)
    {
        hostif_macops->hostif.loc_wr_reg(HST_ANT_CYCLES,ant_para.cycle_count);
        hostif_macops->hostif.loc_wr_reg(HST_FMSH_EXTENSIONS,ant_para.tagfocus);
        for(uint8_t i = 0; i < 8; i++)
        {
            hostif_macops->hostif.loc_wr_reg(HST_ANT_DESC_SEL,i);
            hostif_macops->hostif.loc_wr_reg(HST_ANT_DESC_CFG,(ant_para.ant_port>>i)&01);
            hostif_macops->hostif.loc_wr_reg(HST_ANT_DESC_PORTDEF,i);
            hostif_macops->hostif.loc_wr_reg(HST_ANT_DESC_DWELL,  ant_para.inv_time);
            hostif_macops->hostif.loc_wr_reg(HST_ANT_DESC_RFPOWER,ant_para.ant_power[i]*10);
            hostif_macops->hostif.loc_wr_reg(HST_ANT_DESC_INV_CNT,ant_para.inv_count);
        }
        hostif_macops->hostif.loc_rd_reg(HST_QUERY_CFG, &hstQueryCfg.raw);
        hstQueryCfg.fld.query_target  = ant_para.target;
        hstQueryCfg.fld.query_session = ant_para.session;
        hostif_macops->hostif.loc_wr_reg(HST_QUERY_CFG, hstQueryCfg.raw);
    }

    return retval;
}
*/

/*
  hostif_region_txtime_ovhd_init

  Description:
  Initializes default values of the following MAC registers:
    HST_PROTSCH_TXTIME_ON_OVHD
    HST_PROTSCH_TXTIME_OFF_OVHD

  Returns on Success:
    0

  Returns on Error:
    -1
 */
static int hostif_region_txtime_ovhd_init(unsigned int region_sel)
{
    int retval = 0;
    unsigned int tmpoemcfgval = 0;
    unsigned int txtime_on_ovhd = 0;
    unsigned int txtime_off_ovhd = 0;

    /* load TX ON/OFF time overhead */
    if(hostif_macops->oemcfg.local_read(OEMCFGADDR_PROTSCH_TXTIME_OVHD,
                                        &tmpoemcfgval ) != 0)
    {
        retval = -1;
        goto done_exit;
    }

    txtime_on_ovhd = ( (OEMCFG_PROTSCH_TXON_OVHD_EN(tmpoemcfgval)) && (OEMCFG_PROTSCH_TXON_OVHD_VALUE(tmpoemcfgval) != 0) )
                     /* Only use the OEM Config value if it is enabled and non-zero */
                     ? OEMCFG_PROTSCH_TXON_OVHD_VALUE(tmpoemcfgval)
                     /* Otherwise use the region specific value for the TX ON time */
                     : host_region_defaults_hst_protsch_txtime_on_ovhd[region_sel];

    txtime_off_ovhd = (OEMCFG_PROTSCH_TXOFF_OVHD_EN(tmpoemcfgval))
                      /* Only use the OEM Config value if it is enabled.
                       * TX OFF *can* be zero.
                       */
                      ? OEMCFG_PROTSCH_TXOFF_OVHD_VALUE(tmpoemcfgval)
                      /* Otherwise use the region specific value for the TX OFF time */
                      : host_region_defaults_hst_protsch_txtime_off_ovhd[region_sel];

#ifdef HOSTIF_DBG_INIT
    hostif_macops->dbg.pr_ser("HOSTIF INIT DBG:tx on time overhead=%X\r\n", txtime_on_ovhd);
    hostif_macops->dbg.pr_ser("HOSTIF INIT DBG:tx off time overhead=%X\r\n", txtime_off_ovhd);
#endif //HOSTIF_DBG_INIT

    retval |= hostif_macops->hostif.loc_wr_reg(HST_PROTSCH_TXTIME_ON_OVHD,  txtime_on_ovhd);
    retval |= hostif_macops->hostif.loc_wr_reg(HST_PROTSCH_TXTIME_OFF_OVHD, txtime_off_ovhd);

    if (0 != retval)
    {
        retval = -1;
        goto done_exit;
    }

done_exit:
#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS
    return retval;
}

/*
  hostif_macreg_default_value_init

  Description:
    This is a generic routine to initialize MAC registers that depend on
    OEM Config registers. The routine performs the following steps:

    1) Read a group of OEM Config registers

    -  If the group of OEM registers are all non-zeroes, then
       the OEM registers are valid and will be used to
       initialize the MAC registers.

    -  If the group of OEM registers are all zeroes, then
       the OEM registers are not valid. Instead, FW defaults
       will be used to initialize the MAC registers.

    2) Write the values to the MAC registers.

  Returns on Success:
    0

  Returns on Error:
    -1
 */

static int hostif_macreg_default_value_init(const hostif_macreg_default_value_init_table_t* p_master_table,
        unsigned int fw_default_value_index,
        unsigned int fw_default_value_max_index)
{
    int retval = 0;
    int i,j;
    unsigned int tmpval;
    const hostif_macreg_default_value_init_tuple_t *p_tuple;
    const hostif_macreg_default_value_init_table_t *p_table = p_master_table;

    for (i = 0; p_table->num_entries != 0; i++)
    {
        int oem_valid = 0;

        /* Get a group of MAC registers to initialize */
        p_table = &p_master_table[i];

        /* Iterate through each tuple in the table */
        for (j = 0; j < p_table->num_entries; j++)
        {
            /* Get a tuple to work on */
            p_tuple = &(p_table->p_tuple_list[j]);

            /* Read from OEM */
            retval |= hostif_macops->oemcfg.local_read(p_tuple->oemreg_addr, &tmpval);

            if (0 != tmpval)
            {
                /* At least one entry is non-zero, so this group of OEM registers is valid */
                oem_valid = 1;
                break;
            }
        }

        if (0 != retval)
        {
            retval = -1;
            goto done_exit;
        }

        /* Start writing to the MAC registers */
        for (j = 0; j < p_table->num_entries; j++)
        {
            /* Get a tuple to work on */
            p_tuple = &(p_table->p_tuple_list[j]);

            if (0 == oem_valid)
            {
                /* All the OEM config entries for this group are not valid.
                 * Use the fw default values instead, but only if the index is valid.
                 */
                if ( fw_default_value_max_index > fw_default_value_index )
                {
                    tmpval = p_tuple->fw_default_value_table[fw_default_value_index];
                }
            }
            else
            {
                /* All the OEM config entries are valid. Use the OEM values */
                retval |= hostif_macops->oemcfg.local_read(p_tuple->oemreg_addr, &tmpval);
            }

            /* Write to the MAC register */
            retval |= hostif_macops->hostif.loc_wr_reg(p_tuple->macreg_addr, tmpval);

#ifdef HOSTIF_DBG_INIT
            hostif_macops->dbg.pr_ser("HOSTIF INIT DBG:[0x%04X]=0x%X\r\n", p_tuple->macreg_addr, tmpval);
#endif //HOSTIF_DBG_INIT
        }

        /* Set the firmware default value source accordingly */
        if(oem_valid)
        {
            hostif_set_oem_as_default_value_src(p_table->fw_default_source_bit_shift);
        }

        if (0 != retval)
        {
            retval = -1;
            goto done_exit;
        }
    }

done_exit:
#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS
    return (retval);
}

/*
  hostif_profile_defaults_init

  Description:
  Initializes default values of the following MAC registers:
    MAC_RFTC_PROF_CFG
    MAC_RFTC_PROF_ID_HIGH
    MAC_RFTC_PROF_ID_LOW
    MAC_RFTC_PROF_IDVER
    MAC_RFTC_PROF_PROTOCOL
    MAC_RFTC_PROF_R2TMODTYPE
    MAC_RFTC_PROF_TARI
    MAC_RFTC_PROF_X
    MAC_RFTC_PROF_PW
    MAC_RFTC_PROF_RTCAL
    MAC_RFTC_PROF_TRCAL
    MAC_RFTC_PROF_DIVIDERATIO
    MAC_RFTC_PROF_MILLERNUM
    MAC_RFTC_PROF_T2RLINKFREQ
    MAC_RFTC_PROF_VART2DELAY
    MAC_RFTC_PROF_RXDELAY
    MAC_RFTC_PROF_MINTOTT2DELAY
    MAC_RFTC_PROF_TXPROPDELAY
    MAC_RFTC_PROF_RSSIAVECFG
    MAC_RFTC_PROF_PREAMCMD
    MAC_RFTC_PROF_FSYNCCMD
    MAC_RFTC_PROF_T2WAITCMD

  Returns on Success:
    0

  Returns on Error:
    -1
 */
static int hostif_profile_defaults_init(void)
{
    int retval = 0;
    int i, j;
    unsigned int default_profile;
    unsigned int tmpoemcfgval = 0;

    const rftc_macregs_t* rftc_macregs_table[RFTC_NUM_DEFAULT_PROFILES] =
    {
        &rftc_mac_regs_profile_0[0],
        &rftc_mac_regs_profile_1[0],
        &rftc_mac_regs_profile_2[0],
        &rftc_mac_regs_profile_3[0],
        &rftc_mac_regs_profile_4[0],
        &rftc_mac_regs_profile_5[0],
        &rftc_mac_regs_profile_6[0],
        &rftc_mac_regs_profile_7[0],
        &rftc_mac_regs_profile_8[0],
        &rftc_mac_regs_profile_9[0],
        &rftc_mac_regs_profile_10[0],
        &rftc_mac_regs_profile_11[0],
        &rftc_mac_regs_profile_12[0],
        &rftc_mac_regs_profile_13[0],
        &rftc_mac_regs_profile_14[0],
        &rftc_mac_regs_profile_15[0],
        &rftc_mac_regs_profile_16[0],
        &rftc_mac_regs_profile_17[0],
        &rftc_mac_regs_profile_18[0],
#ifdef SUPPORT_6B
        &rftc_mac_regs_profile_19[0],
#endif
    };

    /* --- Default Profiles ---
     * Set the default values for the MAC registers that contain profile information.
     * This copies the data from static const tables to the MAC registers.
     */
    for (i = 0; i < RFTC_NUM_DEFAULT_PROFILES; i++)
    {
        const rftc_macregs_t* p_mac_regs_profile_table = rftc_macregs_table[i];

        /* Set the profile to load the default values for */
        retval |= hostif_macops->hostif.loc_wr_reg(HST_RFTC_PROF_SEL, i);

        /* Set the default values according to the table contents */
        for (j = 0; 0xFFFF != p_mac_regs_profile_table[j].address ; j++)
        {
            retval |= hostif_macops->hostif.loc_wr_reg( p_mac_regs_profile_table[j].address,
                      p_mac_regs_profile_table[j].data );
        }

        if (0 != retval)
        {
            retval = -1;
            goto done_exit;
        }
    }

    /* --- Custom Profiles ---
     * Set the default values for the MAC registers that contain profile information.
     * This copies the data from OEM config to the MAC registers.
     */
    for(int i = 0; i < RFTC_NUM_CUSTOM_PROFILES; i++)
    {
        LINKPROFILE_HEADER0 profileHeader;
        unsigned int temp;
        unsigned int start_address = OEMCFGBASE_CUSTOM_LPROF0 + (i * OEMCFG_LPROF_SIZE);

        /* Read the profile header to determine if this profile is activated */
        retval |= hostif_macops->oemcfg.local_read(start_address, (unsigned int*)&profileHeader);

        if(profileHeader.valid_flag == 0)
        {
            /* Empty custom profile - just continue */
            continue;
        }

        if (OEMCFG_LPROF_VREG_SIZE < profileHeader.vreg_size)
        {
            /* This is an indication of an invalid profile... just continue */
            macerrno = RFTC_ERR_INVALID_OEM_PROFILE_HEADER;
            continue;
        }

        /* Set the profile selector */
        retval |= hostif_macops->hostif.loc_wr_reg(HST_RFTC_PROF_SEL, i+RFTC_CUSTOM_LPROF_START_INDEX);

        /* Read from OEM, then write to the MAC register */
        for(int j=0; j<profileHeader.vreg_size; j++)
        {
            retval |= hostif_macops->oemcfg.local_read((start_address + OEMCFG_LPROF_HEAD_SIZE + j), &temp);

            if(temp == 0xffffffff)
            {
                break;
            }

            retval |= hostif_macops->hostif.loc_wr_reg(j+MAC_RFTC_PROF_CFG, temp);
        }

        if (0 != retval)
        {
            /* Return good status here so we don't enter the debug shell - macerrno will still be set */
            retval = 0;
            goto done_exit;
        }
    }

    /* --- Set the default active link profile --- */
    if(hostif_macops->oemcfg.local_read(OEMCFGADDR_DEFAULT_LINK_PROFILE, &tmpoemcfgval ) != 0)
    {
        retval = -1;
        goto done_exit;
    }

    /* Use the FW default link profile, unless the condition below it is true */
    default_profile = RFTC_DEFAULT_LINK_PROFILE;

    if ( OEMCFGADDR_DEFAULT_LINK_PROFILE_EN(tmpoemcfgval) )
    {
        if (   RFTC_DEFAULT_PROFILE_INDEX_CHECK( OEMCFGADDR_DEFAULT_LINK_PROFILE_VALUE(tmpoemcfgval) )
                || RFTC_CUSTOM_PROFILE_INDEX_CHECK(  OEMCFGADDR_DEFAULT_LINK_PROFILE_VALUE(tmpoemcfgval) ))
        {
            /* If the OEM config default is enabled, AND
             * the register value is within the default range OR within the custom profile range
             * then use the OEM config register value
             */
            default_profile = OEMCFGADDR_DEFAULT_LINK_PROFILE_VALUE(tmpoemcfgval);
        }
    }

    retval |= hostif_macops->hostif.loc_wr_reg(HST_RFTC_CURRENT_PROFILE,  default_profile);
    if (0 != retval)
    {
        retval = -1;
        goto done_exit;
    }

done_exit:
#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS
    return (retval);
}

/*
  hostif_lbt_init

  Description:
  Initializes default values of the following MAC registers:
    HST_PROTSCH_LBTCFG

  Returns on Success:
    0

  Returns on Error:
    -1
 */
#if 0
static int hostif_lbt_init(void)
{
    int retval = 0;
    unsigned int x, tmpoemcfgval = 0;
    lbt_reg_ent_t* lbt_regs;
    lbt_cordic_ent_t* cordic_vals;

    /* Setup the temporary pointers for easy accessibility */
    lbt_regs    = &(hostif_macops->rftc.api.lbtopts.lbt_regs[0]);
    cordic_vals = &(hostif_macops->rftc.api.lbtopts.cordic_vals[0]);

    /* Indicate to RFTC that the LBT register entries have not been loaded.
     * When this function completes, this flag will be set to one.
     */
    hostif_macops->rftc.api.lbtopts.lbt_regs_loaded = 0;

    /* Copy LBT settings from OEM registers */

    /* LBT configuration options */
    retval |= hostif_macops->oemcfg.local_read(OEMCFGADDR_LBT_CFGOPTS1, &tmpoemcfgval );
    retval |= hostif_macops->hostif.loc_wr_reg(HST_PROTSCH_LBTCFG, tmpoemcfgval);

    /* RSSI Threshold */
    retval |= hostif_macops->oemcfg.local_read(OEMCFGADDR_RSSI_THRESHOLD, &tmpoemcfgval );
    retval |= hostif_macops->hostif.loc_wr_reg(HST_PROTSCH_LBTRSSI, tmpoemcfgval);

    /* LBT Time */
    retval |= hostif_macops->oemcfg.local_read(OEMCFGADDR_PROTSCH_FTIME, &tmpoemcfgval );
    retval |= hostif_macops->hostif.loc_wr_reg(HST_PROTSCH_FTIME, tmpoemcfgval);

    /* Copy the values from OEMCFGADDR_LBT_REGCFG*/
    for(x = 0; x < OEMCFGLEN_LBT_REGCFG; x++)
    {
        tmpoemcfgval = 0;

        /* read the oem entry */
        retval |= hostif_macops->oemcfg.local_read(OEMCFGBASE_LBT_REGCFG + x, &tmpoemcfgval);

        /* if the entry is enabled, save to in-memory data struct
           otherwise if it is disabled we're done scanning */
        if(OEMCFG_LBT_REGCFG_GET_EN(tmpoemcfgval))
        {
            /* now use the OEMCFG macros to get the data and use the LBT macros
               to set the data in the LBT struct */
            LBT_REG_ENT_SET_EN(lbt_regs[x].reg_cfg,(unsigned)0x1);
            LBT_REG_ENT_SET_RESTFLG(lbt_regs[x].reg_cfg,
                                    OEMCFG_LBT_REGCFG_RESTFLG(tmpoemcfgval));
            LBT_REG_ENT_SET_ADDR(lbt_regs[x].reg_cfg,
                                 OEMCFG_LBT_REGCFG_GET_ADDR(tmpoemcfgval));
            LBT_REG_ENT_SET_DATA(lbt_regs[x].reg_cfg,
                                 OEMCFG_LBT_REGCFG_GET_DATA(tmpoemcfgval));
        }
        else
        {
            /* short circuit on first disabled entry */
            break;
        }
    }

    /* Set the number of entries loaded */
    hostif_macops->rftc.api.lbtopts.lbt_regs_len = x;

    /* Copy the values from OEMCFGADDR_LBT_CORDIC */
    for(x = 0; x < OEMCFGLEN_LBT_CORDIC; x++)
    {
        tmpoemcfgval = 0;

        /* read the oem entry */
        retval |= hostif_macops->oemcfg.local_read(OEMCFGBASE_LBT_CORDIC + x, &tmpoemcfgval);

        if( 0 != tmpoemcfgval )
        {
            cordic_vals[x].cordic_cfg = tmpoemcfgval;
        }
        else
        {
            /* short circuit on first disabled entry */
            break;
        }
    }

    /* Set the number of entries loaded */
    hostif_macops->rftc.api.lbtopts.cordic_vals_len = x;

    /* Indicate to RFTC that the LBT register entries have been loaded */
    hostif_macops->rftc.api.lbtopts.lbt_regs_loaded = 1;

    if(retval != 0)
    {
        retval = -1;
        goto done_exit;
    }

done_exit:
#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS
    return (retval);
}
#endif
/*
  hostif_oem_mac_reg_init

  Description:
  Initializes MAC registers from OEM Mac Regsiter Init Section

  Returns on Success:
    0

  Returns on Error:
    -1
 */
int hostif_oem_mac_reg_init(void)
{
    int retval = 0;
    int subretval = 0;
    oemMacRegInitCtrl_t control;
    oemMacRegInitData_t data;
    unsigned index = 0;
    unsigned int reginfo = 0;
    unsigned int selectorAddress = 0;
    unsigned int readData = 0;
    unsigned int maskedData = 0;
    unsigned int diags0;
    unsigned int diags1;
    unsigned int diags2;

    for ( int oemAddress = OEMCFGBASE_REGINIT;
            oemAddress < (OEMCFGBASE_REGINIT + OEMCFGBASESIZE_REGINIT);
            oemAddress += 2 )
    {
        // Retrieve Control / Data Pair
        retval |= hostif_macops->oemcfg.local_read(oemAddress, &control.raw);
        retval |= hostif_macops->oemcfg.local_read(oemAddress+1, &data.raw);

        // Display Data
        // retval |= hostif_macops->dbg.pr_ser("(%d) [%X] %X\r\n", index, control.raw, data.raw);

        // Terminate if Control word is 0
        if ( control.raw == 0 )
        {
            break;
        }

        // Set Diagnostic Codes for errors
        diags0 = 0;
        diags1 = index;
        diags2 = oemAddress;

        // Check retval state
        if ( retval )
        {
            goto handle_ctrl_error;
        }

        // Check Init Type
        if ( control.fld.type > 3 )
        {
            diags0 = 1;
            goto handle_ctrl_error;
        }

        // Check Reserved Field
        if ( control.fld.rfu != 0 )
        {
            diags0 = 2;
            goto handle_ctrl_error;
        }

        if ( control.fld.type == 0 || control.fld.type == 1 )
        {
            // Get Address RegInfo
            subretval = hostif_macops->hostif.loc_rd_reginfo(control.fld.address, &reginfo);
            if ( subretval )
            {
                goto handle_write_error;
            }

            // Set Error if Address is Read Only
            if ( (reginfo & REG_READ_ONLY) == REG_READ_ONLY )
            {
                macerrno = HOSTIF_ERR_REGREADONLY;
                goto handle_write_error;
            }

            // Set Bank Selector
            if ( (reginfo & REGTYPE_MASK) == REGTYPE_BANKED )
            {
                selectorAddress = (control.fld.address & 0xF00) | ( (reginfo  >> 16) & 0xFF );
                subretval = hostif_macops->hostif.loc_wr_reg(selectorAddress, control.fld.bank);
                if ( subretval )
                {
                    goto handle_write_error;
                }
            }

            // Write Register
            if ( control.fld.type == 0 )
            {
                subretval = hostif_macops->hostif.loc_wr_reg(control.fld.address, data.raw);
                if ( subretval )
                {
                    goto handle_write_error;
                }
            }
            // Shifted Mask Write Register
            else if ( control.fld.type == 1 )
            {
                subretval = hostif_macops->hostif.loc_rd_reg(control.fld.address, &readData);
                if ( subretval )
                {
                    goto handle_write_error;
                }

                readData &= ~(data.fld.mask << control.fld.shift);
                maskedData = (data.fld.mask & data.fld.data) << control.fld.shift;
                maskedData |= readData;

                subretval = hostif_macops->hostif.loc_wr_reg(control.fld.address, maskedData );
                if ( subretval )
                {
                    goto handle_write_error;
                }
            }
        }
        else if ( control.fld.type == 2 )
        {
            subretval = hostif_macops->FM13RDif.wr_reg(control.fld.address, data.fld.data );
            if ( subretval )
            {
                goto handle_write_error;
            }
        }
        else if ( control.fld.type == 3 )
        {
            subretval |= hostif_macops->hostif.loc_wr_reg(HST_LPROF_SEL, control.fld.bank );
            subretval |= hostif_macops->hostif.loc_wr_reg(HST_LPROF_ADDR, control.fld.address );
            subretval |= hostif_macops->hostif.loc_wr_reg(HST_LPROF_DATA, data.fld.data );
            subretval |= hostif_macops->rftc.api.WriteLinkProfXcvrReg(hostif_macops);
            if ( subretval )
            {
                goto handle_write_error;
            }
        }

        index++;
    }

    goto done_exit;

handle_ctrl_error:
    hostif_macops->csm.SetMacErrorDiags(diags0,diags1,diags2);
    macerrno = HOSTIF_ERR_OEM_MAC_REG_INIT_CTRL_ERROR;
    retval = -1;
    goto done_exit;

handle_write_error:
    hostif_macops->csm.SetMacErrorDiags(macerrno,diags1,diags2);
    macerrno = HOSTIF_ERR_OEM_MAC_REG_INIT_WRITE_ERROR;
    retval = -1;
    goto done_exit;

done_exit:
    if(OEMCFG_BOOTOPTS_GET_SHOWSPLASH(hostif_macops->bootopts))
    {
        hostif_macops->dbg.pr_ser("OEM MAC Register Init Count = %d\n\r", index);
    }

#ifdef HOSTDBG_FUNCS
    hostif_macops->dbg.pr_ser("-%s\r\n", __FUNCTION__);
#endif //HOSTDBG_FUNCS
    return (retval);
}

/*
  hostif_set_oem_as_default_value_src

  Description:
  Writes to the MAC_FW_DEFAULT_VALUE_SOURCE register the specific parameter
  that will be initialized from OEM (specified by the bit_shift parameter).

  Returns on Success:
    0

  Returns on Error:
    -1
 */
static int hostif_set_oem_as_default_value_src(unsigned int bit_shift)
{
    int retval = 0;
    unsigned int tmpregval = 0;

    retval |= hostif_macops->hostif.loc_rd_reg(MAC_FW_DEFAULT_VALUE_SOURCE, &tmpregval);

    tmpregval |= (1 << bit_shift);

    retval |= hostif_macops->hostif.loc_wr_reg(MAC_FW_DEFAULT_VALUE_SOURCE, tmpregval);

    return retval;
}
