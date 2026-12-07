#ifndef SHRUB_DSP_H
#define SHRUB_DSP_H

#include "params.h"
#include "wavetables.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SHRUB_SCOPE_LEN    256
#define SHRUB_CHORUS_LEN   512
#define SHRUB_DELAY_LEN    8192

typedef enum {
    ENV_IDLE = 0,
    ENV_ATTACK,
    ENV_DECAY,
    ENV_SUSTAIN,
    ENV_RELEASE
} EnvStage;

typedef struct {
    EnvStage stage;
    int32_t  level; /* Q30: 0 .. 1<<30 */
} AdsrState;

typedef struct {
    bool     active;
    bool     gate;
    uint8_t  note;
    uint8_t  velocity;
    uint32_t age;

    uint32_t osc1_phase;
    uint32_t osc2_phase;
    uint32_t sub_phase;
    uint32_t inc1_cur;
    uint32_t inc2_cur;
    uint32_t inc1_target;
    uint32_t inc2_target;
    uint32_t sub_inc_target;

    AdsrState env1;
    AdsrState env2;

    int32_t  svf_lp1;
    int32_t  svf_bp1;
    int32_t  svf_lp2;
    int32_t  svf_bp2;

    int16_t  last_l;
    int16_t  last_r;
} SynthVoice;

/* 4 polyphonic voices stored in ARM9 zero-wait-state DTCM */
extern SynthVoice g_voices[SHRUB_MAX_VOICES];

typedef struct SynthEngine {
    PatchBank  bank;

    uint32_t   voice_age_counter;

    /* Global LFO1 */
    uint32_t   lfo_phase;
    int16_t    lfo_sh_val;
    int16_t    lfo_cur_val;

    /* Noise LFSR + pink filter */
    uint32_t   lfsr;
    int32_t    pink_acc;

    /* Stereo Chorus ring buffer (2 KB) */
    int16_t    chorus_buf_l[SHRUB_CHORUS_LEN];
    int16_t    chorus_buf_r[SHRUB_CHORUS_LEN];
    uint32_t   chorus_wr;
    uint32_t   chorus_lfo_phase;

    /* Stereo Ping-Pong Delay ring buffer (32 KB) */
    int16_t    delay_buf_l[SHRUB_DELAY_LEN];
    int16_t    delay_buf_r[SHRUB_DELAY_LEN];
    uint32_t   delay_wr;

    /* Master Volume + De-click + DC blocker + Idle FX optimization state */
    int32_t    limiter_env;
    int32_t    declick_l;
    int32_t    declick_r;
    int32_t    dc_x_l;
    int32_t    dc_y_l;
    int32_t    dc_x_r;
    int32_t    dc_y_r;
    int32_t    delay_cur_samples;
    int32_t    master_smooth_q8;
    uint8_t    delay_tail_active;

    /* Live oscilloscope snapshot for Top Screen */
    int16_t    scope_buf[SHRUB_SCOPE_LEN];
    uint8_t    scope_wr;
    uint8_t    scope_decim;

    /* Single-Synth 64-Step Sequencer & Multi-Note Poly Arpeggiator state */
    bool       seq_playing;
    bool       seq_rec_arm;
    bool       hold_active;
    uint8_t    seq_cur_step;
    uint8_t    seq_edit_step;
    uint8_t    last_seq_note;
    uint8_t    last_arp_note;
    bool       seq_gate_open;
    uint32_t   gate_samples_left;
    uint32_t   voice_gate_left[SHRUB_MAX_VOICES];

    int8_t     held_key_idx;      /* -1 if none */
    uint8_t    held_base_note;
    uint8_t    arp_latch_notes[8];
    uint8_t    arp_latch_count;
    uint8_t    arp_notes[16];
    uint8_t    arp_note_count;
    uint8_t    arp_pos;
    int8_t     arp_dir;
    uint32_t   clock_acc;
    uint8_t    active_voices_mask;
} SynthEngine;

void synth_init(SynthEngine *s);
int  synth_note_on(SynthEngine *s, uint8_t note, uint8_t vel);
void synth_voice_off(SynthEngine *s, int voice_idx);
void synth_note_off(SynthEngine *s, uint8_t note);
void synth_all_notes_off(SynthEngine *s);
void synth_clear_fx_tails(SynthEngine *s);
void synth_render_block(SynthEngine *s, int16_t *out_stereo, int frames);

/* Helpers for UI wavetable visualizer */
int16_t synth_eval_osc1_preview(const SynthPatch *p, uint8_t sample_idx_0_255);
int16_t synth_eval_wt_frame_preview(uint8_t wt_idx, uint8_t frame_0_7, uint8_t sample_idx_0_127);

#ifdef __cplusplus
}
#endif

#endif /* SHRUB_DSP_H */
