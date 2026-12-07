#ifndef SHRUB_WAVETABLES_H
#define SHRUB_WAVETABLES_H

#include "params.h"
#include <stdint.h>

#ifdef __NDS__
#include <nds/ndstypes.h>
#else
#ifndef ITCM_CODE
#define ITCM_CODE
#endif
#ifndef DTCM_BSS
#define DTCM_BSS
#endif
#ifndef ALIGN
#define ALIGN(n)
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* 16 wavetables x 8 frames x 128 samples (32 KB, 32-byte aligned) */
extern int16_t g_wavetables[SHRUB_NUM_WAVETABLES][SHRUB_WT_FRAMES][SHRUB_WT_SIZE];

/* Hot DSP LUTs placed directly in ARM9 zero-wait-state DTCM (~3.1 KB total) */
extern int16_t  g_sin_lut[SHRUB_WT_SIZE];
extern uint32_t g_note_phase_inc[128];
extern int32_t  g_cutoff_f_lut[128];
extern int32_t  g_env_rate_lut[128];
extern uint32_t g_lfo_rate_lut[128];
extern uint16_t g_warp_pwm_recip[128];
extern uint16_t g_warp_bend_lo_recip[128];
extern uint16_t g_warp_bend_hi_recip[128];

void wavetables_init(void);

/* Division-free Q15 wavetable lookup with frame morph and linear sample interpolation.
 * phase32: top 7 bits = sample index (0..127), next 8 bits = sample frac (0..255)
 * pos7: 0..127 (maps across 0..7 frames without division)
 */
static inline int32_t wt_sample_q15(uint8_t wt_idx, uint8_t pos7, uint32_t phase32) {
    uint32_t idx0 = (phase32 >> 25) & 0x7Fu;
    uint32_t idx1 = (idx0 + 1u) & 0x7Fu;
    int32_t frac = (int32_t)((phase32 >> 17) & 0xFFu);

    /* 7 * 256 / 127 ~= 1806 / 128: pos7=127 -> 1791 (f0=6, ffrac=255) */
    uint32_t fpos = ((uint32_t)pos7 * 1806u) >> 7;
    uint32_t f0 = fpos >> 8;
    if (f0 > 6u) f0 = 6u;
    uint32_t f1 = f0 + 1u;
    int32_t ffrac = (int32_t)(fpos & 0xFFu);

    const int16_t *t0 = g_wavetables[wt_idx & 15u][f0];
    const int16_t *t1 = g_wavetables[wt_idx & 15u][f1];

    int32_t a0 = t0[idx0];
    int32_t s0 = a0 + (((t0[idx1] - a0) * frac) >> 8);
    int32_t a1 = t1[idx0];
    int32_t s1 = a1 + (((t1[idx1] - a1) * frac) >> 8);

    return s0 + (((s1 - s0) * ffrac) >> 8);
}

#ifdef __cplusplus
}
#endif

#endif /* SHRUB_WAVETABLES_H */
