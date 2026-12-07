#include "wavetables.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

int16_t  g_wavetables[SHRUB_NUM_WAVETABLES][SHRUB_WT_FRAMES][SHRUB_WT_SIZE];

DTCM_BSS int16_t  g_sin_lut[SHRUB_WT_SIZE];
DTCM_BSS uint32_t g_note_phase_inc[128];
DTCM_BSS int32_t  g_cutoff_f_lut[128];
DTCM_BSS int32_t  g_env_rate_lut[128];
DTCM_BSS uint32_t g_lfo_rate_lut[128];
DTCM_BSS uint16_t g_warp_pwm_recip[128];
DTCM_BSS uint16_t g_warp_bend_lo_recip[128];
DTCM_BSS uint16_t g_warp_bend_hi_recip[128];

static int16_t clamp_q15f(float v) {
    if (v > 1.0f) v = 1.0f;
    if (v < -1.0f) v = -1.0f;
    return (int16_t)(v * 32766.0f);
}

static void normalize_frame(float *buf, int16_t *dst) {
    float max_abs = 0.0001f;
    float mean = 0.0f;
    for (int i = 0; i < SHRUB_WT_SIZE; i++) mean += buf[i];
    mean /= (float)SHRUB_WT_SIZE;
    for (int i = 0; i < SHRUB_WT_SIZE; i++) {
        buf[i] -= mean;
        float a = fabsf(buf[i]);
        if (a > max_abs) max_abs = a;
    }
    float inv = 0.94f / max_abs;
    for (int i = 0; i < SHRUB_WT_SIZE; i++) {
        dst[i] = clamp_q15f(buf[i] * inv);
    }
}

static void gen_cellular_rule(int rule, int frame, float *buf) {
    /* 15-cell odd ring avoids Rule-90 2^n XOR total annihilation */
    uint8_t cells[15];
    uint8_t next[15];
    for (int c = 0; c < 15; c++) cells[c] = (c == 4 || c == 7 || c == 11) ? 1 : 0;
    for (int g = 0; g < frame * 2 + 1; g++) {
        uint8_t any1 = 0, any0 = 0;
        for (int c = 0; c < 15; c++) {
            uint8_t l = cells[(c + 14) % 15];
            uint8_t m = cells[c];
            uint8_t r = cells[(c + 1) % 15];
            uint8_t pat = (uint8_t)((l << 2) | (m << 1) | r);
            next[c] = (uint8_t)((rule >> pat) & 1);
            if (next[c]) any1 = 1; else any0 = 1;
        }
        for (int c = 0; c < 15; c++) cells[c] = next[c];
        if (!any1 || !any0) {
            cells[(g + 3) % 15] = 1;
            cells[(g + 9) % 15] = 0;
        }
    }
    for (int i = 0; i < SHRUB_WT_SIZE; i++) {
        int c0 = (i * 15) / SHRUB_WT_SIZE;
        int c1 = (c0 + 1) % 15;
        float frac = ((i * 15.0f) / (float)SHRUB_WT_SIZE) - (float)c0;
        float v0 = cells[c0] ? 1.0f : -1.0f;
        float v1 = cells[c1] ? 1.0f : -1.0f;
        buf[i] = v0 + (v1 - v0) * frac * 0.35f;
    }
}

static inline float lut_sin_harm(int i, int h) {
    return (float)g_sin_lut[(i * h) & (SHRUB_WT_SIZE - 1)] * (1.0f / 32767.0f);
}

void wavetables_init(void) {
    /* 128-sample Sine LUT */
    for (int i = 0; i < SHRUB_WT_SIZE; i++) {
        float p = (2.0f * (float)M_PI * (float)i) / (float)SHRUB_WT_SIZE;
        g_sin_lut[i] = clamp_q15f(sinf(p));
    }

    /* MIDI Note -> 32-bit phase increment for 22050 Hz */
    for (int n = 0; n < 128; n++) {
        double freq = 440.0 * pow(2.0, ((double)n - 69.0) / 12.0);
        double inc = (freq * 4294967296.0) / (double)SHRUB_SAMPLE_RATE;
        if (inc > 2147483647.0) inc = 2147483647.0;
        g_note_phase_inc[n] = (uint32_t)inc;
    }

    /* Filter cutoff 0..127 -> Unconditionally stable 1-pass Q14 SVF coefficient (260..12800) */
    for (int c = 0; c < 128; c++) {
        float norm = (float)c / 127.0f;
        float fc = 32.0f * powf(240.0f, norm);
        float f = 2.0f * sinf((float)M_PI * fc / (float)SHRUB_SAMPLE_RATE);
        if (f > 0.78f) f = 0.78f;
        int32_t fq = (int32_t)(f * 16384.0f);
        if (fq < 260) fq = 260;
        g_cutoff_f_lut[c] = fq;
    }

    /* Envelope rates: 0 (~2 ms) to 127 (~4.5 s) in Q30 per sample */
    for (int r = 0; r < 128; r++) {
        float sec = 0.002f + powf((float)r / 127.0f, 2.6f) * 4.5f;
        float samples = sec * (float)SHRUB_SAMPLE_RATE;
        int32_t step = (int32_t)(1073741824.0f / samples);
        if (step < 64) step = 64;
        g_env_rate_lut[r] = step;
    }

    /* LFO rate 0..127: 0.08 Hz to 24 Hz */
    for (int r = 0; r < 128; r++) {
        double hz = 0.08 * pow(300.0, (double)r / 127.0);
        g_lfo_rate_lut[r] = (uint32_t)((hz * 4294967296.0) / (double)SHRUB_SAMPLE_RATE);
    }

    /* Division-free warp reciprocal tables */
    for (int amt = 0; amt < 128; amt++) {
        uint32_t thresh = 65536u - ((uint32_t)amt * 440u);
        if (thresh < 8192u) thresh = 8192u;
        g_warp_pwm_recip[amt] = (uint16_t)(0x10000000u / thresh);

        uint32_t mid = 32768u + ((uint32_t)amt * 210u);
        uint32_t rem = 65536u - mid;
        if (rem < 1024u) rem = 1024u;
        g_warp_bend_lo_recip[amt] = (uint16_t)(0x40000000u / mid);
        g_warp_bend_hi_recip[amt] = (uint16_t)(0x10000000u / rem);
    }

    /* Generate 16 wavetables x 8 frames (128 samples each, reusing g_sin_lut where possible) */
    float tmp[SHRUB_WT_SIZE];
    for (int wt = 0; wt < SHRUB_NUM_WAVETABLES; wt++) {
        for (int fr = 0; fr < SHRUB_WT_FRAMES; fr++) {
            float mf = (float)fr / (float)(SHRUB_WT_FRAMES - 1);
            for (int i = 0; i < SHRUB_WT_SIZE; i++) {
                float ph = (float)i / (float)SHRUB_WT_SIZE;
                float rad = 2.0f * (float)M_PI * ph;
                float v = 0.0f;

                switch (wt) {
                case 0: { /* BASIC SHP */
                    float sinv = lut_sin_harm(i, 1);
                    float triv = 2.0f * fabsf(2.0f * (ph - floorf(ph + 0.5f))) - 1.0f;
                    float sawv = 2.0f * ph - 1.0f;
                    float sqrv = (ph < 0.5f) ? 1.0f : -1.0f;
                    float s = mf * 3.0f;
                    if (s < 1.0f) v = sinv * (1.0f - s) + triv * s;
                    else if (s < 2.0f) v = triv * (2.0f - s) + sawv * (s - 1.0f);
                    else v = sawv * (3.0f - s) + sqrv * (s - 2.0f);
                    break;
                }
                case 1: { /* PWM ANLG */
                    float pw = 0.08f + 0.42f * mf;
                    v = (ph < pw) ? 0.9f : -0.9f;
                    v += 0.15f * lut_sin_harm(i, 2);
                    break;
                }
                case 2: { /* FM BELL */
                    float mod_idx = 0.4f + 4.5f * mf;
                    v = sinf(rad + mod_idx * sinf(rad * 3.0f + mf * 1.2f));
                    break;
                }
                case 3: { /* FORMANT */
                    float f1 = 2.0f + 4.0f * mf;
                    float f2 = 5.0f + 7.0f * (1.0f - mf);
                    v = 0.6f * lut_sin_harm(i, 1) + 0.35f * sinf(rad * f1) * expf(-2.0f * ph)
                        + 0.25f * sinf(rad * f2) * (1.0f - ph);
                    break;
                }
                case 4: { /* ACID HRM */
                    int maxh = 3 + fr * 3;
                    for (int h = 1; h <= maxh; h++) {
                        float amp = 1.0f / (float)h;
                        if (h == maxh || h == maxh - 1) amp *= (1.5f + mf * 2.0f);
                        v += amp * lut_sin_harm(i, h);
                    }
                    break;
                }
                case 5: { /* SUPERSAW */
                    v = (2.0f * ph - 1.0f) * 0.4f;
                    v += (2.0f * fmodf(ph * (1.0f + 0.02f * (float)(fr + 1)) + 0.17f, 1.0f) - 1.0f) * 0.3f;
                    v += (2.0f * fmodf(ph * (1.0f - 0.015f * (float)(fr + 1)) + 0.53f, 1.0f) - 1.0f) * 0.3f;
                    v += 0.25f * lut_sin_harm(i, 2);
                    break;
                }
                case 6: { /* DRAWBAR */
                    v = 0.5f * lut_sin_harm(i, 1) + (0.2f + 0.3f * mf) * lut_sin_harm(i, 2)
                        + (0.3f * mf) * lut_sin_harm(i, 3) + (0.25f * mf) * lut_sin_harm(i, 4)
                        + (0.2f * mf * mf) * lut_sin_harm(i, 6);
                    break;
                }
                case 7: { /* CHIP GB */
                    float duty = (fr < 2) ? 0.125f : (fr < 4) ? 0.25f : (fr < 6) ? 0.5f : 0.75f;
                    float raw = (ph < duty) ? 0.85f : -0.85f;
                    if (fr == 7) raw = 2.0f * fabsf(2.0f * (ph - floorf(ph + 0.5f))) - 1.0f;
                    v = floorf((raw + 1.0f) * 7.5f) / 7.5f - 1.0f;
                    break;
                }
                case 8: { /* BITCRUSH */
                    float levels = 2.0f + (float)(7 - fr) * 2.0f;
                    float raw = lut_sin_harm(i, 1) + 0.5f * (2.0f * ph - 1.0f);
                    v = roundf(raw * levels) / levels;
                    break;
                }
                case 9:
                case 10:
                    break;
                case 11: { /* HOLLOW */
                    for (int h = 1; h <= 9; h += 2) {
                        v += (1.0f / powf((float)h, 0.8f + (1.0f - mf))) * lut_sin_harm(i, h);
                    }
                    break;
                }
                case 12: { /* BRASS */
                    int nh = 2 + fr * 2;
                    for (int h = 1; h <= nh; h++) {
                        v += (1.0f / (0.6f + 0.5f * (float)h)) * sinf(rad * (float)h + mf * 0.4f * (float)h);
                    }
                    break;
                }
                case 13: { /* METALLIC */
                    v = sinf(rad + (1.0f + 3.0f * mf) * sinf(rad * 1.4142f))
                        + 0.4f * sinf(rad * 2.7182f + mf * 2.0f);
                    break;
                }
                case 14: { /* SUB HARM */
                    v = 0.7f * lut_sin_harm(i, 1) + 0.45f * sinf(rad * 2.0f + mf * (float)M_PI)
                        + 0.3f * mf * (2.0f * ph - 1.0f);
                    break;
                }
                default: { /* ALIEN */
                    v = sinf(rad * (1.0f + 2.0f * mf) + 2.5f * sinf(rad * 3.0f - mf * 3.0f))
                        * cosf(rad * (1.0f + mf));
                    break;
                }
                }
                tmp[i] = v;
            }
            if (wt == 9) gen_cellular_rule(30, fr, tmp);
            else if (wt == 10) gen_cellular_rule(90, fr, tmp);

            normalize_frame(tmp, g_wavetables[wt][fr]);
        }
    }
}
