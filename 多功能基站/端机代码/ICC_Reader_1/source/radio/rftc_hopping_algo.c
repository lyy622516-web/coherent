/**
 ****************************************************************************
 *                 FMSH CONFIDENTIAL AND PROPRIETARY
 * (c) Copyright FMSH. 2022. All rights reserved.
 ****************************************************************************
 **/
#include <rftc_hopping_algo.h>
#include <uart.h>
#include "SEGGER_RTT.h"

#define AFH_RSSI_LOW_DEFAULT_DBM       (-75.0f)
#define AFH_BAND_MIDPOINT_MHZ          922.5f
#define AFH_WINDOW_SIZE                5U
#define AFH_WINDOW_MASK                0x1FU
#define AFH_PROBE_DWELLS               2U
#define AFH_PROBE_RSSI_ADVANTAGE_DB    2.0f
#define AFH_DEGRADE_TRIGGER_DB         3.0f
#define AFH_DEGRADE_DWELLS             2U
#define AFH_UNLOCK_BAD_DWELLS          3U
#define AFH_SURVEY_DWELL_MS            250U
#define AFH_PROBE_DWELL_MS             300U
#define AFH_SUCCESS_RATE_PERCENT       80U
#define AFH_BLACKLIST_TTL              3U
#define AFH_BLACKLIST_SIZE             5U
#define AFH_COUNTER_DECAY_THRESHOLD    10000U
#define AFH_MAX_TRACKED_TAGS           64U
#define AFH_STARTUP_CONFIRM_DWELLS     2U
#define AFH_MAX_RECOVERY_PROBES        3U
#define AFH_RECOVERY_COOLDOWN_DWELLS   4U
#define AFH_PHASE_PERIOD_DEG           180.0f
#define AFH_PHASE_HALF_PERIOD_DEG      90.0f
#define AFH_MIN_PHASE_SLOPE_DEG_MHZ    2.0f
#define AFH_MIN_PREDICT_HOP_MHZ        0.50f
#define AFH_MAX_PREDICT_HOP_MHZ        1.50f
#define AFH_CHANGE_PHASE_TRIGGER_DEG   15.0f
#define AFH_CHANGE_CONFIRM_DWELLS      2U
#define AFH_COMMON_RSSI_CHANGE_DB      2.0f
#define AFH_CHANGE_NONE                0
#define AFH_CHANGE_RSSI_BETTER         1
#define AFH_CHANGE_PHASE               2
#define AFH_CHANGE_RSSI_WORSE          3
#define AFH_CHANGE_MAX_ATTEMPTS        2U
#define AFH_CHANGE_RETRY_COOLDOWN      2U

typedef enum {
    AFH_STATE_SURVEY = 0,
    AFH_STATE_LOCKED,
    AFH_STATE_PROBE
} AfhState_t;

typedef struct {
    unsigned int tag_hash;
    float rssi_sum;
    unsigned int rssi_count;
    float phase_reference;
    float phase_delta_sum;
    unsigned int phase_count;
} AfhTagSample_t;

static unsigned int g_current_region = REGION_CHINA_920;
static struct macops *g_macops_ptr = NULL;
static ChannelQuality_t g_channel_quality[HOPPING_ALGO_MAX_CHANNELS];

static unsigned char g_success_window[HOPPING_ALGO_MAX_CHANNELS];
static unsigned char g_window_count[HOPPING_ALGO_MAX_CHANNELS];
static unsigned char g_blacklist_ttl[HOPPING_ALGO_MAX_CHANNELS];
static unsigned int g_last_visit_sequence[HOPPING_ALGO_MAX_CHANNELS];
static unsigned int g_dwell_sequence = 0U;
static HoppingHistory_t g_hopping_history;
static HoppingAlgoParams_t g_hopping_params = {
    1.25f,
    AFH_RSSI_LOW_DEFAULT_DBM,
    0U,
    1U
};

static unsigned int g_observation_channel = HOPPING_ALGO_MAX_CHANNELS;
static unsigned int g_dwell_elapsed_ms = 0U;
static unsigned char g_dwell_success = 0U;
static AfhTagSample_t g_dwell_tags[AFH_MAX_TRACKED_TAGS];
static unsigned int g_dwell_tag_count = 0U;
static unsigned int g_channel_tag_coverage[HOPPING_ALGO_MAX_CHANNELS];
static unsigned char g_survey_visited[HOPPING_ALGO_MAX_CHANNELS];
static unsigned int g_survey_count = 0U;
static unsigned int g_survey_good_count = 0U;
static AfhTagSample_t g_locked_tag_profile[AFH_MAX_TRACKED_TAGS];
static unsigned int g_locked_tag_count = 0U;
static AfhTagSample_t g_locked_baseline_profile[AFH_MAX_TRACKED_TAGS];
static unsigned int g_locked_baseline_tag_count = 0U;
static AfhTagSample_t g_probe_tag_profile[AFH_MAX_TRACKED_TAGS];
static unsigned int g_probe_tag_count = 0U;
static AfhTagSample_t g_phase_anchor_profile[AFH_MAX_TRACKED_TAGS];
static unsigned int g_phase_anchor_tag_count = 0U;
static unsigned int g_phase_anchor_channel = HOPPING_ALGO_MAX_CHANNELS;
static float g_phase_slope_deg_per_mhz = 0.0f;
static unsigned int g_phase_slope_samples = 0U;

static AfhState_t g_afh_state = AFH_STATE_SURVEY;
static unsigned int g_locked_channel = HOPPING_ALGO_MAX_CHANNELS;
static float g_locked_baseline_rssi = 0.0f;
static unsigned int g_degraded_dwell_count = 0U;
static float g_degraded_rssi_sum = 0.0f;
static unsigned int g_fast_search_remaining = 0U;
static unsigned int g_bad_dwell_count = 0U;
static unsigned int g_probe_channel = HOPPING_ALGO_MAX_CHANNELS;
static unsigned int g_probe_dwell_count = 0U;
static unsigned int g_probe_good_count = 0U;
static float g_locked_reference_rssi = 0.0f;
static unsigned char g_probe_visited[HOPPING_ALGO_MAX_CHANNELS];
static unsigned int g_recovery_probe_count = 0U;
static unsigned int g_recovery_cooldown = 0U;
static float g_predicted_hop_mhz = 0.0f;
static float g_predicted_phase_shift = 0.0f;
static int g_predicted_direction = 0;
static unsigned int g_improved_dwell_count = 0U;
static unsigned int g_worsened_dwell_count = 0U;
static unsigned int g_changed_phase_dwell_count = 0U;
static float g_last_environment_phase_delta = 0.0f;
static int g_change_probe_active = 0;
static unsigned int g_change_attempt_count = 0U;

static void clear_hopping_history(void)
{
    unsigned int index;
    g_hopping_history.history_index = 0U;
    g_hopping_history.history_count = 0U;
    for (index = 0U; index < 8U; index++) {
        g_hopping_history.rssi_history[index] = 0.0f;
    }
}

static unsigned int hash_tag_data(const unsigned char *tag_data,
                                  unsigned int tag_bits)
{
    unsigned int hash = 2166136261U;
    unsigned int byte_count = tag_bits >> 3;
    unsigned int index;
    if ((tag_data == NULL) || (byte_count == 0U)) {
        return hash;
    }
    for (index = 0U; index < byte_count; index++) {
        hash ^= (unsigned int)tag_data[index];
        hash *= 16777619U;
    }
    return hash;
}

static float normalize_phase(float phase)
{
    while (phase >= AFH_PHASE_PERIOD_DEG) {
        phase -= AFH_PHASE_PERIOD_DEG;
    }
    while (phase < 0.0f) {
        phase += AFH_PHASE_PERIOD_DEG;
    }
    return phase;
}

static float circular_phase_difference(float phase, float reference)
{
    float difference = normalize_phase(phase) - normalize_phase(reference);
    if (difference > AFH_PHASE_HALF_PERIOD_DEG) {
        difference -= AFH_PHASE_PERIOD_DEG;
    } else if (difference < -AFH_PHASE_HALF_PERIOD_DEG) {
        difference += AFH_PHASE_PERIOD_DEG;
    }
    return difference;
}

static float decode_phase_degrees(unsigned int raw_phase)
{
    if (raw_phase <= 180U) {
        return (float)raw_phase;
    }
    return ((float)(raw_phase & 0x7FU) * AFH_PHASE_PERIOD_DEG) / 128.0f;
}

static void add_tag_sample(AfhTagSample_t *profile,
                           unsigned int *profile_count,
                           unsigned int tag_hash,
                           float rssi,
                           float phase,
                           int phase_valid)
{
    unsigned int index;
    if ((profile == NULL) || (profile_count == NULL)) {
        return;
    }
    for (index = 0U; index < *profile_count; index++) {
        if (profile[index].tag_hash == tag_hash) {
            if (rssi != 0.0f) {
                if (profile[index].rssi_count >= 64U) {
                    profile[index].rssi_sum *= 0.5f;
                    profile[index].rssi_count /= 2U;
                }
                profile[index].rssi_sum += rssi;
                profile[index].rssi_count++;
            }
            if (phase_valid != 0) {
                if (profile[index].phase_count == 0U) {
                    profile[index].phase_reference = normalize_phase(phase);
                    profile[index].phase_delta_sum = 0.0f;
                    profile[index].phase_count = 1U;
                } else {
                    if (profile[index].phase_count >= 64U) {
                        profile[index].phase_delta_sum *= 0.5f;
                        profile[index].phase_count /= 2U;
                    }
                    profile[index].phase_delta_sum +=
                        circular_phase_difference(
                            phase, profile[index].phase_reference);
                    profile[index].phase_count++;
                }
            }
            return;
        }
    }
    if (*profile_count >= AFH_MAX_TRACKED_TAGS) {
        return;
    }
    profile[*profile_count].tag_hash = tag_hash;
    profile[*profile_count].rssi_sum = (rssi != 0.0f) ? rssi : 0.0f;
    profile[*profile_count].rssi_count = (rssi != 0.0f) ? 1U : 0U;
    profile[*profile_count].phase_reference =
        (phase_valid != 0) ? normalize_phase(phase) : 0.0f;
    profile[*profile_count].phase_delta_sum = 0.0f;
    profile[*profile_count].phase_count = (phase_valid != 0) ? 1U : 0U;
    (*profile_count)++;
}

static float get_tag_sample_average(const AfhTagSample_t *sample)
{
    if ((sample == NULL) || (sample->rssi_count == 0U)) {
        return 0.0f;
    }
    return sample->rssi_sum / (float)sample->rssi_count;
}

static float get_tag_phase_average(const AfhTagSample_t *sample)
{
    if ((sample == NULL) || (sample->phase_count == 0U)) {
        return 0.0f;
    }
    return normalize_phase(
        sample->phase_reference +
        (sample->phase_delta_sum / (float)sample->phase_count));
}

static const AfhTagSample_t *find_tag_sample(
    const AfhTagSample_t *profile,
    unsigned int profile_count,
    unsigned int tag_hash)
{
    unsigned int index;
    for (index = 0U; index < profile_count; index++) {
        if (profile[index].tag_hash == tag_hash) {
            return &profile[index];
        }
    }
    return NULL;
}

static float get_profile_average(const AfhTagSample_t *profile,
                                 unsigned int profile_count)
{
    unsigned int index;
    unsigned int valid_count = 0U;
    float sum = 0.0f;
    for (index = 0U; index < profile_count; index++) {
        float average = get_tag_sample_average(&profile[index]);
        if (average != 0.0f) {
            sum += average;
            valid_count++;
        }
    }
    return (valid_count != 0U) ? (sum / (float)valid_count) : 0.0f;
}

static void merge_dwell_tag_profile(AfhTagSample_t *profile,
                                    unsigned int *profile_count)
{
    unsigned int index;
    for (index = 0U; index < g_dwell_tag_count; index++) {
        add_tag_sample(profile, profile_count,
                       g_dwell_tags[index].tag_hash,
                       get_tag_sample_average(&g_dwell_tags[index]),
                       get_tag_phase_average(&g_dwell_tags[index]),
                       g_dwell_tags[index].phase_count != 0U);
    }
}

static void copy_tag_profile(AfhTagSample_t *destination,
                             unsigned int *destination_count,
                             const AfhTagSample_t *source,
                             unsigned int source_count)
{
    unsigned int index;
    unsigned int count = source_count;
    if (count > AFH_MAX_TRACKED_TAGS) {
        count = AFH_MAX_TRACKED_TAGS;
    }
    for (index = 0U; index < count; index++) {
        destination[index] = source[index];
    }
    *destination_count = count;
}

static void sort_float_values(float *values, unsigned int count)
{
    unsigned int index;
    for (index = 1U; index < count; index++) {
        float value = values[index];
        unsigned int position = index;
        while ((position > 0U) && (values[position - 1U] > value)) {
            values[position] = values[position - 1U];
            position--;
        }
        values[position] = value;
    }
}

static float get_median(float *values, unsigned int count)
{
    if (count == 0U) {
        return 0.0f;
    }
    sort_float_values(values, count);
    if ((count & 1U) != 0U) {
        return values[count / 2U];
    }
    return (values[(count / 2U) - 1U] + values[count / 2U]) * 0.5f;
}

static unsigned int get_common_profile_metrics(
    const AfhTagSample_t *reference,
    unsigned int reference_count,
    const AfhTagSample_t *current,
    unsigned int current_count,
    float *rssi_delta_median,
    float *phase_delta_median)
{
    float rssi_deltas[AFH_MAX_TRACKED_TAGS];
    float phase_deltas[AFH_MAX_TRACKED_TAGS];
    unsigned int rssi_count = 0U;
    unsigned int phase_count = 0U;
    unsigned int index;
    for (index = 0U; index < current_count; index++) {
        const AfhTagSample_t *old_sample =
            find_tag_sample(reference, reference_count,
                            current[index].tag_hash);
        float old_rssi;
        float new_rssi;
        if (old_sample == NULL) {
            continue;
        }
        old_rssi = get_tag_sample_average(old_sample);
        new_rssi = get_tag_sample_average(&current[index]);
        if ((old_rssi != 0.0f) && (new_rssi != 0.0f)) {
            rssi_deltas[rssi_count++] = new_rssi - old_rssi;
        }
        if ((old_sample->phase_count != 0U) &&
            (current[index].phase_count != 0U)) {
            phase_deltas[phase_count++] = circular_phase_difference(
                get_tag_phase_average(&current[index]),
                get_tag_phase_average(old_sample));
        }
    }
    *rssi_delta_median = get_median(rssi_deltas, rssi_count);
    *phase_delta_median = get_median(phase_deltas, phase_count);
    return rssi_count;
}

static int refresh_china920_region(struct macops *themacops)
{
    unsigned int region;
    if ((themacops == NULL) ||
        (themacops->hostif.loc_rd_reg(HST_REGULATORY_REGION, &region) != 0)) {
        return -1;
    }
    if (region != REGION_CHINA_920) {
        return -1;
    }
    g_current_region = region;
    return 0;
}

static int read_channel_register(struct macops *themacops,
                                 unsigned int chan_idx,
                                 unsigned int address,
                                 unsigned int *value)
{
    int retval;
    if ((themacops == NULL) || (value == NULL) ||
        (chan_idx >= HOPPING_ALGO_MAX_CHANNELS)) {
        return -1;
    }
    retval = themacops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, chan_idx);
    if (retval != 0) {
        return retval;
    }
    return themacops->hostif.loc_rd_reg(address, value);
}

static float decode_channel_frequency(unsigned int pll_div_mult)
{
    unsigned int multiplier =
        HST_RFTC_FRQCH_DESC_PLLDIVMULT_GET_MULTRAT(pll_div_mult);
    unsigned int divider =
        HST_RFTC_FRQCH_DESC_PLLDIVMULT_GET_DIVRAT(pll_div_mult);
    if (divider == 0U) {
        return 0.0f;
    }
    return (12.0f * (float)multiplier) / (float)divider;
}

static float read_channel_frequency(struct macops *themacops,
                                    unsigned int chan_idx)
{
    unsigned int pll_div_mult;
    unsigned int restore_idx;
    float frequency = 0.0f;
    if ((themacops == NULL) || (chan_idx >= HOPPING_ALGO_MAX_CHANNELS)) {
        return 0.0f;
    }
    restore_idx = themacops->rftc.pll.NextFreqChan;
    if (read_channel_register(themacops, chan_idx,
                              HST_RFTC_FRQCH_DESC_PLLDIVMULT,
                              &pll_div_mult) == 0) {
        frequency = decode_channel_frequency(pll_div_mult);
    }
    if (themacops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, restore_idx) != 0) {
        return 0.0f;
    }
    return frequency;
}

static float absolute_float(float value)
{
    return (value < 0.0f) ? -value : value;
}

static void update_phase_frequency_model(unsigned int channel)
{
    float rssi_delta = 0.0f;
    float phase_delta = 0.0f;
    float old_frequency;
    float new_frequency;
    float frequency_delta;
    unsigned int common_count;
    if ((g_macops_ptr == NULL) ||
        (channel >= HOPPING_ALGO_MAX_CHANNELS) ||
        (g_dwell_tag_count == 0U)) {
        return;
    }
    if ((g_phase_anchor_channel < HOPPING_ALGO_MAX_CHANNELS) &&
        (g_phase_anchor_channel != channel) &&
        (g_phase_anchor_tag_count != 0U)) {
        common_count = get_common_profile_metrics(
            g_phase_anchor_profile, g_phase_anchor_tag_count,
            g_dwell_tags, g_dwell_tag_count,
            &rssi_delta, &phase_delta);
        old_frequency = read_channel_frequency(g_macops_ptr,
                                               g_phase_anchor_channel);
        new_frequency = read_channel_frequency(g_macops_ptr, channel);
        frequency_delta = new_frequency - old_frequency;
        if ((common_count != 0U) &&
            (absolute_float(phase_delta) >= 1.0f) &&
            (absolute_float(frequency_delta) >= 0.20f)) {
            float slope = phase_delta / frequency_delta;
            if (absolute_float(slope) >= AFH_MIN_PHASE_SLOPE_DEG_MHZ) {
                if (g_phase_slope_samples == 0U) {
                    g_phase_slope_deg_per_mhz = slope;
                } else {
                    g_phase_slope_deg_per_mhz =
                        (g_phase_slope_deg_per_mhz * 0.75f) +
                        (slope * 0.25f);
                }
                if (g_phase_slope_samples < 255U) {
                    g_phase_slope_samples++;
                }
            }
        }
    }
    copy_tag_profile(g_phase_anchor_profile,
                     &g_phase_anchor_tag_count,
                     g_dwell_tags, g_dwell_tag_count);
    g_phase_anchor_channel = channel;
}

static void append_success_window(unsigned int chan_idx, int success)
{
    if (chan_idx >= HOPPING_ALGO_MAX_CHANNELS) {
        return;
    }
    g_success_window[chan_idx] =
        (unsigned char)(((unsigned int)g_success_window[chan_idx] << 1) &
                        AFH_WINDOW_MASK);
    if (success != 0) {
        g_success_window[chan_idx] |= 1U;
    }
    if (g_window_count[chan_idx] < AFH_WINDOW_SIZE) {
        g_window_count[chan_idx]++;
    }
}

static unsigned int count_success_bits(unsigned char value)
{
    unsigned int count = 0U;
    while (value != 0U) {
        count += value & 1U;
        value >>= 1;
    }
    return count;
}

static unsigned int get_window_success_rate(unsigned int chan_idx)
{
    unsigned int successes;
    if ((chan_idx >= HOPPING_ALGO_MAX_CHANNELS) ||
        (g_window_count[chan_idx] == 0U)) {
        return 0U;
    }
    successes = count_success_bits(g_success_window[chan_idx]);
    return (successes * 100U) / g_window_count[chan_idx];
}

static void record_channel_quality(unsigned int chan_idx,
                                   int success,
                                   float rssi)
{
    ChannelQuality_t *quality;
    unsigned int total;
    unsigned int timestamp = 0U;
    if (chan_idx >= HOPPING_ALGO_MAX_CHANNELS) {
        return;
    }
    quality = &g_channel_quality[chan_idx];
    total = quality->success_count + quality->fail_count;
    if (total >= AFH_COUNTER_DECAY_THRESHOLD) {
        quality->success_count = (quality->success_count + 1U) / 2U;
        quality->fail_count = (quality->fail_count + 1U) / 2U;
    }
    if (success != 0) {
        quality->success_count++;
        if (rssi != 0.0f) {
            if (quality->avg_rssi == 0.0f) {
                quality->avg_rssi = rssi;
            } else {
                quality->avg_rssi = ((quality->avg_rssi * 7.0f) + rssi) / 8.0f;
            }
            g_hopping_history.rssi_history[g_hopping_history.history_index] = rssi;
            g_hopping_history.history_index =
                (unsigned char)((g_hopping_history.history_index + 1U) % 8U);
            if (g_hopping_history.history_count < 8U) {
                g_hopping_history.history_count++;
            }
        }
    } else {
        quality->fail_count++;
    }
    if ((g_macops_ptr != NULL) &&
        (g_macops_ptr->cpu.get_msctr != NULL) &&
        (g_macops_ptr->cpu.get_msctr(&timestamp) == 0)) {
        quality->last_update_time = timestamp;
    }
}

static void begin_dwell(unsigned int chan_idx)
{
    g_observation_channel = chan_idx;
    g_dwell_elapsed_ms = 0U;
    g_dwell_success = 0U;
    g_dwell_tag_count = 0U;
}

static void finalize_dwell(unsigned int chan_idx,
                           int *success,
                           float *average_rssi)
{
    int dwell_success = 0;
    float dwell_rssi = 0.0f;
    if ((chan_idx < HOPPING_ALGO_MAX_CHANNELS) &&
        (g_observation_channel == chan_idx) &&
        (g_dwell_success != 0U)) {
        dwell_success = 1;
        dwell_rssi = get_profile_average(g_dwell_tags,
                                         g_dwell_tag_count);
    }
    if (chan_idx < HOPPING_ALGO_MAX_CHANNELS) {
        record_channel_quality(chan_idx, dwell_success, dwell_rssi);
        append_success_window(chan_idx, dwell_success);
        g_channel_tag_coverage[chan_idx] =
            (g_observation_channel == chan_idx) ? g_dwell_tag_count : 0U;
        g_dwell_sequence++;
        g_last_visit_sequence[chan_idx] = g_dwell_sequence;
    }
    *success = dwell_success;
    *average_rssi = dwell_rssi;
}
static int is_bad_dwell(int success)
{
    /* 锁定后只做信道间相对RSSI比较，单次RSSI波动不触发重扫。 */
    return success == 0;
}

static void decay_blacklist(void)
{
    unsigned int chan_idx;
    for (chan_idx = 0U; chan_idx < HOPPING_ALGO_MAX_CHANNELS; chan_idx++) {
        if (g_blacklist_ttl[chan_idx] != 0U) {
            g_blacklist_ttl[chan_idx]--;
        }
    }
}

static void blacklist_channel(unsigned int chan_idx)
{
    unsigned int index;
    unsigned int used = 0U;
    unsigned int replace_idx = HOPPING_ALGO_MAX_CHANNELS;
    unsigned int smallest_ttl = AFH_BLACKLIST_TTL + 1U;

    if (chan_idx >= HOPPING_ALGO_MAX_CHANNELS) {
        return;
    }
    if (g_blacklist_ttl[chan_idx] != 0U) {
        g_blacklist_ttl[chan_idx] = AFH_BLACKLIST_TTL;
        return;
    }
    for (index = 0U; index < HOPPING_ALGO_MAX_CHANNELS; index++) {
        if (g_blacklist_ttl[index] != 0U) {
            used++;
            if (g_blacklist_ttl[index] < smallest_ttl) {
                smallest_ttl = g_blacklist_ttl[index];
                replace_idx = index;
            }
        }
    }
    if ((used >= AFH_BLACKLIST_SIZE) &&
        (replace_idx < HOPPING_ALGO_MAX_CHANNELS)) {
        g_blacklist_ttl[replace_idx] = 0U;
    }
    g_blacklist_ttl[chan_idx] = AFH_BLACKLIST_TTL;
}

static int select_oldest_probe_channel(unsigned int locked_idx,
                                       int ignore_blacklist,
                                       unsigned int *target_idx)
{
    unsigned int index;
    unsigned int best_idx = HOPPING_ALGO_MAX_CHANNELS;
    unsigned int oldest_age = 0U;

    for (index = 0U; index < HOPPING_ALGO_MAX_CHANNELS; index++) {
        unsigned int age;
        if ((g_channel_quality[index].enabled == 0U) ||
            (index == locked_idx) ||
            (g_probe_visited[index] != 0U) ||
            ((ignore_blacklist == 0) &&
             (g_blacklist_ttl[index] != 0U))) {
            continue;
        }
        age = g_dwell_sequence - g_last_visit_sequence[index];
        if ((best_idx >= HOPPING_ALGO_MAX_CHANNELS) ||
            (age > oldest_age)) {
            best_idx = index;
            oldest_age = age;
        }
    }
    if (best_idx < HOPPING_ALGO_MAX_CHANNELS) {
        *target_idx = best_idx;
        return 0;
    }
    return -1;
}

static int select_probe_channel(unsigned int locked_idx,
                                unsigned int *target_idx)
{
    float locked_frequency;
    float target_frequency;
    unsigned int index;
    unsigned int best_idx = HOPPING_ALGO_MAX_CHANNELS;
    float best_error = 1000.0f;

    decay_blacklist();
    if ((g_macops_ptr != NULL) &&
        (g_recovery_probe_count < 2U) &&
        (g_predicted_hop_mhz > 0.0f) &&
        (g_predicted_direction != 0)) {
        int direction = (g_recovery_probe_count == 0U) ?
                        g_predicted_direction : -g_predicted_direction;
        locked_frequency = read_channel_frequency(g_macops_ptr, locked_idx);
        target_frequency = locked_frequency +
                           ((float)direction * g_predicted_hop_mhz);
        for (index = 0U; index < HOPPING_ALGO_MAX_CHANNELS; index++) {
            float frequency;
            float error;
            if ((index == locked_idx) ||
                (g_channel_quality[index].enabled == 0U) ||
                (g_probe_visited[index] != 0U) ||
                (g_blacklist_ttl[index] != 0U)) {
                continue;
            }
            frequency = read_channel_frequency(g_macops_ptr, index);
            error = absolute_float(frequency - target_frequency);
            if ((best_idx >= HOPPING_ALGO_MAX_CHANNELS) ||
                (error < best_error)) {
                best_idx = index;
                best_error = error;
            }
        }
        if (best_idx < HOPPING_ALGO_MAX_CHANNELS) {
            *target_idx = best_idx;
            g_probe_visited[best_idx] = 1U;
            g_recovery_probe_count++;
            return 0;
        }
    }
    if (select_oldest_probe_channel(locked_idx, 0, target_idx) != 0) {
        if (select_oldest_probe_channel(locked_idx, 1, target_idx) != 0) {
            return -1;
        }
    }
    g_probe_visited[*target_idx] = 1U;
    g_recovery_probe_count++;
    return 0;
}

static void prepare_recovery_prediction(unsigned int locked_idx,
                                        float degraded_reference)
{
    float phase_shift = 0.0f;
    float rssi_delta = 0.0f;
    float rssi_drop = g_locked_baseline_rssi - degraded_reference;
    float hop_mhz;
    float current_frequency = 0.0f;
    unsigned int common_count;
    unsigned int index;

    if (rssi_drop >= 8.0f) {
        hop_mhz = 1.50f;
    } else if (rssi_drop >= 5.0f) {
        hop_mhz = 1.25f;
    } else {
        hop_mhz = 0.75f;
    }
    common_count = get_common_profile_metrics(
        g_locked_baseline_profile, g_locked_baseline_tag_count,
        g_dwell_tags, g_dwell_tag_count,
        &rssi_delta, &phase_shift);
    g_predicted_phase_shift = phase_shift;
    g_predicted_direction = 0;
    if ((common_count != 0U) &&
        (g_phase_slope_samples != 0U) &&
        (absolute_float(g_phase_slope_deg_per_mhz) >=
         AFH_MIN_PHASE_SLOPE_DEG_MHZ) &&
        (absolute_float(phase_shift) >= 2.0f)) {
        float phase_hop = -phase_shift / g_phase_slope_deg_per_mhz;
        g_predicted_direction = (phase_hop >= 0.0f) ? 1 : -1;
        phase_hop = absolute_float(phase_hop);
        if (phase_hop > hop_mhz) {
            hop_mhz = phase_hop;
        }
    }
    if (hop_mhz < AFH_MIN_PREDICT_HOP_MHZ) {
        hop_mhz = AFH_MIN_PREDICT_HOP_MHZ;
    } else if (hop_mhz > AFH_MAX_PREDICT_HOP_MHZ) {
        hop_mhz = AFH_MAX_PREDICT_HOP_MHZ;
    }
    if (g_predicted_direction == 0) {
        if (g_macops_ptr != NULL) {
            current_frequency = read_channel_frequency(g_macops_ptr,
                                                       locked_idx);
        }
        g_predicted_direction =
            (current_frequency < AFH_BAND_MIDPOINT_MHZ) ? 1 : -1;
    }
    g_predicted_hop_mhz = hop_mhz;
    g_recovery_probe_count = 0U;
    for (index = 0U; index < HOPPING_ALGO_MAX_CHANNELS; index++) {
        g_probe_visited[index] = 0U;
    }
    if (locked_idx < HOPPING_ALGO_MAX_CHANNELS) {
        g_probe_visited[locked_idx] = 1U;
    }
}

static int detect_environment_change(int dwell_success, float dwell_rssi)
{
    float rssi_delta = 0.0f;
    float phase_delta = 0.0f;
    unsigned int common_tags;
    if ((dwell_success == 0) ||
        (g_recovery_cooldown != 0U) ||
        (g_locked_baseline_rssi == 0.0f) ||
        (g_locked_baseline_tag_count == 0U)) {
        return AFH_CHANGE_NONE;
    }
    common_tags = get_common_profile_metrics(
        g_locked_baseline_profile, g_locked_baseline_tag_count,
        g_dwell_tags, g_dwell_tag_count,
        &rssi_delta, &phase_delta);
    g_last_environment_phase_delta = phase_delta;
    if (common_tags == 0U) {
        rssi_delta = dwell_rssi - g_locked_baseline_rssi;
    }
    if (rssi_delta >= AFH_COMMON_RSSI_CHANGE_DB) {
        g_improved_dwell_count++;
        g_worsened_dwell_count = 0U;
    } else if (rssi_delta <= -AFH_COMMON_RSSI_CHANGE_DB) {
        g_worsened_dwell_count++;
        g_improved_dwell_count = 0U;
    } else {
        g_improved_dwell_count = 0U;
        g_worsened_dwell_count = 0U;
    }
    if ((common_tags != 0U) &&
        (absolute_float(phase_delta) >= AFH_CHANGE_PHASE_TRIGGER_DEG)) {
        g_changed_phase_dwell_count++;
    } else {
        g_changed_phase_dwell_count = 0U;
    }
    if (g_improved_dwell_count >= AFH_CHANGE_CONFIRM_DWELLS) {
        g_improved_dwell_count = 0U;
        g_worsened_dwell_count = 0U;
        g_changed_phase_dwell_count = 0U;
        return AFH_CHANGE_RSSI_BETTER;
    }
    if (g_worsened_dwell_count >= AFH_CHANGE_CONFIRM_DWELLS) {
        g_improved_dwell_count = 0U;
        g_worsened_dwell_count = 0U;
        g_changed_phase_dwell_count = 0U;
        return AFH_CHANGE_RSSI_WORSE;
    }
    if (g_changed_phase_dwell_count >= AFH_CHANGE_CONFIRM_DWELLS) {
        g_improved_dwell_count = 0U;
        g_worsened_dwell_count = 0U;
        g_changed_phase_dwell_count = 0U;
        return AFH_CHANGE_PHASE;
    }
    return AFH_CHANGE_NONE;
}

static void reset_survey_state(void)
{
    unsigned int index;
    g_survey_count = 0U;
    g_survey_good_count = 0U;
    for (index = 0U; index < HOPPING_ALGO_MAX_CHANNELS; index++) {
        g_survey_visited[index] = 0U;
    }
}

static int select_next_survey_channel(unsigned int current_idx,
                                      unsigned int *target_idx)
{
    unsigned int offset;
    for (offset = 1U; offset <= HOPPING_ALGO_MAX_CHANNELS; offset++) {
        unsigned int index =
            (current_idx + offset) % HOPPING_ALGO_MAX_CHANNELS;
        if ((g_channel_quality[index].enabled != 0U) &&
            (g_survey_visited[index] == 0U)) {
            *target_idx = index;
            return 0;
        }
    }
    return -1;
}

static int start_relative_survey(unsigned int current_idx,
                                 unsigned int *target_idx)
{
    reset_survey_state();
    g_afh_state = AFH_STATE_SURVEY;
    return select_next_survey_channel(current_idx, target_idx);
}
static void enter_locked(unsigned int channel)
{
    g_afh_state = AFH_STATE_LOCKED;
    g_locked_channel = channel;
    g_bad_dwell_count = 0U;
    g_degraded_dwell_count = 0U;
    g_degraded_rssi_sum = 0.0f;
    g_fast_search_remaining = 0U;
    g_locked_tag_count = 0U;
    g_locked_baseline_tag_count = 0U;
    g_recovery_cooldown = 0U;
    g_improved_dwell_count = 0U;
    g_worsened_dwell_count = 0U;
    g_changed_phase_dwell_count = 0U;
    g_change_probe_active = 0;
    g_change_attempt_count = 0U;
    /* Establish the health baseline from the first full locked dwell. */
    g_locked_baseline_rssi = 0.0f;
    if (channel < HOPPING_ALGO_MAX_CHANNELS) {
        g_success_window[channel] = 0U;
        g_window_count[channel] = 0U;
    }
}

static void begin_probe_candidate(unsigned int channel)
{
    g_afh_state = AFH_STATE_PROBE;
    g_probe_channel = channel;
    g_probe_dwell_count = 0U;
    g_probe_good_count = 0U;
    g_probe_tag_count = 0U;
}

static void enter_probe(unsigned int channel, float reference_rssi)
{
    begin_probe_candidate(channel);
    g_locked_tag_count = 0U;
    merge_dwell_tag_profile(g_locked_tag_profile,
                            &g_locked_tag_count);
    g_locked_reference_rssi = reference_rssi;
    if (g_locked_reference_rssi == 0.0f) {
        g_locked_reference_rssi =
            get_profile_average(g_locked_tag_profile, g_locked_tag_count);
    }
    if ((g_locked_reference_rssi == 0.0f) &&
        (g_locked_channel < HOPPING_ALGO_MAX_CHANNELS)) {
        g_locked_reference_rssi =
            g_channel_quality[g_locked_channel].avg_rssi;
    }
}
static const char *get_state_name(AfhState_t state)
{
    switch (state) {
    case AFH_STATE_SURVEY: return "SURVEY";
    case AFH_STATE_LOCKED: return "LOCKED";
    case AFH_STATE_PROBE: return "PROBE";
    default: return "UNKNOWN";
    }
}

void hopping_algo_init_ex(unsigned int region, struct macops *macops)
{
    g_current_region = region;
    g_macops_ptr = macops;
    reset_channel_quality_stats();
    UART_Printf(UART_DBG,
                "\r\n[AFH] UART2 ready baud=115200 region=%u\r\n",
                region);
    SEGGER_RTT_printf(
        0,
        "\r\n[AFH] UART2+RTT ready baud=115200 region=%u\r\n",
        region);
}

void hopping_algo_init(unsigned int region)
{
    hopping_algo_init_ex(region, NULL);
}

int adaptive_hop_frequency(struct macops *themacops, unsigned int *pNextChan)
{
    unsigned int curr_idx;
    unsigned int chan_idx;
    unsigned int cfg_value;
    unsigned int enabled_count = 0U;
    unsigned int next_idx;
    int dwell_success;
    float dwell_rssi;
    int poor;
    int environment_change = AFH_CHANGE_NONE;
    int retval;
    const char *action = "STAY";

    if ((themacops == NULL) || (pNextChan == NULL) ||
        (refresh_china920_region(themacops) != 0)) {
        return -1;
    }
    curr_idx = themacops->rftc.pll.NextFreqChan;
    if (curr_idx >= HOPPING_ALGO_MAX_CHANNELS) {
        return -1;
    }
    *pNextChan = curr_idx;

    for (chan_idx = 0U; chan_idx < HOPPING_ALGO_MAX_CHANNELS; chan_idx++) {
        g_channel_quality[chan_idx].enabled = 0U;
        retval = read_channel_register(themacops, chan_idx,
                                       HST_RFTC_FRQCH_CFG, &cfg_value);
        if (retval != 0) {
            (void)themacops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, curr_idx);
            return -1;
        }
        if (HST_RFTC_FRQCH_CFG_IS_ENABLED(cfg_value)) {
            g_channel_quality[chan_idx].enabled = 1U;
            enabled_count++;
        }
    }
    if (enabled_count == 0U) {
        (void)themacops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, curr_idx);
        return -1;
    }
    finalize_dwell(curr_idx, &dwell_success, &dwell_rssi);
    if ((g_afh_state == AFH_STATE_SURVEY) && (dwell_success != 0)) {
        update_phase_frequency_model(curr_idx);
    }
    next_idx = curr_idx;
    poor = is_bad_dwell(dwell_success);

    if ((g_afh_state == AFH_STATE_LOCKED) &&
        ((g_locked_channel >= HOPPING_ALGO_MAX_CHANNELS) ||
         (g_channel_quality[g_locked_channel].enabled == 0U))) {
        reset_survey_state();
        g_afh_state = AFH_STATE_SURVEY;
    }
    if ((g_afh_state != AFH_STATE_PROBE) &&
        (g_channel_quality[curr_idx].enabled == 0U)) {
        reset_survey_state();
        g_afh_state = AFH_STATE_SURVEY;
    }

    switch (g_afh_state) {
    case AFH_STATE_SURVEY:
        if (dwell_success != 0) {
            g_survey_good_count++;
            next_idx = curr_idx;
            if (g_survey_good_count >= AFH_STARTUP_CONFIRM_DWELLS) {
                enter_locked(curr_idx);
                action = "STARTUP_LOCK";
                UART_Printf(
                    UART_DBG,
                    "[AFH][STARTUP_LOCK] ch=%u rssi=%d tags=%u\r\n",
                    curr_idx, (int)dwell_rssi, g_dwell_tag_count);
                SEGGER_RTT_printf(
                    0,
                    "[AFH][STARTUP_LOCK] ch=%u rssi=%d tags=%u\r\n",
                    curr_idx, (int)dwell_rssi, g_dwell_tag_count);
            } else {
                action = "STARTUP_CONFIRM";
            }
        } else {
            g_survey_good_count = 0U;
            if ((g_channel_quality[curr_idx].enabled != 0U) &&
                (g_survey_visited[curr_idx] == 0U)) {
                g_survey_visited[curr_idx] = 1U;
                g_survey_count++;
            }
            if (select_next_survey_channel(curr_idx, &next_idx) == 0) {
                action = "STARTUP_NEXT";
            } else {
                reset_survey_state();
                if (select_next_survey_channel(curr_idx, &next_idx) == 0) {
                    action = "STARTUP_RETRY";
                }
            }
        }
        break;

    case AFH_STATE_LOCKED:
        if (curr_idx != g_locked_channel) {
            if (start_relative_survey(curr_idx, &next_idx) == 0) {
                action = "RESURVEY";
            }
            break;
        }
        merge_dwell_tag_profile(g_locked_tag_profile,
                                &g_locked_tag_count);
        environment_change = detect_environment_change(dwell_success,
                                                       dwell_rssi);
        if (g_recovery_cooldown != 0U) {
            g_recovery_cooldown--;
        }
        if (poor) {
            g_bad_dwell_count++;
            g_degraded_dwell_count = 0U;
            g_degraded_rssi_sum = 0.0f;
        } else {
            g_bad_dwell_count = 0U;
            if (g_locked_baseline_rssi == 0.0f) {
                g_locked_baseline_rssi = dwell_rssi;
                copy_tag_profile(g_locked_baseline_profile,
                                 &g_locked_baseline_tag_count,
                                 g_dwell_tags, g_dwell_tag_count);
            }
            if ((dwell_rssi != 0.0f) &&
                (dwell_rssi <=
                 (g_locked_baseline_rssi - AFH_DEGRADE_TRIGGER_DB))) {
                g_degraded_dwell_count++;
                g_degraded_rssi_sum += dwell_rssi;
            } else {
                g_degraded_dwell_count = 0U;
                g_degraded_rssi_sum = 0.0f;
                if ((g_recovery_cooldown == 0U) &&
                    (environment_change == AFH_CHANGE_NONE) &&
                    (g_change_attempt_count == 0U) &&
                    (g_improved_dwell_count == 0U) &&
                    (g_worsened_dwell_count == 0U) &&
                    (g_changed_phase_dwell_count == 0U)) {
                    merge_dwell_tag_profile(g_locked_baseline_profile,
                                            &g_locked_baseline_tag_count);
                    if (dwell_rssi > g_locked_baseline_rssi) {
                        g_locked_baseline_rssi =
                            (g_locked_baseline_rssi * 0.875f) +
                            (dwell_rssi * 0.125f);
                    }
                }
            }
        }
        if ((g_recovery_cooldown == 0U) &&
            (g_bad_dwell_count >= AFH_UNLOCK_BAD_DWELLS)) {
            g_fast_search_remaining = AFH_MAX_RECOVERY_PROBES;
            g_change_attempt_count = 0U;
            blacklist_channel(curr_idx);
            prepare_recovery_prediction(curr_idx,
                                        g_locked_baseline_rssi - 8.0f);
            if (select_probe_channel(g_locked_channel, &next_idx) == 0) {
                enter_probe(next_idx, g_locked_baseline_rssi - 8.0f);
                action = "NO_TAG_SEARCH";
            }
        } else if ((g_recovery_cooldown == 0U) && (!poor) &&
                   (g_degraded_dwell_count >= AFH_DEGRADE_DWELLS)) {
            float degraded_reference =
                g_degraded_rssi_sum /
                (float)g_degraded_dwell_count;
            g_fast_search_remaining = AFH_MAX_RECOVERY_PROBES;
            g_change_attempt_count = 0U;
            blacklist_channel(curr_idx);
            prepare_recovery_prediction(curr_idx, degraded_reference);
            UART_Printf(
                UART_DBG,
                "[AFH][DEGRADE] ch=%u baseline10=%d current10=%d ref10=%d phase10=%d slope10=%d hop100=%d dir=%d\r\n",
                curr_idx, (int)(g_locked_baseline_rssi * 10.0f),
                (int)(dwell_rssi * 10.0f),
                (int)(degraded_reference * 10.0f),
                (int)(g_predicted_phase_shift * 10.0f),
                (int)(g_phase_slope_deg_per_mhz * 10.0f),
                (int)(g_predicted_hop_mhz * 100.0f),
                g_predicted_direction);
            SEGGER_RTT_printf(
                0,
                "[AFH][DEGRADE] ch=%u baseline10=%d current10=%d ref10=%d phase10=%d slope10=%d hop100=%d dir=%d\r\n",
                curr_idx, (int)(g_locked_baseline_rssi * 10.0f),
                (int)(dwell_rssi * 10.0f),
                (int)(degraded_reference * 10.0f),
                (int)(g_predicted_phase_shift * 10.0f),
                (int)(g_phase_slope_deg_per_mhz * 10.0f),
                (int)(g_predicted_hop_mhz * 100.0f),
                g_predicted_direction);
            if ((g_fast_search_remaining != 0U) &&
                (select_probe_channel(g_locked_channel, &next_idx) == 0)) {
                enter_probe(next_idx, degraded_reference);
                action = "DEGRADE_SEARCH";
            } else {
                g_locked_baseline_rssi = degraded_reference;
                g_degraded_dwell_count = 0U;
                g_degraded_rssi_sum = 0.0f;
                g_recovery_cooldown = AFH_RECOVERY_COOLDOWN_DWELLS;
                action = "DEGRADE_NO_CANDIDATE";
            }
        } else if ((g_recovery_cooldown == 0U) && (!poor) &&
                   (environment_change != AFH_CHANGE_NONE)) {
            g_fast_search_remaining =
                (environment_change == AFH_CHANGE_RSSI_WORSE) ?
                AFH_MAX_RECOVERY_PROBES : 1U;
            if (environment_change == AFH_CHANGE_RSSI_WORSE) {
                g_change_attempt_count = 0U;
                blacklist_channel(curr_idx);
            }
            prepare_recovery_prediction(curr_idx, dwell_rssi);
            if ((environment_change != AFH_CHANGE_RSSI_WORSE) &&
                ((g_change_attempt_count & 1U) != 0U)) {
                g_predicted_direction = -g_predicted_direction;
            }
            if (select_probe_channel(g_locked_channel, &next_idx) == 0) {
                g_change_probe_active =
                    environment_change != AFH_CHANGE_RSSI_WORSE;
                enter_probe(next_idx, dwell_rssi);
                UART_Printf(
                    UART_DBG,
                    "[AFH][CHANGE] ch=%u target=%u reason=%s rssi10=%d baseline10=%d phase10=%d hop100=%d dir=%d\r\n",
                    curr_idx, next_idx,
                    (environment_change == AFH_CHANGE_RSSI_BETTER) ?
                    "RSSI_UP" :
                    ((environment_change == AFH_CHANGE_RSSI_WORSE) ?
                     "RSSI_DOWN" : "PHASE"),
                    (int)(dwell_rssi * 10.0f),
                    (int)(g_locked_baseline_rssi * 10.0f),
                    (int)(g_last_environment_phase_delta * 10.0f),
                    (int)(g_predicted_hop_mhz * 100.0f),
                    g_predicted_direction);
                SEGGER_RTT_printf(
                    0,
                    "[AFH][CHANGE] ch=%u target=%u reason=%s rssi10=%d baseline10=%d phase10=%d hop100=%d dir=%d\r\n",
                    curr_idx, next_idx,
                    (environment_change == AFH_CHANGE_RSSI_BETTER) ?
                    "RSSI_UP" :
                    ((environment_change == AFH_CHANGE_RSSI_WORSE) ?
                     "RSSI_DOWN" : "PHASE"),
                    (int)(dwell_rssi * 10.0f),
                    (int)(g_locked_baseline_rssi * 10.0f),
                    (int)(g_last_environment_phase_delta * 10.0f),
                    (int)(g_predicted_hop_mhz * 100.0f),
                    g_predicted_direction);
                action = "CHANGE_SEARCH";
            } else {
                g_locked_baseline_rssi = dwell_rssi;
                copy_tag_profile(g_locked_baseline_profile,
                                 &g_locked_baseline_tag_count,
                                 g_dwell_tags, g_dwell_tag_count);
                g_recovery_cooldown = AFH_RECOVERY_COOLDOWN_DWELLS;
                action = "CHANGE_NO_CANDIDATE";
            }
        } else if (poor) {
            action = "LOCK_GRACE";
        }
        break;

    case AFH_STATE_PROBE:
        if ((curr_idx != g_probe_channel) ||
            (g_channel_quality[curr_idx].enabled == 0U)) {
            if ((g_locked_channel < HOPPING_ALGO_MAX_CHANNELS) &&
                (g_channel_quality[g_locked_channel].enabled != 0U)) {
                next_idx = g_locked_channel;
                g_afh_state = AFH_STATE_LOCKED;
                g_fast_search_remaining = 0U;
                g_degraded_dwell_count = 0U;
                g_degraded_rssi_sum = 0.0f;
                g_locked_baseline_rssi = g_locked_reference_rssi;
                action = "SEARCH_ABORT_RETURN";
            } else if (start_relative_survey(curr_idx, &next_idx) == 0) {
                action = "RESURVEY";
            }
            break;
        }
        merge_dwell_tag_profile(g_probe_tag_profile,
                                &g_probe_tag_count);
        g_probe_dwell_count++;
        if (dwell_success != 0) {
            g_probe_good_count++;
        }
        {
            float probe_average =
                get_profile_average(g_probe_tag_profile,
                                    g_probe_tag_count);
            float common_rssi_delta = 0.0f;
            float common_phase_delta = 0.0f;
            unsigned int common_tags = get_common_profile_metrics(
                g_locked_tag_profile, g_locked_tag_count,
                g_probe_tag_profile, g_probe_tag_count,
                &common_rssi_delta, &common_phase_delta);
            unsigned int minimum_coverage =
                (g_locked_tag_count > 1U) ?
                ((g_locked_tag_count + 1U) / 2U) : 1U;
            int coverage_ok = g_probe_tag_count >= minimum_coverage;
            int first_probe_failed =
                (g_probe_dwell_count == 1U) &&
                (dwell_success == 0);
            int probe_finished =
                first_probe_failed ||
                (g_probe_dwell_count >= AFH_PROBE_DWELLS);
            int better =
                (g_probe_good_count != 0U) &&
                (common_tags != 0U) &&
                (coverage_ok != 0) &&
                (common_rssi_delta >= AFH_PROBE_RSSI_ADVANTAGE_DB);

            if (probe_finished == 0) {
                action = "PROBE_CONFIRM";
                break;
            }
            UART_Printf(
                UART_DBG,
                "[AFH][PROBE] ch=%u avg=%d ref=%d common_delta10=%d phase10=%d common=%u tags=%u coverage=%d try=%u better=%d\r\n",
                g_probe_channel, (int)probe_average,
                (int)g_locked_reference_rssi,
                (int)(common_rssi_delta * 10.0f),
                (int)(common_phase_delta * 10.0f), common_tags,
                g_probe_tag_count, coverage_ok,
                g_recovery_probe_count, better);
            SEGGER_RTT_printf(
                0,
                "[AFH][PROBE] ch=%u avg=%d ref=%d common_delta10=%d phase10=%d common=%u tags=%u coverage=%d try=%u better=%d\r\n",
                g_probe_channel, (int)probe_average,
                (int)g_locked_reference_rssi,
                (int)(common_rssi_delta * 10.0f),
                (int)(common_phase_delta * 10.0f), common_tags,
                g_probe_tag_count, coverage_ok,
                g_recovery_probe_count, better);
            if (better != 0) {
                unsigned int copy_index;
                update_phase_frequency_model(g_probe_channel);
                enter_locked(g_probe_channel);
                g_change_probe_active = 0;
                for (copy_index = 0U;
                     copy_index < g_probe_tag_count;
                     copy_index++) {
                    g_locked_tag_profile[copy_index] =
                        g_probe_tag_profile[copy_index];
                }
                g_locked_tag_count = g_probe_tag_count;
                next_idx = g_probe_channel;
                action = "MIGRATE";
            } else {
                blacklist_channel(g_probe_channel);
                if (g_fast_search_remaining != 0U) {
                    g_fast_search_remaining--;
                }
                if ((g_change_probe_active == 0) &&
                    (g_fast_search_remaining != 0U)) {
                    float iterative_reference = probe_average;
                    if (g_probe_good_count != 0U) {
                        update_phase_frequency_model(g_probe_channel);
                    } else {
                        iterative_reference =
                            g_locked_reference_rssi - 8.0f;
                    }
                    /*
                     * Recalculate from the frequency that was just measured.
                     * The original locked channel stays excluded during this
                     * recovery chain, so the search never bounces back merely
                     * to make another comparison.
                     */
                    prepare_recovery_prediction(g_probe_channel,
                                                iterative_reference);
                    if (g_locked_channel < HOPPING_ALGO_MAX_CHANNELS) {
                        g_probe_visited[g_locked_channel] = 1U;
                    }
                    if (select_probe_channel(g_probe_channel,
                                             &next_idx) == 0) {
                        begin_probe_candidate(next_idx);
                        action = first_probe_failed ?
                                 "ITERATE_NEXT_EARLY" :
                                 "ITERATE_NEXT";
                        break;
                    }
                }
                if ((g_change_probe_active == 0) &&
                    (g_probe_good_count != 0U)) {
                    unsigned int copy_index;
                    update_phase_frequency_model(g_probe_channel);
                    enter_locked(g_probe_channel);
                    for (copy_index = 0U;
                         copy_index < g_probe_tag_count;
                         copy_index++) {
                        g_locked_tag_profile[copy_index] =
                            g_probe_tag_profile[copy_index];
                        g_locked_baseline_profile[copy_index] =
                            g_probe_tag_profile[copy_index];
                    }
                    g_locked_tag_count = g_probe_tag_count;
                    g_locked_baseline_tag_count = g_probe_tag_count;
                    g_locked_baseline_rssi = probe_average;
                    g_recovery_cooldown = AFH_RECOVERY_COOLDOWN_DWELLS;
                    next_idx = g_probe_channel;
                    action = "MAX_HOP_LOCK";
                } else if ((g_locked_channel < HOPPING_ALGO_MAX_CHANNELS) &&
                           (g_channel_quality[g_locked_channel].enabled != 0U)) {
                    next_idx = g_locked_channel;
                    g_afh_state = AFH_STATE_LOCKED;
                    g_fast_search_remaining = 0U;
                    g_bad_dwell_count = 0U;
                    g_degraded_dwell_count = 0U;
                    g_degraded_rssi_sum = 0.0f;
                    if (g_change_probe_active != 0) {
                        g_change_attempt_count++;
                        if (g_change_attempt_count >=
                            AFH_CHANGE_MAX_ATTEMPTS) {
                            g_locked_baseline_rssi =
                                g_locked_reference_rssi;
                            copy_tag_profile(g_locked_baseline_profile,
                                             &g_locked_baseline_tag_count,
                                             g_locked_tag_profile,
                                             g_locked_tag_count);
                            g_change_attempt_count = 0U;
                            g_recovery_cooldown =
                                AFH_RECOVERY_COOLDOWN_DWELLS;
                        } else {
                            g_recovery_cooldown =
                                AFH_CHANGE_RETRY_COOLDOWN;
                        }
                        g_change_probe_active = 0;
                    } else {
                        g_locked_baseline_rssi = g_locked_reference_rssi;
                        g_recovery_cooldown =
                            AFH_RECOVERY_COOLDOWN_DWELLS;
                    }
                    action = (g_change_probe_active != 0) ?
                             "CHANGE_RETURN" : "NO_TAG_RETURN";
                } else if (start_relative_survey(curr_idx,
                                                 &next_idx) == 0) {
                    action = "RESURVEY";
                }
            }
        }
        break;

    default:
        if (start_relative_survey(curr_idx, &next_idx) == 0) {
            action = "RESURVEY";
        }
        break;
    }

    if ((next_idx >= HOPPING_ALGO_MAX_CHANNELS) ||
        (g_channel_quality[next_idx].enabled == 0U)) {
        (void)themacops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, curr_idx);
        begin_dwell(curr_idx);
        return -1;
    }
    retval = themacops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, curr_idx);
    if (retval != 0) {
        begin_dwell(curr_idx);
        return -1;
    }
    *pNextChan = next_idx;
    begin_dwell(next_idx);
    UART_Printf(
        UART_DBG,
        "[AFH][%s] %s ch=%u next=%u rssi=%d rate=%u tags=%u bad=%u\r\n",
        get_state_name(g_afh_state), action, curr_idx, next_idx,
        (int)dwell_rssi, get_window_success_rate(curr_idx),
        g_channel_tag_coverage[curr_idx], g_bad_dwell_count);
    SEGGER_RTT_printf(
        0,
        "[AFH][%s] %s ch=%u next=%u rssi=%d rate=%u tags=%u bad=%u\r\n",
        get_state_name(g_afh_state), action, curr_idx, next_idx,
        (int)dwell_rssi, get_window_success_rate(curr_idx),
        g_channel_tag_coverage[curr_idx], g_bad_dwell_count);
    return 0;
}
int get_afh_locked_channel(unsigned int *channel)
{
    if ((channel == NULL) || (g_current_region != REGION_CHINA_920) ||
        (g_afh_state == AFH_STATE_SURVEY) ||
        (g_locked_channel >= HOPPING_ALGO_MAX_CHANNELS) ||
        (g_channel_quality[g_locked_channel].enabled == 0U)) {
        return -1;
    }
    *channel = g_locked_channel;
    return 0;
}

int get_afh_resume_channel(unsigned int *channel)
{
    if ((channel == NULL) || (g_current_region != REGION_CHINA_920)) {
        return -1;
    }
    if ((g_afh_state == AFH_STATE_PROBE) &&
        (g_probe_channel < HOPPING_ALGO_MAX_CHANNELS) &&
        (g_channel_quality[g_probe_channel].enabled != 0U)) {
        *channel = g_probe_channel;
        return 0;
    }
    if ((g_afh_state == AFH_STATE_SURVEY) &&
        (g_observation_channel < HOPPING_ALGO_MAX_CHANNELS) &&
        (g_channel_quality[g_observation_channel].enabled != 0U)) {
        *channel = g_observation_channel;
        return 0;
    }
    return get_afh_locked_channel(channel);
}

int is_china920_afh_enabled(void)
{
    return g_current_region == REGION_CHINA_920;
}

void preserve_afh_pending_dwell(unsigned int channel,
                                unsigned int elapsed_ms,
                                unsigned int normal_dwell_ms)
{
    unsigned int dwell_limit = normal_dwell_ms;
    unsigned int remaining;
    if ((g_current_region != REGION_CHINA_920) ||
        (channel >= HOPPING_ALGO_MAX_CHANNELS) ||
        (g_observation_channel != channel)) {
        return;
    }
    if ((g_afh_state == AFH_STATE_SURVEY) &&
        (dwell_limit > AFH_SURVEY_DWELL_MS)) {
        dwell_limit = AFH_SURVEY_DWELL_MS;
    } else if ((g_afh_state == AFH_STATE_PROBE) &&
               (dwell_limit > AFH_PROBE_DWELL_MS)) {
        dwell_limit = AFH_PROBE_DWELL_MS;
    }
    if (g_dwell_elapsed_ms >= dwell_limit) {
        return;
    }
    remaining = dwell_limit - g_dwell_elapsed_ms;
    g_dwell_elapsed_ms += (elapsed_ms < remaining) ? elapsed_ms : remaining;
}
unsigned int get_afh_dwell_limit_ms(unsigned int normal_dwell_ms)
{
    unsigned int dwell_limit = normal_dwell_ms;
    if ((g_current_region == REGION_CHINA_920) &&
        (g_afh_state == AFH_STATE_SURVEY) &&
        (dwell_limit > AFH_SURVEY_DWELL_MS)) {
        dwell_limit = AFH_SURVEY_DWELL_MS;
    }
    if ((g_current_region == REGION_CHINA_920) &&
        (g_afh_state == AFH_STATE_PROBE) &&
        (dwell_limit > AFH_PROBE_DWELL_MS)) {
        dwell_limit = AFH_PROBE_DWELL_MS;
    }
    if ((g_current_region == REGION_CHINA_920) &&
        (g_dwell_elapsed_ms != 0U)) {
        return (g_dwell_elapsed_ms < dwell_limit) ?
               (dwell_limit - g_dwell_elapsed_ms) : 1U;
    }
    return dwell_limit;
}

float calculate_adaptive_hop_frequency(float current_freq,
                                       float hopping_interval)
{
    float next_freq;
    if (g_current_region != REGION_CHINA_920) {
        return 0.0f;
    }
    if (hopping_interval <= 0.0f) {
        hopping_interval = g_hopping_params.hopping_interval;
    }
    if (current_freq < AFH_BAND_MIDPOINT_MHZ) {
        next_freq = current_freq + hopping_interval;
    } else {
        next_freq = current_freq - hopping_interval;
    }
    if (next_freq < 920.125f) {
        next_freq = 920.125f;
    } else if (next_freq > 924.875f) {
        next_freq = 924.875f;
    }
    return next_freq;
}

void update_channel_quality(unsigned int chan_idx,
                            int success,
                            float rssi,
                            const unsigned char *tag_data,
                            unsigned int tag_bits,
                            unsigned int phase,
                            int phase_valid)
{
    unsigned int tag_hash;
    if (chan_idx >= HOPPING_ALGO_MAX_CHANNELS) {
        return;
    }
    if (g_observation_channel != chan_idx) {
        begin_dwell(chan_idx);
    }
    if (success == 0) {
        return;
    }
    g_dwell_success = 1U;
    tag_hash = hash_tag_data(tag_data, tag_bits);
    if ((g_dwell_tag_count == 0U) && (phase_valid != 0)) {
        UART_Printf(UART_DBG,
                    "[AFH][TAG] ch=%u epc_hash=%08X rssi=%d phase_raw=%u phase10=%d\r\n",
                    chan_idx, tag_hash, (int)rssi, phase,
                    (int)(decode_phase_degrees(phase) * 10.0f));
        SEGGER_RTT_printf(
            0,
            "[AFH][TAG] ch=%u epc_hash=%08X rssi=%d phase_raw=%u phase10=%d\r\n",
            chan_idx, tag_hash, (int)rssi, phase,
            (int)(decode_phase_degrees(phase) * 10.0f));
    }
    add_tag_sample(g_dwell_tags, &g_dwell_tag_count, tag_hash, rssi,
                   decode_phase_degrees(phase), phase_valid);
}
ChannelQuality_t *get_channel_quality(unsigned int chan_idx)
{
    if (chan_idx >= HOPPING_ALGO_MAX_CHANNELS) {
        return NULL;
    }
    return &g_channel_quality[chan_idx];
}

void reset_channel_quality_stats(void)
{
    unsigned int chan_idx;
    for (chan_idx = 0U; chan_idx < HOPPING_ALGO_MAX_CHANNELS; chan_idx++) {
        g_channel_quality[chan_idx].channel_index = chan_idx;
        g_channel_quality[chan_idx].success_count = 0U;
        g_channel_quality[chan_idx].fail_count = 0U;
        g_channel_quality[chan_idx].avg_rssi = 0.0f;
        g_channel_quality[chan_idx].last_update_time = 0U;
        g_channel_quality[chan_idx].enabled = 0U;
        g_success_window[chan_idx] = 0U;
        g_window_count[chan_idx] = 0U;
        g_blacklist_ttl[chan_idx] = 0U;
        g_last_visit_sequence[chan_idx] = 0U;
        g_channel_tag_coverage[chan_idx] = 0U;
        g_survey_visited[chan_idx] = 0U;
        g_probe_visited[chan_idx] = 0U;
    }
    g_dwell_sequence = 0U;
    g_survey_count = 0U;
    g_survey_good_count = 0U;
    g_afh_state = AFH_STATE_SURVEY;
    g_locked_channel = HOPPING_ALGO_MAX_CHANNELS;
    g_locked_baseline_rssi = 0.0f;
    g_degraded_dwell_count = 0U;
    g_degraded_rssi_sum = 0.0f;
    g_fast_search_remaining = 0U;
    g_bad_dwell_count = 0U;
    g_probe_channel = HOPPING_ALGO_MAX_CHANNELS;
    g_probe_dwell_count = 0U;
    g_probe_good_count = 0U;
    g_dwell_tag_count = 0U;
    g_locked_tag_count = 0U;
    g_locked_baseline_tag_count = 0U;
    g_probe_tag_count = 0U;
    g_locked_reference_rssi = 0.0f;
    g_phase_anchor_tag_count = 0U;
    g_phase_anchor_channel = HOPPING_ALGO_MAX_CHANNELS;
    g_phase_slope_deg_per_mhz = 0.0f;
    g_phase_slope_samples = 0U;
    g_recovery_probe_count = 0U;
    g_recovery_cooldown = 0U;
    g_predicted_hop_mhz = 0.0f;
    g_predicted_phase_shift = 0.0f;
    g_predicted_direction = 0;
    g_improved_dwell_count = 0U;
    g_worsened_dwell_count = 0U;
    g_changed_phase_dwell_count = 0U;
    g_last_environment_phase_delta = 0.0f;
    g_change_probe_active = 0;
    g_change_attempt_count = 0U;
    clear_hopping_history();
    begin_dwell(HOPPING_ALGO_MAX_CHANNELS);
}

void set_hopping_algo_params(HoppingAlgoParams_t *params)
{
    if (params == NULL) {
        return;
    }
    if (params->hopping_interval > 0.0f) {
        g_hopping_params.hopping_interval = params->hopping_interval;
    }
    g_hopping_params.rssi_threshold = params->rssi_threshold;
    g_hopping_params.lbt_enabled = (params->lbt_enabled != 0U) ? 1U : 0U;
    g_hopping_params.quality_aware =
        (params->quality_aware != 0U) ? 1U : 0U;
}

HoppingAlgoParams_t *get_hopping_algo_params(void)
{
    return &g_hopping_params;
}

float calculate_hopping_interval_from_history(void)
{
    float oldest;
    float newest;
    float drop;
    unsigned int newest_index;
    if (g_hopping_history.history_count < 2U) {
        return g_hopping_params.hopping_interval;
    }
    newest_index = (g_hopping_history.history_index + 7U) % 8U;
    newest = g_hopping_history.rssi_history[newest_index];
    oldest = g_hopping_history.rssi_history[
        (g_hopping_history.history_count < 8U) ? 0U :
        g_hopping_history.history_index];
    drop = oldest - newest;
    if (drop >= 8.0f) {
        return 1.5f;
    }
    if (drop >= 4.0f) {
        return 1.25f;
    }
    if (drop >= 2.0f) {
        return 0.75f;
    }
    return 0.25f;
}

float get_channel_frequency_by_idx(unsigned int chan_idx)
{
    unsigned int pll_div_mult;
    if ((chan_idx >= HOPPING_ALGO_MAX_CHANNELS) ||
        (g_current_region != REGION_CHINA_920)) {
        return 0.0f;
    }
    if (g_macops_ptr != NULL) {
        return read_channel_frequency(g_macops_ptr, chan_idx);
    }
    pll_div_mult =
        host_region_defaults_hst_rftc_frqch_desc_plldivmult
        [REGION_CHINA_920][chan_idx];
    return decode_channel_frequency(pll_div_mult);
}

float get_current_frequency(struct macops *themacops)
{
    if (themacops == NULL) {
        return 0.0f;
    }
    return read_channel_frequency(themacops,
                                  themacops->rftc.pll.NextFreqChan);
}

unsigned int get_current_channel_index(struct macops *themacops)
{
    if (themacops == NULL) {
        return HOPPING_ALGO_MAX_CHANNELS;
    }
    return themacops->rftc.pll.NextFreqChan;
}

int hop_to_channel(struct macops *themacops, unsigned int chan_idx)
{
    unsigned int cfg_value;
    unsigned int previous_idx;
    int retval;
    if ((themacops == NULL) ||
        (chan_idx >= HOPPING_ALGO_MAX_CHANNELS) ||
        (themacops->rftc.pll.LockFreqChan == NULL) ||
        (refresh_china920_region(themacops) != 0)) {
        return -1;
    }
    previous_idx = themacops->rftc.pll.NextFreqChan;
    retval = read_channel_register(themacops, chan_idx,
                                   HST_RFTC_FRQCH_CFG, &cfg_value);
    if ((retval != 0) || !HST_RFTC_FRQCH_CFG_IS_ENABLED(cfg_value)) {
        (void)themacops->hostif.loc_wr_reg(HST_RFTC_FRQCH_SEL, previous_idx);
        return -1;
    }
    themacops->rftc.pll.NextFreqChan = chan_idx;
    retval = themacops->rftc.pll.LockFreqChan(themacops, 0);
    if (retval != 0) {
        themacops->rftc.pll.NextFreqChan = previous_idx;
        (void)themacops->rftc.pll.LockFreqChan(themacops, 0);
        return retval;
    }
    themacops->rftc.rfcomm.inv_channel_index = (unsigned char)chan_idx;
#ifdef SUPPORT_29K
    themacops->rftc.rfcomm29k.inv_channel_index = (unsigned char)chan_idx;
#endif
#ifdef SUPPORT_6B
    themacops->rftc.rfcomm6b.inv_channel_index = (unsigned char)chan_idx;
#endif
    return 0;
}
