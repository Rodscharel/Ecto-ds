#include "dsp.h"
#include "wavetables.h"
#include "sequencer.h"
#include <string.h>

DTCM_BSS SynthVoice g_voices[SHRUB_MAX_VOICES];
DTCM_BSS static int16_t g_wt1_cur[SHRUB_WT_SIZE];
DTCM_BSS static int16_t g_wt2_cur[SHRUB_WT_SIZE];

static inline int32_t clamp32(int32_t v, int32_t lo, int32_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline int16_t clamp16(int32_t v) {
    if (v > 32767) return 32767;
    if (v < -32767) return -32767;
    return (int16_t)v;
}

static inline int32_t soft_clip_q15(int32_t x) {
    if (x > 32767) x = 32767 + ((x - 32767) >> 2);
    else if (x < -32767) x = -32767 + ((x + 32767) >> 2);
    if (x > 42000) x = 42000;
    if (x < -42000) x = -42000;
    return x;
}

/* Smooth division-free C1 knee master limiter above +/-24576 */
static inline int16_t soft_saturate_q15(int32_t x) {
    int32_t ax = x < 0 ? -x : x;
    if (ax <= 24576) return (int16_t)x;
    int32_t ex = ax - 24576;
    if (ex > 32768) ex = 32768;
    int32_t y = 24576 + ((ex * (65536 - ex)) >> 18);
    if (y > 32767) y = 32767;
    return (int16_t)(x < 0 ? -y : y);
}

static inline uint32_t apply_detune_inc(int8_t semi, int8_t detune, uint8_t note_clamped) {
    int n = (int)note_clamped + (int)semi;
    if (n < 0) n = 0;
    if (n > 127) n = 127;
    uint32_t inc = g_note_phase_inc[n];
    if (detune != 0) {
        int32_t delta = ((int32_t)(inc >> 10) * (int32_t)detune) >> 2;
        int32_t adj = (int32_t)inc + delta;
        if (adj < 1000) adj = 1000;
        inc = (uint32_t)adj;
    }
    return inc;
}

/* Pre-blend 2 adjacent wavetable frames into zero-wait-state DTCM (once per 64-sample sub-block) */
static ITCM_CODE void cache_wt_frame(int16_t *dst, uint8_t wt_idx, uint8_t pos_0_127) {
    uint8_t wi = (uint8_t)(wt_idx & (SHRUB_NUM_WAVETABLES - 1u));
    if (pos_0_127 >= 127u) {
        memcpy(dst, g_wavetables[wi][SHRUB_WT_FRAMES - 1u], SHRUB_WT_SIZE * sizeof(int16_t));
        return;
    }
    uint32_t scaled = (uint32_t)pos_0_127 * (SHRUB_WT_FRAMES - 1u);
    uint8_t f0 = (uint8_t)(scaled >> 7);
    if (f0 >= SHRUB_WT_FRAMES - 1u) f0 = SHRUB_WT_FRAMES - 2u;
    uint8_t f1 = (uint8_t)(f0 + 1u);
    int32_t frac = (int32_t)(scaled & 127u);

    const int16_t *t0 = g_wavetables[wi][f0];
    const int16_t *t1 = g_wavetables[wi][f1];
    for (int i = 0; i < SHRUB_WT_SIZE; i++) {
        int32_t a = t0[i];
        int32_t b = t1[i];
        dst[i] = (int16_t)(a + (((b - a) * frac) >> 7));
    }
}

/* Single-cycle DTCM interpolated wavetable sample lookup */
static inline int32_t wt_dtcm_q15(const int16_t *tbl, uint32_t phase32) {
    uint32_t idx  = phase32 >> 25; /* 0..127 */
    uint32_t next = (idx + 1u) & (SHRUB_WT_SIZE - 1u);
    int32_t  s0   = tbl[idx];
    int32_t  s1   = tbl[next];
    int32_t  frac = (int32_t)((phase32 >> 17) & 255u);
    return s0 + (((s1 - s0) * frac) >> 8);
}

static ITCM_CODE uint32_t warp_phase(uint32_t ph, uint8_t mode, uint8_t amt7, int32_t osc2_q15) {
    if (mode == WARP_OFF || amt7 == 0) return ph;

    uint32_t p16 = ph >> 16;
    uint8_t a7 = amt7 & 127u;
    switch (mode) {
    case WARP_SYNC: {
        uint32_t mult = 256u + ((uint32_t)a7 * 6u);
        return (ph >> 8) * mult;
    }
    case WARP_PWM: {
        uint32_t thresh = 65536u - ((uint32_t)a7 * 440u);
        if (thresh < 8192u) thresh = 8192u;
        if (p16 >= thresh) return 0xFFFFFFFFu;
        return (p16 * (uint32_t)g_warp_pwm_recip[a7]) << 4;
    }
    case WARP_BEND: {
        uint32_t mid = 32768u + ((uint32_t)a7 * 210u);
        if (p16 < mid) {
            return (p16 * (uint32_t)g_warp_bend_lo_recip[a7]) << 1;
        } else {
            return 0x80000000u + (((p16 - mid) * (uint32_t)g_warp_bend_hi_recip[a7]) << 3);
        }
    }
    case WARP_FM: {
        int32_t mod = (osc2_q15 * (int32_t)a7) << 9;
        return ph + (uint32_t)mod;
    }
    case WARP_RM:
    default:
        return ph;
    }
}

static ITCM_CODE int32_t adsr_step(AdsrState *e, uint8_t a, uint8_t d, uint8_t s, uint8_t r, bool min_atk) {
    const int32_t ONE_Q30 = (1 << 30);
    int32_t sus_q30 = ((int32_t)s) << 23;

    switch (e->stage) {
    case ENV_IDLE:
        e->level = 0;
        break;
    case ENV_ATTACK: {
        uint8_t ai = (min_atk && a == 0) ? 1u : (uint8_t)(a & 127u);
        int32_t rate = g_env_rate_lut[ai];
        e->level += rate;
        if (e->level >= ONE_Q30) {
            e->level = ONE_Q30;
            e->stage = ENV_DECAY;
        }
        break;
    }
    case ENV_DECAY: {
        int32_t rate = g_env_rate_lut[d & 127];
        e->level -= rate;
        if (e->level <= sus_q30) {
            e->level = sus_q30;
            e->stage = ENV_SUSTAIN;
        }
        break;
    }
    case ENV_SUSTAIN:
        e->level = sus_q30;
        break;
    case ENV_RELEASE: {
        int32_t rate = g_env_rate_lut[r & 127];
        e->level -= rate;
        if (e->level <= 0) {
            e->level = 0;
            e->stage = ENV_IDLE;
        }
        break;
    }
    }
    return e->level >> 15;
}

void synth_clear_fx_tails(SynthEngine *s) {
    memset(s->chorus_buf_l, 0, sizeof(s->chorus_buf_l));
    memset(s->chorus_buf_r, 0, sizeof(s->chorus_buf_r));
    memset(s->delay_buf_l, 0, sizeof(s->delay_buf_l));
    memset(s->delay_buf_r, 0, sizeof(s->delay_buf_r));
    s->delay_tail_active = 0;
    s->declick_l = 0;
    s->declick_r = 0;
    s->dc_x_l = 0; s->dc_y_l = 0;
    s->dc_x_r = 0; s->dc_y_r = 0;
}

void synth_init(SynthEngine *s) {
    memset(s, 0, sizeof(*s));
    memset(g_voices, 0, sizeof(g_voices));
    bank_init_defaults(&s->bank);
    s->lfsr = 0xACE1u;
    s->held_key_idx = -1;
    s->arp_dir = 1;
    s->limiter_env = 32768;
    s->master_smooth_q8 = ((int32_t)s->bank.master_vol * 256) >> 7;
    s->delay_cur_samples = 600 + (((int32_t)s->bank.live_patch.fx_delay_time * (SHRUB_DELAY_LEN - 800)) >> 7);
}

int synth_note_on(SynthEngine *s, uint8_t note, uint8_t vel) {
    if (note > 127) note = 127;
    const SynthPatch *p = &s->bank.live_patch;

    int chosen = -1;
    if (p->poly_mode == 1) {
        chosen = 0;
    } else {
        /* Reuse an existing voice only if it is actively holding the same note */
        for (int i = 0; i < SHRUB_MAX_VOICES; i++) {
            if (g_voices[i].active && g_voices[i].gate && g_voices[i].note == note) {
                chosen = i;
                break;
            }
        }
        if (chosen < 0) {
            for (int i = 0; i < SHRUB_MAX_VOICES; i++) {
                if (!g_voices[i].active) { chosen = i; break; }
            }
        }
        if (chosen < 0) {
            int32_t best_score = 0x7FFFFFFF;
            for (int i = 0; i < SHRUB_MAX_VOICES; i++) {
                int32_t score = (g_voices[i].gate ? (1 << 29) : 0) + (g_voices[i].env1.level >> 2);
                if (score < best_score) {
                    best_score = score;
                    chosen = i;
                }
            }
        }
    }

    if (chosen < 0) chosen = 0;
    s->voice_gate_left[chosen] = 0u;
    SynthVoice *v = &g_voices[chosen];

    bool was_active = v->active;
    if (was_active && (p->poly_mode == 0 || !v->gate)) {
        /* Capture last output offset into exponential de-clicker to prevent steal pop */
        s->declick_l = clamp32(s->declick_l + v->last_l, -32767, 32767);
        s->declick_r = clamp32(s->declick_r + v->last_r, -32767, 32767);
    }

    v->active = true;
    v->gate = true;
    v->note = note;
    v->velocity = vel;
    v->age = ++s->voice_age_counter;

    v->inc1_target = apply_detune_inc(p->osc1_semi, p->osc1_detune, note);
    v->inc2_target = apply_detune_inc(p->osc2_semi, p->osc2_detune, note);
    int sub_n = (int)note - (p->sub_oct ? 24 : 12);
    if (sub_n < 0) sub_n = 0;
    v->sub_inc_target = g_note_phase_inc[sub_n];

    if (p->glide == 0 || !was_active || p->poly_mode == 0) {
        v->inc1_cur = v->inc1_target;
        v->inc2_cur = v->inc2_target;
    }

    if (!was_active || p->poly_mode == 0) {
        v->osc1_phase = 0;
        v->osc2_phase = 0;
        v->sub_phase = 0;
        v->svf_lp1 = 0; v->svf_bp1 = 0;
        v->svf_lp2 = 0; v->svf_bp2 = 0;
        v->last_l = 0; v->last_r = 0;
        v->env1.level = 0;
        v->env2.level = 0;
    }

    v->env1.stage = ENV_ATTACK;
    v->env2.stage = ENV_ATTACK;
    return chosen;
}

void synth_voice_off(SynthEngine *s, int voice_idx) {
    if (voice_idx < 0 || voice_idx >= SHRUB_MAX_VOICES) return;
    s->voice_gate_left[voice_idx] = 0u;
    SynthVoice *v = &g_voices[voice_idx];
    if (v->active && v->gate) {
        v->gate = false;
        if (v->env1.stage != ENV_IDLE) v->env1.stage = ENV_RELEASE;
        if (v->env2.stage != ENV_IDLE) v->env2.stage = ENV_RELEASE;
    }
}

void synth_note_off(SynthEngine *s, uint8_t note) {
    for (int i = 0; i < SHRUB_MAX_VOICES; i++) {
        SynthVoice *v = &g_voices[i];
        if (v->active && v->gate && v->note == note) {
            s->voice_gate_left[i] = 0u;
            v->gate = false;
            if (v->env1.stage != ENV_IDLE) v->env1.stage = ENV_RELEASE;
            if (v->env2.stage != ENV_IDLE) v->env2.stage = ENV_RELEASE;
        }
    }
}

void synth_all_notes_off(SynthEngine *s) {
    for (int i = 0; i < SHRUB_MAX_VOICES; i++) {
        s->voice_gate_left[i] = 0u;
        SynthVoice *v = &g_voices[i];
        v->gate = false;
        if (v->active && v->env1.stage != ENV_IDLE) {
            v->env1.stage = ENV_RELEASE;
            v->env2.stage = ENV_RELEASE;
        }
    }
}

int16_t synth_eval_osc1_preview(const SynthPatch *p, uint8_t idx) {
    uint32_t ph = ((uint32_t)idx) << 24;
    uint8_t pos = (uint8_t)clamp32((int32_t)p->osc1_pos + (((int32_t)p->macro_val - 64) >> 1), 0, 127);
    int32_t osc2_dummy = wt_sample_q15(p->osc2_wt, p->osc2_pos, ph);
    uint32_t wp = warp_phase(ph, p->osc1_warp, p->osc1_warp_amt, osc2_dummy);
    int32_t s = wt_sample_q15(p->osc1_wt, pos, wp);
    if (p->osc1_warp == WARP_RM && p->osc1_warp_amt > 0) {
        int32_t rm = (s * osc2_dummy) >> 15;
        s = s + (((rm - s) * (int32_t)p->osc1_warp_amt) >> 7);
    }
    return clamp16(s);
}

int16_t synth_eval_wt_frame_preview(uint8_t wt_idx, uint8_t frame_0_7, uint8_t idx_0_127) {
    return g_wavetables[wt_idx & 15u][frame_0_7 & 7u][idx_0_127 & 127u];
}

ITCM_CODE void synth_render_block(SynthEngine *s, int16_t *out_stereo, int frames) {
    const SynthPatch *p = &s->bank.live_patch;

    /* Hoist immutable patch parameters across entire render call */
    uint32_t lfo_inc       = g_lfo_rate_lut[p->lfo_rate & 127];
    int32_t  lfo_depth     = (int32_t)p->lfo_depth;
    int32_t  macro_off     = ((int32_t)p->macro_val - 64) >> 1;
    uint32_t ch_inc        = g_lfo_rate_lut[(p->fx_chorus_rate >> 1) & 127];
    int32_t  delay_target  = 600 + (((int32_t)p->fx_delay_time * (SHRUB_DELAY_LEN - 800)) >> 7);
    int32_t  delay_fb_q8   = ((int32_t)p->fx_delay_fb * 210) >> 7;
    int32_t  delay_mix_q8  = ((int32_t)p->fx_delay_mix * 205) >> 7;
    int32_t  chorus_mix_q8 = ((int32_t)p->fx_chorus_mix * 205) >> 7;
    int32_t  master_target = ((int32_t)s->bank.master_vol * 256) >> 7;

    int32_t  q_q14         = clamp32(24000 - ((int32_t)p->flt_reso * 155), 4200, 24000);
    int32_t  q2_q14        = (q_q14 + 22000) >> 1;
    int32_t  res_comp_q8   = 256 - (((int32_t)p->flt_reso * 72) >> 7);

    bool need_osc2 = (p->osc2_level > 0) || (p->osc1_warp == WARP_FM) || (p->osc1_warp == WARP_RM);
    bool use_chorus = (chorus_mix_q8 > 0);

    uint8_t  osc1_level    = p->osc1_level;
    uint8_t  osc2_level    = p->osc2_level;
    uint8_t  sub_level     = p->sub_level;
    uint8_t  sub_shape     = p->sub_shape;
    uint8_t  noise_level   = p->noise_level;
    uint8_t  noise_color   = p->noise_color;
    uint8_t  osc1_warp     = p->osc1_warp;
    uint8_t  osc1_warp_amt = p->osc1_warp_amt;
    uint8_t  osc2_warp     = p->osc2_warp;
    uint8_t  osc2_warp_amt = p->osc2_warp_amt;
    uint8_t  flt_type      = p->flt_type;
    uint8_t  flt_cutoff    = p->flt_cutoff;
    uint8_t  flt_drive     = p->flt_drive;
    int8_t   flt_env2_amt  = p->flt_env2_amt;
    uint8_t  env1_a = p->env1_a, env1_d = p->env1_d, env1_s = p->env1_s, env1_r = p->env1_r;
    uint8_t  env2_a = p->env2_a, env2_d = p->env2_d, env2_s = p->env2_s, env2_r = p->env2_r;
    uint8_t  env2_dest     = p->env2_dest;
    uint8_t  lfo_shape     = p->lfo_shape;
    uint8_t  lfo_dest      = p->lfo_dest;
    uint8_t  fx_dist_drive = p->fx_dist_drive;
    uint8_t  fx_dist_crush = p->fx_dist_crush;
    uint8_t  glide         = p->glide;

    if (delay_mix_q8 > 0) s->delay_tail_active = 1;
    bool use_delay = (delay_mix_q8 > 0 || s->delay_tail_active != 0);

    int off = 0;
    while (off < frames) {
        int sub_n = frames - off;
        if (sub_n > 64) sub_n = 64;

        /* 1. Sub-block sequencers (2.9 ms timing granularity) */
        seq_tick_samples(s, (uint32_t)sub_n);

        /* Smooth control transitions (zero click) */
        if (s->master_smooth_q8 != master_target) {
            int32_t dm = (master_target - s->master_smooth_q8) >> 2;
            s->master_smooth_q8 = (dm == 0) ? master_target : (s->master_smooth_q8 + dm);
        }
        int32_t master_q8 = s->master_smooth_q8;

        if (s->delay_cur_samples != delay_target) {
            int32_t dd = (delay_target - s->delay_cur_samples) >> 3;
            s->delay_cur_samples = (dd == 0) ? delay_target : (s->delay_cur_samples + dd);
        }
        int32_t delay_samples = s->delay_cur_samples;

        /* 2. Blend active wavetable frames into zero-wait-state DTCM once per 64 samples */
        int32_t cur_lfo_mod = ((int32_t)s->lfo_cur_val * lfo_depth) >> 7;
        int32_t env2_v0 = g_voices[0].active ? (g_voices[0].env2.level >> 15) : 0;
        int32_t wt1_pos = clamp32((int32_t)p->osc1_pos + macro_off
            + (lfo_dest == LFO_DEST_WT1 ? (cur_lfo_mod >> 9) : 0)
            + (env2_dest == ENV2_DEST_WT1 ? ((env2_v0 * flt_env2_amt) >> 15) : 0), 0, 127);
        cache_wt_frame(g_wt1_cur, p->osc1_wt, (uint8_t)wt1_pos);

        if (need_osc2) {
            int32_t wt2_pos = clamp32((int32_t)p->osc2_pos + macro_off
                + (env2_dest == ENV2_DEST_WT2 ? ((env2_v0 * flt_env2_amt) >> 15) : 0), 0, 127);
            cache_wt_frame(g_wt2_cur, p->osc2_wt, (uint8_t)wt2_pos);
        }

        uint32_t delay_energy = 0;

        /* 3. Per-sample audio loop */
        for (int f = 0; f < sub_n; f++) {
            /* Global LFO1 */
            uint32_t prev_lfo = s->lfo_phase;
            s->lfo_phase += lfo_inc;
            int32_t lfo_q15 = 0;
            uint8_t lfo_idx = (uint8_t)(s->lfo_phase >> 25);
            switch (lfo_shape) {
            case LFO_SIN: lfo_q15 = g_sin_lut[lfo_idx]; break;
            case LFO_TRI: {
                int32_t t = (int32_t)(s->lfo_phase >> 17);
                lfo_q15 = (s->lfo_phase < 0x80000000u) ? (t * 2 - 32767) : (32767 - (t - 16384) * 2);
                lfo_q15 = clamp32(lfo_q15, -32767, 32767);
                break;
            }
            case LFO_SAW: lfo_q15 = (int32_t)(s->lfo_phase >> 16) - 32768; break;
            case LFO_SQR: lfo_q15 = (s->lfo_phase < 0x80000000u) ? 32767 : -32767; break;
            case LFO_SH:
            default:
                if (s->lfo_phase < prev_lfo) {
                    uint32_t b = ((s->lfsr >> 0) ^ (s->lfsr >> 2) ^ (s->lfsr >> 3) ^ (s->lfsr >> 5)) & 1u;
                    s->lfsr = (s->lfsr >> 1) | (b << 15);
                    s->lfo_sh_val = (int16_t)(s->lfsr - 32768);
                }
                lfo_q15 = s->lfo_sh_val;
                break;
            }
            s->lfo_cur_val = (int16_t)lfo_q15;
            int32_t lfo_mod = (lfo_q15 * lfo_depth) >> 7;

            /* Noise Generator */
            int32_t noise_sig = 0;
            if (noise_level > 0) {
                uint32_t bit = ((s->lfsr >> 0) ^ (s->lfsr >> 2) ^ (s->lfsr >> 3) ^ (s->lfsr >> 5)) & 1u;
                s->lfsr = (s->lfsr >> 1) | (bit << 15);
                int32_t noise_wht = (int32_t)(s->lfsr & 0xFFFFu) - 32768;
                s->pink_acc = s->pink_acc - (s->pink_acc >> 3) + (noise_wht >> 3);
                noise_sig = noise_color ? (s->pink_acc << 1) : noise_wht;
            }

            int32_t mix_l = s->declick_l;
            int32_t mix_r = s->declick_r;
            s->declick_l -= (s->declick_l >> 4);
            s->declick_r -= (s->declick_r >> 4);
            if (s->declick_l > -8 && s->declick_l < 8) s->declick_l = 0;
            if (s->declick_r > -8 && s->declick_r < 8) s->declick_r = 0;

            /* Render 4 Polyphonic Voices (100% DTCM wavetables + LUTs + SVF) */
            for (int vi = 0; vi < SHRUB_MAX_VOICES; vi++) {
                SynthVoice *v = &g_voices[vi];
                if (!v->active) continue;

                int32_t amp_env = adsr_step(&v->env1, env1_a, env1_d, env1_s, env1_r, true);
                if (v->env1.stage == ENV_IDLE) {
                    v->active = false;
                    v->last_l = 0;
                    v->last_r = 0;
                    continue;
                }
                int32_t mod_env = adsr_step(&v->env2, env2_a, env2_d, env2_s, env2_r, false);

                if (v->inc1_cur != v->inc1_target) {
                    if (glide == 0) {
                        v->inc1_cur = v->inc1_target;
                        v->inc2_cur = v->inc2_target;
                    } else {
                        int32_t shift = 4 + (glide >> 4);
                        int32_t d1 = (int32_t)v->inc1_target - (int32_t)v->inc1_cur;
                        int32_t d2 = (int32_t)v->inc2_target - (int32_t)v->inc2_cur;
                        int32_t step1 = d1 >> shift;
                        int32_t step2 = d2 >> shift;
                        v->inc1_cur = (step1 == 0) ? v->inc1_target : (v->inc1_cur + (uint32_t)step1);
                        v->inc2_cur = (step2 == 0) ? v->inc2_target : (v->inc2_cur + (uint32_t)step2);
                    }
                }

                int32_t pitch_mod = 0;
                if (lfo_dest == LFO_DEST_PITCH) pitch_mod += lfo_mod >> 3;
                if (env2_dest == ENV2_DEST_PITCH) pitch_mod += (mod_env * (int32_t)flt_env2_amt) >> 10;
                uint32_t inc1 = (pitch_mod == 0) ? v->inc1_cur
                    : (uint32_t)((int32_t)v->inc1_cur + (((int32_t)(v->inc1_cur >> 15)) * pitch_mod));
                uint32_t inc2 = (pitch_mod == 0) ? v->inc2_cur
                    : (uint32_t)((int32_t)v->inc2_cur + (((int32_t)(v->inc2_cur >> 15)) * pitch_mod));

                v->osc1_phase += inc1;
                v->osc2_phase += inc2;
                v->sub_phase  += v->sub_inc_target;

                int32_t o2 = 0;
                if (need_osc2) {
                    uint32_t wp2 = warp_phase(v->osc2_phase, osc2_warp, osc2_warp_amt, 0);
                    o2 = wt_dtcm_q15(g_wt2_cur, wp2);
                }

                int32_t o1 = 0;
                if (osc1_level > 0) {
                    uint32_t wp1 = warp_phase(v->osc1_phase, osc1_warp, osc1_warp_amt, o2);
                    o1 = wt_dtcm_q15(g_wt1_cur, wp1);
                    if (osc1_warp == WARP_RM && osc1_warp_amt > 0) {
                        int32_t rm = (o1 * o2) >> 15;
                        o1 = o1 + (((rm - o1) * (int32_t)osc1_warp_amt) >> 7);
                    }
                }

                int32_t sub = 0;
                if (sub_level > 0) {
                    uint8_t si = (uint8_t)(v->sub_phase >> 25);
                    switch (sub_shape) {
                    case SUB_SIN: sub = g_sin_lut[si]; break;
                    case SUB_TRI: {
                        int32_t t = (int32_t)(v->sub_phase >> 17);
                        sub = (v->sub_phase < 0x80000000u) ? (t * 2 - 32767) : (32767 - (t - 16384) * 2);
                        break;
                    }
                    case SUB_SAW: sub = (int32_t)(v->sub_phase >> 16) - 32768; break;
                    default:      sub = (v->sub_phase < 0x80000000u) ? 30000 : -30000; break;
                    }
                }

                int32_t sig = ((o1 * (int32_t)osc1_level) >> 7)
                            + ((o2 * (int32_t)osc2_level) >> 7)
                            + ((sub * (int32_t)sub_level) >> 7)
                            + ((noise_sig * (int32_t)noise_level) >> 8);
                sig >>= 1;

                if (flt_drive > 0) {
                    sig = soft_clip_q15(sig + ((sig * (int32_t)flt_drive) >> 6));
                }
                sig = (sig * res_comp_q8) >> 8;

                int32_t cut_idx = (int32_t)flt_cutoff + (macro_off >> 1);
                if (env2_dest == ENV2_DEST_CUTOFF) cut_idx += (mod_env * (int32_t)flt_env2_amt) >> 15;
                if (lfo_dest == LFO_DEST_CUTOFF)   cut_idx += lfo_mod >> 9;
                cut_idx = clamp32(cut_idx, 0, 127);

                /* Clean 1-pass unconditionally stable SVF */
                int32_t f_step = g_cutoff_f_lut[cut_idx];
                v->svf_lp1 = clamp32(v->svf_lp1 + ((f_step * v->svf_bp1) >> 14), -65000, 65000);
                int32_t hp1 = sig - v->svf_lp1 - ((q_q14 * v->svf_bp1) >> 14);
                v->svf_bp1 = clamp32(v->svf_bp1 + ((f_step * hp1) >> 14), -65000, 65000);

                int32_t flt_out = v->svf_lp1;
                switch (flt_type) {
                case FLT_LP12:  flt_out = v->svf_lp1; break;
                case FLT_HP12:  flt_out = hp1; break;
                case FLT_BP12:  flt_out = v->svf_bp1; break;
                case FLT_NOTCH: flt_out = v->svf_lp1 + hp1; break;
                case FLT_LP24: {
                    v->svf_lp2 = clamp32(v->svf_lp2 + ((f_step * v->svf_bp2) >> 14), -65000, 65000);
                    int32_t hp2 = v->svf_lp1 - v->svf_lp2 - ((q2_q14 * v->svf_bp2) >> 14);
                    v->svf_bp2 = clamp32(v->svf_bp2 + ((f_step * hp2) >> 14), -65000, 65000);
                    flt_out = v->svf_lp2;
                    break;
                }
                }

                /* Smooth high-cutoff brightness crossfade above 111 for LP filters */
                if ((flt_type == FLT_LP12 || flt_type == FLT_LP24) && cut_idx > 111) {
                    int32_t xfade = (cut_idx - 111) << 3; /* 8..128 */
                    flt_out = flt_out + (((sig - flt_out) * xfade) >> 7);
                }

                int32_t v_out = (flt_out * amp_env) >> 15;
                v_out = (v_out * (int32_t)v->velocity) >> 7;
                if (lfo_dest == LFO_DEST_AMP) {
                    int32_t am = 32768 + (lfo_mod >> 1);
                    v_out = (v_out * am) >> 15;
                }

                int32_t pan_l = 128, pan_r = 128;
                if (lfo_dest == LFO_DEST_PAN) {
                    int32_t po = lfo_mod >> 9;
                    pan_l = clamp32(128 - po, 24, 232);
                    pan_r = clamp32(128 + po, 24, 232);
                } else {
                    static const int8_t vspread[4] = { -16, 16, -28, 28 };
                    pan_l = 128 - vspread[vi & 3];
                    pan_r = 128 + vspread[vi & 3];
                }

                int32_t vl = (v_out * pan_l) >> 7;
                int32_t vr = (v_out * pan_r) >> 7;
                v->last_l = clamp16(vl);
                v->last_r = clamp16(vr);
                mix_l += vl;
                mix_r += vr;
            }

            /* Polyphonic headroom */
            mix_l = (mix_l * 180) >> 8;
            mix_r = (mix_r * 180) >> 8;

            /* FX1: Distortion + Bitcrush */
            if (fx_dist_drive > 0) {
                int32_t g = 256 + ((int32_t)fx_dist_drive * 6);
                mix_l = soft_clip_q15((mix_l * g) >> 8);
                mix_r = soft_clip_q15((mix_r * g) >> 8);
            }
            if (fx_dist_crush > 8) {
                int shift = 5 + ((int)fx_dist_crush >> 4);
                mix_l = (mix_l >> shift) << shift;
                mix_r = (mix_r >> shift) << shift;
            }

            /* FX2: Linearly Interpolated Stereo Chorus + Interpolated LFO (skipped when mix == 0) */
            if (use_chorus) {
                s->chorus_lfo_phase += ch_inc;
                uint32_t cl_idx = s->chorus_lfo_phase >> 25;
                uint32_t cr_idx = (cl_idx + 32u) & 127u;
                int32_t  cfrac  = (int32_t)((s->chorus_lfo_phase >> 17) & 255u);
                int32_t  ls0 = g_sin_lut[cl_idx], ls1 = g_sin_lut[(cl_idx + 1u) & 127u];
                int32_t  rs0 = g_sin_lut[cr_idx], rs1 = g_sin_lut[(cr_idx + 1u) & 127u];
                int32_t  lfo_cl = ls0 + (((ls1 - ls0) * cfrac) >> 8);
                int32_t  lfo_cr = rs0 + (((rs1 - rs0) * cfrac) >> 8);

                s->chorus_buf_l[s->chorus_wr] = clamp16(mix_l);
                s->chorus_buf_r[s->chorus_wr] = clamp16(mix_r);

                uint32_t dl_q8 = (90u << 8) + (uint32_t)((lfo_cl + 32768) >> 2);
                uint32_t dr_q8 = (90u << 8) + (uint32_t)((lfo_cr + 32768) >> 2);

                uint32_t il0 = (s->chorus_wr - (dl_q8 >> 8)) & (SHRUB_CHORUS_LEN - 1u);
                uint32_t il1 = (il0 - 1u) & (SHRUB_CHORUS_LEN - 1u);
                int32_t  fl  = (int32_t)(dl_q8 & 255u);
                int32_t  cl_smp = s->chorus_buf_l[il0] + (((s->chorus_buf_l[il1] - s->chorus_buf_l[il0]) * fl) >> 8);

                uint32_t ir0 = (s->chorus_wr - (dr_q8 >> 8)) & (SHRUB_CHORUS_LEN - 1u);
                uint32_t ir1 = (ir0 - 1u) & (SHRUB_CHORUS_LEN - 1u);
                int32_t  fr  = (int32_t)(dr_q8 & 255u);
                int32_t  cr_smp = s->chorus_buf_r[ir0] + (((s->chorus_buf_r[ir1] - s->chorus_buf_r[ir0]) * fr) >> 8);

                mix_l += (cl_smp * chorus_mix_q8) >> 8;
                mix_r += (cr_smp * chorus_mix_q8) >> 8;
                s->chorus_wr = (s->chorus_wr + 1u) & (SHRUB_CHORUS_LEN - 1u);
            }

            /* FX3: Stereo Ping-Pong Delay (skipped when idle and silent) */
            if (use_delay) {
                uint32_t d_rd = (s->delay_wr - (uint32_t)delay_samples) & (SHRUB_DELAY_LEN - 1u);
                int32_t dl = s->delay_buf_l[d_rd];
                int32_t dr = s->delay_buf_r[d_rd];
                s->delay_buf_l[s->delay_wr] = clamp16(mix_l + ((dr * delay_fb_q8) >> 8));
                s->delay_buf_r[s->delay_wr] = clamp16(mix_r + ((dl * delay_fb_q8) >> 8));
                s->delay_wr = (s->delay_wr + 1u) & (SHRUB_DELAY_LEN - 1u);

                delay_energy += (uint32_t)((dl < 0 ? -dl : dl) + (dr < 0 ? -dr : dr));
                if (delay_mix_q8 > 0) {
                    mix_l += (dl * delay_mix_q8) >> 8;
                    mix_r += (dr * delay_mix_q8) >> 8;
                }
            }

            /* Master Volume + Division-Free 13.7 Hz Zero-Bias DC Blocker + C1 Knee Soft Saturator */
            mix_l = (mix_l * master_q8) >> 8;
            mix_r = (mix_r * master_q8) >> 8;

            int32_t dcl = mix_l - (s->dc_y_l >> 8);
            s->dc_y_l = clamp32(s->dc_y_l + dcl, -8388608, 8388608);
            mix_l = dcl;

            int32_t dcr = mix_r - (s->dc_y_r >> 8);
            s->dc_y_r = clamp32(s->dc_y_r + dcr, -8388608, 8388608);
            mix_r = dcr;

            int16_t out_l = soft_saturate_q15(mix_l);
            int16_t out_r = soft_saturate_q15(mix_r);
            int idx_out = (off + f) * 2;
            out_stereo[idx_out + 0] = out_l;
            out_stereo[idx_out + 1] = out_r;

            if ((s->scope_decim++ & 1u) == 0) {
                s->scope_buf[s->scope_wr & (SHRUB_SCOPE_LEN - 1u)] = (int16_t)((out_l + out_r) >> 1);
                s->scope_wr = (uint8_t)((s->scope_wr + 1u) & (SHRUB_SCOPE_LEN - 1u));
            }
        }

        if (delay_mix_q8 == 0 && delay_energy < 128u) {
            s->delay_tail_active = 0;
        }

        off += sub_n;
    }

    uint8_t active_mask = 0;
    for (int i = 0; i < SHRUB_MAX_VOICES; i++) {
        if (g_voices[i].active) active_mask |= (uint8_t)(1u << i);
    }
    s->active_voices_mask = active_mask;
}
