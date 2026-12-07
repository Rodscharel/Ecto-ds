#ifndef SHRUB_PARAMS_H
#define SHRUB_PARAMS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SHRUB_SAMPLE_RATE    22050
#define SHRUB_MAX_VOICES     4
#define SHRUB_NUM_WAVETABLES 16
#define SHRUB_WT_FRAMES      8
#define SHRUB_WT_SIZE        128
#define SHRUB_NUM_PRESETS    96
#define SHRUB_NUM_SEQ_PATS   24
#define SHRUB_SEQ_STEPS      64

typedef enum {
    CAT_LEAD = 0,
    CAT_BASS,
    CAT_PAD,
    CAT_PLUCK,
    CAT_PIANO,
    CAT_SEQ,
    CAT_COUNT
} SynthCategory;

typedef enum {
    WARP_OFF = 0,
    WARP_SYNC,
    WARP_PWM,
    WARP_BEND,
    WARP_FM,
    WARP_RM,
    WARP_COUNT
} WarpMode;

typedef enum {
    SUB_SIN = 0,
    SUB_TRI,
    SUB_SAW,
    SUB_SQR,
    SUB_COUNT
} SubShape;

typedef enum {
    FLT_LP12 = 0,
    FLT_HP12,
    FLT_BP12,
    FLT_NOTCH,
    FLT_LP24,
    FLT_COUNT
} FilterType;

typedef enum {
    ENV2_DEST_CUTOFF = 0,
    ENV2_DEST_WT1,
    ENV2_DEST_WT2,
    ENV2_DEST_PITCH,
    ENV2_DEST_COUNT
} Env2Dest;

typedef enum {
    LFO_SIN = 0,
    LFO_TRI,
    LFO_SAW,
    LFO_SQR,
    LFO_SH,
    LFO_COUNT
} LfoShape;

typedef enum {
    LFO_DEST_CUTOFF = 0,
    LFO_DEST_WT1,
    LFO_DEST_PITCH,
    LFO_DEST_AMP,
    LFO_DEST_PAN,
    LFO_DEST_COUNT
} LfoDest;

typedef enum {
    SCALE_CHROM = 0,
    SCALE_MAJOR,
    SCALE_MINOR,
    SCALE_DORIAN,
    SCALE_PENT_MAJ,
    SCALE_PENT_MIN,
    SCALE_BLUES,
    SCALE_COUNT
} ScaleType;

typedef enum {
    CHORD_OFF = 0,
    CHORD_TRIAD,
    CHORD_7TH,
    CHORD_SUS2,
    CHORD_5TH,
    CHORD_OCT,
    CHORD_COUNT
} ChordMode;

typedef enum {
    ARP_UP = 0,
    ARP_DOWN,
    ARP_UPDN,
    ARP_RAND,
    ARP_ORDER,
    ARP_COUNT
} ArpMode;

typedef struct {
    char     name[12];
    uint8_t  category;      /* SynthCategory (0..5) */

    /* OSC 1 */
    uint8_t  osc1_wt;       /* 0..15 */
    uint8_t  osc1_pos;      /* 0..127 */
    uint8_t  osc1_warp;     /* 0..5 (WarpMode) */
    uint8_t  osc1_warp_amt; /* 0..127 */
    int8_t   osc1_semi;     /* -24..+24 */
    int8_t   osc1_detune;   /* -64..+63 */
    uint8_t  osc1_level;    /* 0..127 */

    /* OSC 2 */
    uint8_t  osc2_wt;       /* 0..15 */
    uint8_t  osc2_pos;      /* 0..127 */
    uint8_t  osc2_warp;     /* 0..5 */
    uint8_t  osc2_warp_amt; /* 0..127 */
    int8_t   osc2_semi;     /* -24..+24 */
    int8_t   osc2_detune;   /* -64..+63 */
    uint8_t  osc2_level;    /* 0..127 */

    /* SUB & NOISE */
    uint8_t  sub_shape;     /* 0..3 */
    uint8_t  sub_oct;       /* 0 (-1oct), 1 (-2oct) */
    uint8_t  sub_level;     /* 0..127 */
    uint8_t  noise_color;   /* 0=WHT, 1=PNK */
    uint8_t  noise_level;   /* 0..127 */

    /* FILTER */
    uint8_t  flt_type;      /* 0..4 (FilterType) */
    uint8_t  flt_cutoff;    /* 0..127 */
    uint8_t  flt_reso;      /* 0..127 */
    uint8_t  flt_drive;     /* 0..127 */
    int8_t   flt_env2_amt;  /* -64..+63 */

    /* ENV 1 (AMP) */
    uint8_t  env1_a;        /* 0..127 */
    uint8_t  env1_d;        /* 0..127 */
    uint8_t  env1_s;        /* 0..127 */
    uint8_t  env1_r;        /* 0..127 */

    /* ENV 2 (MOD) */
    uint8_t  env2_a;        /* 0..127 */
    uint8_t  env2_d;        /* 0..127 */
    uint8_t  env2_s;        /* 0..127 */
    uint8_t  env2_r;        /* 0..127 */
    uint8_t  env2_dest;     /* 0..3 (Env2Dest) */

    /* LFO 1 */
    uint8_t  lfo_shape;     /* 0..4 (LfoShape) */
    uint8_t  lfo_rate;      /* 0..127 */
    uint8_t  lfo_depth;     /* 0..127 */
    uint8_t  lfo_dest;      /* 0..4 (LfoDest) */

    /* FX */
    uint8_t  fx_dist_drive; /* 0..127 */
    uint8_t  fx_dist_crush; /* 0..127 */
    uint8_t  fx_chorus_mix; /* 0..127 */
    uint8_t  fx_chorus_rate;/* 0..127 */
    uint8_t  fx_delay_mix;  /* 0..127 */
    uint8_t  fx_delay_fb;   /* 0..127 */
    uint8_t  fx_delay_time; /* 0..127 */

    /* PLAY / SCALE / ARP / MACRO */
    uint8_t  poly_mode;     /* 0=POLY, 1=MONO */
    uint8_t  glide;         /* 0..127 */
    uint8_t  scale_type;    /* 0..6 (ScaleType) */
    uint8_t  scale_root;    /* 0..11 (C..B) */
    uint8_t  chord_mode;    /* 0..5 (ChordMode) */
    uint8_t  arp_on;        /* 0..1 */
    uint8_t  arp_mode;      /* 0..4 (ArpMode) */
    uint8_t  arp_div;       /* 0..3 (1/4, 1/8, 1/16, 1/32) */
    uint8_t  arp_gate;      /* 10..127 */
    uint8_t  arp_oct;       /* 1..3 */
    uint8_t  macro_val;     /* 0..127 */
} SynthPatch;

typedef struct {
    uint8_t note;     /* 0..127 */
    uint8_t active;   /* 0 or 1 */
    uint8_t accent;   /* 0 or 1 */
    uint8_t chord;    /* 0 or 1 */
    uint8_t len;      /* 1..64 steps (default 1) */
} SeqStep;

typedef struct {
    uint8_t bpm;
    uint8_t seq_len;
    SeqStep steps[SHRUB_SEQ_STEPS];
} SeqPattern;

typedef struct {
    uint32_t   magic;
    uint16_t   version;
    uint8_t    active_category; /* SynthCategory (0..5) */
    uint8_t    master_vol;      /* 0..127 */
    uint16_t   current_preset;  /* 0..95 */
    uint8_t    bpm;             /* 40..240 */
    uint8_t    seq_len;         /* 1..64 */
    SynthPatch live_patch;
    SeqStep    seq[SHRUB_SEQ_STEPS];
    SynthPatch presets[SHRUB_NUM_PRESETS];
    SeqPattern seq_patterns[SHRUB_NUM_SEQ_PATS];
} PatchBank;

#define PATCH_BANK_MAGIC   0x53485242u /* 'SHRB' */
#define PATCH_BANK_VERSION 4

void bank_init_defaults(PatchBank *bank);
void bank_get_cat_range(uint8_t cat, uint16_t *start, uint16_t *count);
void bank_select_category(PatchBank *bank, uint8_t cat);
void bank_load_preset(PatchBank *bank, uint16_t preset_idx);
void bank_step_preset_in_category(PatchBank *bank, int delta);
void bank_store_live_to_preset(PatchBank *bank, uint16_t preset_idx);
bool bank_save_sd(const PatchBank *bank);
bool bank_load_sd(PatchBank *bank);

const char *cat_get_name(uint8_t cat);
const char *wt_get_name(uint8_t idx);
const char *warp_get_name(uint8_t idx);
const char *sub_get_name(uint8_t idx);
const char *flt_get_name(uint8_t idx);
const char *env2_dest_get_name(uint8_t idx);
const char *lfo_shape_get_name(uint8_t idx);
const char *lfo_dest_get_name(uint8_t idx);
const char *scale_get_name(uint8_t idx);
const char *chord_get_name(uint8_t idx);
const char *arp_mode_get_name(uint8_t idx);
const char *arp_div_get_name(uint8_t idx);
const char *note_get_name(uint8_t note, char *buf4);

#ifdef __cplusplus
}
#endif

#endif /* SHRUB_PARAMS_H */
