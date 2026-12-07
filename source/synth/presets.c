#include "params.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef __NDS__
#include <fat.h>
#endif

static const char *CAT_NAMES[CAT_COUNT] = {
    "LEAD", "BASS", "PAD", "PLUCK", "PIANO", "SEQ"
};

static const uint16_t CAT_OFFSETS[CAT_COUNT] = { 0, 12, 24, 48, 60, 72 };
static const uint16_t CAT_COUNTS[CAT_COUNT]  = { 12, 12, 24, 12, 12, 24 };

static const char *WT_NAMES[SHRUB_NUM_WAVETABLES] = {
    "BASIC SHP", "PWM ANLG",  "FM BELL",   "FORMANT",
    "ACID HRM",  "SUPERSAW",  "DRAWBAR",   "CHIP GB",
    "BITCRUSH",  "RULE 30",   "RULE 90",   "HOLLOW",
    "BRASS",     "METALLIC",  "SUB HARM",  "ALIEN"
};

static const char *WARP_NAMES[WARP_COUNT] = {
    "OFF", "SYNC", "PWM", "BEND", "FM", "RM"
};

static const char *SUB_NAMES[SUB_COUNT] = {
    "SIN", "TRI", "SAW", "SQR"
};

static const char *FLT_NAMES[FLT_COUNT] = {
    "LP12", "HP12", "BP12", "NOTCH", "LP24"
};

static const char *ENV2_DEST_NAMES[ENV2_DEST_COUNT] = {
    "CUTOFF", "WT1POS", "WT2POS", "PITCH"
};

static const char *LFO_SHAPE_NAMES[LFO_COUNT] = {
    "SIN", "TRI", "SAW", "SQR", "S&H"
};

static const char *LFO_DEST_NAMES[LFO_DEST_COUNT] = {
    "CUTOFF", "WT1POS", "PITCH", "AMP", "PAN"
};

static const char *SCALE_NAMES[SCALE_COUNT] = {
    "CHROM", "MAJOR", "MINOR", "DORIAN", "PNT MAJ", "PNT MIN", "BLUES"
};

static const char *CHORD_NAMES[CHORD_COUNT] = {
    "OFF", "TRIAD", "7TH", "SUS2", "5TH", "OCT"
};

static const char *ARP_MODE_NAMES[ARP_COUNT] = {
    "UP", "DOWN", "UP/DN", "RAND", "ORDER"
};

static const char *ARP_DIV_NAMES[4] = {
    "1/4", "1/8", "1/16", "1/32"
};

const char *cat_get_name(uint8_t cat)       { return CAT_NAMES[cat % CAT_COUNT]; }
const char *wt_get_name(uint8_t idx)        { return WT_NAMES[idx % SHRUB_NUM_WAVETABLES]; }
const char *warp_get_name(uint8_t idx)      { return WARP_NAMES[idx % WARP_COUNT]; }
const char *sub_get_name(uint8_t idx)       { return SUB_NAMES[idx % SUB_COUNT]; }
const char *flt_get_name(uint8_t idx)       { return FLT_NAMES[idx % FLT_COUNT]; }
const char *env2_dest_get_name(uint8_t idx) { return ENV2_DEST_NAMES[idx % ENV2_DEST_COUNT]; }
const char *lfo_shape_get_name(uint8_t idx) { return LFO_SHAPE_NAMES[idx % LFO_COUNT]; }
const char *lfo_dest_get_name(uint8_t idx)  { return LFO_DEST_NAMES[idx % LFO_DEST_COUNT]; }
const char *scale_get_name(uint8_t idx)     { return SCALE_NAMES[idx % SCALE_COUNT]; }
const char *chord_get_name(uint8_t idx)     { return CHORD_NAMES[idx % CHORD_COUNT]; }
const char *arp_mode_get_name(uint8_t idx)  { return ARP_MODE_NAMES[idx % ARP_COUNT]; }
const char *arp_div_get_name(uint8_t idx)   { return ARP_DIV_NAMES[idx & 3]; }

const char *note_get_name(uint8_t note, char *buf4) {
    static const char *NN[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    int oct = ((int)note / 12) - 1;
    const char *n = NN[note % 12];
    if (n[1] == '#') {
        buf4[0] = n[0];
        buf4[1] = '#';
        buf4[2] = (char)('0' + (oct < 0 ? 0 : oct));
        buf4[3] = '\0';
    } else {
        buf4[0] = n[0];
        buf4[1] = (char)('0' + (oct < 0 ? 0 : oct));
        buf4[2] = '\0';
        buf4[3] = '\0';
    }
    return buf4;
}

static SynthPatch make_base_patch(const char *name, uint8_t cat) {
    SynthPatch p;
    memset(&p, 0, sizeof(p));
    strncpy(p.name, name, sizeof(p.name) - 1);
    p.category = cat;

    p.osc1_wt = 0; p.osc1_pos = 32; p.osc1_warp = WARP_OFF; p.osc1_warp_amt = 0;
    p.osc1_semi = 0; p.osc1_detune = 0; p.osc1_level = 110;

    p.osc2_wt = 0; p.osc2_pos = 0; p.osc2_warp = WARP_OFF; p.osc2_warp_amt = 0;
    p.osc2_semi = 0; p.osc2_detune = 8; p.osc2_level = 0;

    p.sub_shape = SUB_SIN; p.sub_oct = 0; p.sub_level = 0;
    p.noise_color = 0; p.noise_level = 0;

    p.flt_type = FLT_LP12; p.flt_cutoff = 115; p.flt_reso = 20; p.flt_drive = 10; p.flt_env2_amt = 0;

    p.env1_a = 4; p.env1_d = 45; p.env1_s = 105; p.env1_r = 28;
    p.env2_a = 2; p.env2_d = 40; p.env2_s = 0; p.env2_r = 25; p.env2_dest = ENV2_DEST_CUTOFF;

    p.lfo_shape = LFO_SIN; p.lfo_rate = 38; p.lfo_depth = 0; p.lfo_dest = LFO_DEST_CUTOFF;

    p.fx_dist_drive = 0; p.fx_dist_crush = 0;
    p.fx_chorus_mix = 0; p.fx_chorus_rate = 32;
    p.fx_delay_mix = 0; p.fx_delay_fb = 45; p.fx_delay_time = 52;

    p.poly_mode = 0; p.glide = 0;
    p.scale_type = SCALE_CHROM; p.scale_root = 0; p.chord_mode = CHORD_OFF;
    p.arp_on = 0; p.arp_mode = ARP_UP; p.arp_div = 2; p.arp_gate = 75; p.arp_oct = 1;
    p.macro_val = 64;
    return p;
}

static void set_pat(SeqPattern *pat, uint8_t bpm, uint8_t len,
                    const uint8_t notes[16], const uint8_t act[16],
                    const uint8_t acc[16], const uint8_t chd[16]) {
    pat->bpm = bpm;
    pat->seq_len = (len < 1 || len > SHRUB_SEQ_STEPS) ? 16 : len;
    for (int i = 0; i < SHRUB_SEQ_STEPS; i++) {
        int src = i & 15;
        uint8_t step_len = 1u;
        if (act[src] && chd[src]) {
            uint8_t span = 1u;
            for (int k = 1; k < 8 && (src + k) < 16; k++) {
                if (act[src + k]) break;
                span++;
            }
            step_len = span;
        }
        pat->steps[i].note   = notes[src];
        pat->steps[i].active = act[src];
        pat->steps[i].accent = acc[src];
        pat->steps[i].chord  = chd[src];
        pat->steps[i].len    = step_len;
    }
}

void bank_get_cat_range(uint8_t cat, uint16_t *start, uint16_t *count) {
    if (cat >= CAT_COUNT) cat = 0;
    *start = CAT_OFFSETS[cat];
    *count = CAT_COUNTS[cat];
}

void bank_load_preset(PatchBank *bank, uint16_t preset_idx) {
    if (preset_idx >= SHRUB_NUM_PRESETS) preset_idx = 0;
    bank->current_preset = preset_idx;
    bank->live_patch = bank->presets[preset_idx];
    bank->active_category = bank->live_patch.category % CAT_COUNT;

    if (preset_idx >= CAT_OFFSETS[CAT_SEQ]) {
        uint16_t pat_idx = preset_idx - CAT_OFFSETS[CAT_SEQ];
        if (pat_idx < SHRUB_NUM_SEQ_PATS) {
            const SeqPattern *pat = &bank->seq_patterns[pat_idx];
            bank->bpm = pat->bpm;
            bank->seq_len = pat->seq_len;
            memcpy(bank->seq, pat->steps, sizeof(bank->seq));
        }
    }
}

void bank_select_category(PatchBank *bank, uint8_t cat) {
    cat = (uint8_t)(cat % CAT_COUNT);
    bank->active_category = cat;
    bank_load_preset(bank, CAT_OFFSETS[cat]);
}

void bank_step_preset_in_category(PatchBank *bank, int delta) {
    uint16_t start = 0, count = 12;
    bank_get_cat_range(bank->active_category, &start, &count);
    int rel = (int)bank->current_preset - (int)start;
    if (rel < 0 || rel >= (int)count) rel = 0;
    rel = (rel + delta) % (int)count;
    if (rel < 0) rel += (int)count;
    bank_load_preset(bank, (uint16_t)(start + rel));
}

void bank_store_live_to_preset(PatchBank *bank, uint16_t preset_idx) {
    if (preset_idx >= SHRUB_NUM_PRESETS) preset_idx = 0;
    bank->live_patch.category = bank->presets[preset_idx].category;
    bank->presets[preset_idx] = bank->live_patch;
    bank->current_preset = preset_idx;
    if (preset_idx >= CAT_OFFSETS[CAT_SEQ]) {
        uint16_t pat_idx = preset_idx - CAT_OFFSETS[CAT_SEQ];
        if (pat_idx < SHRUB_NUM_SEQ_PATS) {
            bank->seq_patterns[pat_idx].bpm = bank->bpm;
            bank->seq_patterns[pat_idx].seq_len = bank->seq_len;
            memcpy(bank->seq_patterns[pat_idx].steps, bank->seq, sizeof(bank->seq));
        }
    }
}

void bank_init_defaults(PatchBank *bank) {
    memset(bank, 0, sizeof(*bank));
    bank->magic = PATCH_BANK_MAGIC;
    bank->version = PATCH_BANK_VERSION;
    bank->master_vol = 110;
    bank->bpm = 120;
    bank->seq_len = 16;

    /* =====================================================================
     * CATEGORY 0: LEAD (12 Presets: 0..11)
     * ===================================================================== */
    {
        SynthPatch p = make_base_patch("INIT SAW", CAT_LEAD);
        p.osc1_wt = 0; p.osc1_pos = 76; p.osc2_wt = 0; p.osc2_pos = 76; p.osc2_detune = 9; p.osc2_level = 70;
        p.flt_cutoff = 108; p.flt_reso = 24;
        bank->presets[0] = p;
    }
    {
        SynthPatch p = make_base_patch("SUPER SAW", CAT_LEAD);
        p.osc1_wt = 5; p.osc1_pos = 96; p.osc1_detune = -18;
        p.osc2_wt = 5; p.osc2_pos = 104; p.osc2_detune = 18; p.osc2_level = 100;
        p.sub_shape = SUB_SAW; p.sub_level = 45; p.flt_cutoff = 104; p.fx_chorus_mix = 68; p.fx_delay_mix = 34;
        bank->presets[1] = p;
    }
    {
        SynthPatch p = make_base_patch("CHIP GB", CAT_LEAD);
        p.osc1_wt = 7; p.osc1_pos = 38; p.osc1_warp = WARP_PWM; p.osc1_warp_amt = 44;
        p.osc2_wt = 7; p.osc2_pos = 90; p.osc2_semi = 12; p.osc2_level = 45;
        p.lfo_shape = LFO_SIN; p.lfo_rate = 76; p.lfo_depth = 14; p.lfo_dest = LFO_DEST_PITCH;
        p.fx_dist_crush = 22; p.fx_delay_mix = 24; p.fx_delay_time = 28;
        bank->presets[2] = p;
    }
    {
        SynthPatch p = make_base_patch("NES PULSE", CAT_LEAD);
        p.osc1_wt = 7; p.osc1_pos = 24; p.osc2_wt = 7; p.osc2_pos = 56; p.osc2_detune = 5; p.osc2_level = 55;
        p.env1_a = 0; p.env1_d = 24; p.env1_s = 90; p.env1_r = 10;
        p.arp_on = 1; p.arp_mode = ARP_UP; p.arp_div = 3; p.chord_mode = CHORD_TRIAD;
        bank->presets[3] = p;
    }
    {
        SynthPatch p = make_base_patch("SYNC LEAD", CAT_LEAD);
        p.osc1_wt = 0; p.osc1_pos = 84; p.osc1_warp = WARP_SYNC; p.osc1_warp_amt = 74;
        p.flt_cutoff = 92; p.flt_reso = 38; p.env2_d = 46; p.env2_s = 25; p.env2_dest = ENV2_DEST_WT1; p.flt_env2_amt = 48;
        p.glide = 22; p.fx_delay_mix = 38;
        bank->presets[4] = p;
    }
    {
        SynthPatch p = make_base_patch("VOCAL LD", CAT_LEAD);
        p.osc1_wt = 3; p.osc1_pos = 64; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 42;
        p.osc2_wt = 3; p.osc2_pos = 28; p.osc2_detune = 10; p.osc2_level = 72;
        p.flt_type = FLT_BP12; p.flt_cutoff = 78; p.flt_reso = 44;
        p.lfo_rate = 58; p.lfo_depth = 34; p.lfo_dest = LFO_DEST_WT1; p.fx_chorus_mix = 46; p.fx_delay_mix = 40;
        bank->presets[5] = p;
    }
    {
        SynthPatch p = make_base_patch("CYBER LD", CAT_LEAD);
        p.osc1_wt = 1; p.osc1_pos = 72; p.osc1_warp = WARP_PWM; p.osc1_warp_amt = 66;
        p.osc2_wt = 8; p.osc2_pos = 40; p.osc2_semi = 7; p.osc2_level = 58;
        p.flt_type = FLT_LP24; p.flt_cutoff = 88; p.flt_reso = 42; p.fx_dist_drive = 22; p.fx_delay_mix = 44;
        bank->presets[6] = p;
    }
    {
        SynthPatch p = make_base_patch("GLIDE SQR", CAT_LEAD);
        p.osc1_wt = 0; p.osc1_pos = 127; p.osc2_wt = 1; p.osc2_pos = 64; p.osc2_detune = 10; p.osc2_level = 75;
        p.flt_cutoff = 76; p.flt_reso = 28; p.poly_mode = 1; p.glide = 42; p.fx_chorus_mix = 44; p.fx_delay_mix = 38;
        bank->presets[7] = p;
    }
    {
        SynthPatch p = make_base_patch("ACID LEAD", CAT_LEAD);
        p.osc1_wt = 4; p.osc1_pos = 92; p.osc1_warp = WARP_SYNC; p.osc1_warp_amt = 48;
        p.flt_type = FLT_LP24; p.flt_cutoff = 42; p.flt_reso = 88; p.flt_drive = 58; p.flt_env2_amt = 58;
        p.env2_d = 30; p.fx_dist_drive = 36; p.fx_delay_mix = 42;
        bank->presets[8] = p;
    }
    {
        SynthPatch p = make_base_patch("BRASS LD", CAT_LEAD);
        p.osc1_wt = 12; p.osc1_pos = 64; p.osc2_wt = 12; p.osc2_pos = 48; p.osc2_detune = 12; p.osc2_level = 82;
        p.flt_type = FLT_LP24; p.flt_cutoff = 52; p.flt_reso = 24; p.flt_env2_amt = 52;
        p.env1_a = 12; p.env2_a = 10; p.env2_d = 48; p.env2_s = 60; p.fx_chorus_mix = 46;
        bank->presets[9] = p;
    }
    {
        SynthPatch p = make_base_patch("TRANCE LD", CAT_LEAD);
        p.osc1_wt = 5; p.osc1_pos = 110; p.osc1_detune = -14;
        p.osc2_wt = 5; p.osc2_pos = 110; p.osc2_semi = 12; p.osc2_detune = 14; p.osc2_level = 76;
        p.flt_cutoff = 98; p.flt_reso = 32; p.fx_chorus_mix = 64; p.fx_delay_mix = 54; p.fx_delay_fb = 58;
        bank->presets[10] = p;
    }
    {
        SynthPatch p = make_base_patch("SOLINA LD", CAT_LEAD);
        p.osc1_wt = 1; p.osc1_pos = 58; p.osc2_wt = 5; p.osc2_pos = 64; p.osc2_detune = 16; p.osc2_level = 80;
        p.lfo_rate = 54; p.lfo_depth = 24; p.lfo_dest = LFO_DEST_PITCH;
        p.fx_chorus_mix = 82; p.fx_chorus_rate = 44; p.fx_delay_mix = 36;
        bank->presets[11] = p;
    }

    /* =====================================================================
     * CATEGORY 1: BASS (12 Presets: 12..23)
     * ===================================================================== */
    {
        SynthPatch p = make_base_patch("REESE BAS", CAT_BASS);
        p.osc1_wt = 5; p.osc1_pos = 64; p.osc1_detune = -14; p.osc1_semi = -12;
        p.osc2_wt = 5; p.osc2_pos = 64; p.osc2_detune = 15; p.osc2_semi = -12; p.osc2_level = 105;
        p.sub_shape = SUB_SIN; p.sub_level = 85; p.flt_type = FLT_LP24; p.flt_cutoff = 50; p.flt_drive = 48;
        p.lfo_rate = 24; p.lfo_depth = 34; p.poly_mode = 1; p.glide = 24; p.fx_dist_drive = 34;
        bank->presets[12] = p;
    }
    {
        SynthPatch p = make_base_patch("ACID 303", CAT_BASS);
        p.osc1_wt = 4; p.osc1_pos = 88; p.osc1_warp = WARP_SYNC; p.osc1_warp_amt = 32; p.osc1_semi = -12;
        p.flt_type = FLT_LP24; p.flt_cutoff = 30; p.flt_reso = 96; p.flt_drive = 64; p.flt_env2_amt = 60;
        p.env1_d = 38; p.env1_s = 0; p.env2_d = 26; p.poly_mode = 1; p.glide = 16; p.fx_dist_drive = 48;
        bank->presets[13] = p;
    }
    {
        SynthPatch p = make_base_patch("SUB WOBBL", CAT_BASS);
        p.osc1_wt = 15; p.osc1_pos = 54; p.osc1_warp = WARP_FM; p.osc1_warp_amt = 48; p.osc1_semi = -12;
        p.sub_shape = SUB_SQR; p.sub_level = 100; p.flt_type = FLT_LP24; p.flt_cutoff = 44; p.flt_reso = 68;
        p.lfo_rate = 66; p.lfo_depth = 88; p.fx_dist_drive = 44;
        bank->presets[14] = p;
    }
    {
        SynthPatch p = make_base_patch("DONK FM", CAT_BASS);
        p.osc1_wt = 2; p.osc1_pos = 48; p.osc1_warp = WARP_FM; p.osc1_warp_amt = 64; p.osc1_semi = -12;
        p.osc2_level = 45; p.flt_cutoff = 72; p.flt_reso = 36; p.flt_env2_amt = 48;
        p.env1_d = 36; p.env1_s = 0; p.env2_d = 18;
        bank->presets[15] = p;
    }
    {
        SynthPatch p = make_base_patch("NEURO BAS", CAT_BASS);
        p.osc1_wt = 13; p.osc1_pos = 64; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 74; p.osc1_semi = -12;
        p.osc2_wt = 5; p.osc2_pos = 90; p.osc2_semi = -12; p.osc2_detune = 16; p.osc2_level = 85;
        p.flt_type = FLT_NOTCH; p.flt_cutoff = 56; p.flt_reso = 74; p.flt_drive = 64;
        p.lfo_shape = LFO_TRI; p.lfo_rate = 44; p.lfo_depth = 68; p.poly_mode = 1; p.glide = 28; p.fx_dist_drive = 58;
        bank->presets[16] = p;
    }
    {
        SynthPatch p = make_base_patch("MOOG SUB", CAT_BASS);
        p.osc1_wt = 0; p.osc1_pos = 84; p.osc1_semi = -12;
        p.osc2_wt = 1; p.osc2_pos = 50; p.osc2_semi = -12; p.osc2_detune = 6; p.osc2_level = 82;
        p.sub_shape = SUB_SAW; p.sub_level = 74; p.flt_type = FLT_LP24; p.flt_cutoff = 46; p.flt_reso = 32;
        p.flt_env2_amt = 46; p.env1_s = 72; p.env2_d = 34; p.env2_s = 20; p.poly_mode = 1; p.glide = 12;
        bank->presets[17] = p;
    }
    {
        SynthPatch p = make_base_patch("SLAP WT", CAT_BASS);
        p.osc1_wt = 14; p.osc1_pos = 72; p.osc1_warp = WARP_PWM; p.osc1_warp_amt = 48; p.osc1_semi = -12;
        p.flt_cutoff = 42; p.flt_reso = 44; p.flt_env2_amt = 56; p.env1_d = 42; p.env1_s = 16; p.env2_d = 24;
        bank->presets[18] = p;
    }
    {
        SynthPatch p = make_base_patch("GROWLER", CAT_BASS);
        p.osc1_wt = 3; p.osc1_pos = 34; p.osc1_warp = WARP_FM; p.osc1_warp_amt = 78; p.osc1_semi = -12;
        p.osc2_wt = 15; p.osc2_pos = 64; p.osc2_semi = -24; p.osc2_level = 70;
        p.flt_type = FLT_BP12; p.flt_cutoff = 48; p.flt_reso = 70; p.flt_drive = 74;
        p.lfo_shape = LFO_SAW; p.lfo_rate = 52; p.lfo_depth = 76; p.lfo_dest = LFO_DEST_WT1; p.fx_dist_drive = 50;
        bank->presets[19] = p;
    }
    {
        SynthPatch p = make_base_patch("808 SUB", CAT_BASS);
        p.osc1_wt = 0; p.osc1_pos = 0; p.osc1_semi = -12;
        p.sub_shape = SUB_SIN; p.sub_level = 90; p.flt_cutoff = 54; p.flt_drive = 36;
        p.env1_a = 0; p.env1_d = 68; p.env1_s = 0; p.env1_r = 36;
        p.env2_d = 10; p.env2_dest = ENV2_DEST_PITCH; p.flt_env2_amt = 32; p.poly_mode = 1;
        bank->presets[20] = p;
    }
    {
        SynthPatch p = make_base_patch("GARAGE BS", CAT_BASS);
        p.osc1_wt = 6; p.osc1_pos = 48; p.osc1_semi = -12;
        p.osc2_wt = 0; p.osc2_pos = 127; p.osc2_semi = -5; p.osc2_level = 64;
        p.flt_type = FLT_LP24; p.flt_cutoff = 38; p.flt_reso = 36; p.flt_env2_amt = 48;
        p.env1_d = 38; p.env1_s = 22; p.env2_d = 22;
        bank->presets[21] = p;
    }
    {
        SynthPatch p = make_base_patch("WAVE OCT", CAT_BASS);
        p.osc1_wt = 14; p.osc1_pos = 64; p.osc1_semi = -12;
        p.osc2_wt = 14; p.osc2_pos = 96; p.osc2_semi = 0; p.osc2_level = 60;
        p.flt_cutoff = 62; p.flt_reso = 28; p.fx_chorus_mix = 24;
        bank->presets[22] = p;
    }
    {
        SynthPatch p = make_base_patch("DIRTY 303", CAT_BASS);
        p.osc1_wt = 4; p.osc1_pos = 108; p.osc1_semi = -12;
        p.flt_type = FLT_LP24; p.flt_cutoff = 36; p.flt_reso = 102; p.flt_drive = 82; p.flt_env2_amt = 58;
        p.env1_d = 34; p.env1_s = 0; p.env2_d = 24; p.fx_dist_drive = 68; p.poly_mode = 1; p.glide = 14;
        bank->presets[23] = p;
    }

    /* =====================================================================
     * CATEGORY 2: PAD (24 Rich Evolving Presets: 24..47)
     * Inspired by Serum / Juno / CS80 / Tape / Ambient Wavetable synthesis
     * ===================================================================== */
    { /* P25: LUSH PAD */
        SynthPatch p = make_base_patch("LUSH PAD", CAT_PAD);
        p.osc1_wt = 3; p.osc1_pos = 44; p.osc1_detune = -10; p.osc1_level = 95;
        p.osc2_wt = 5; p.osc2_pos = 72; p.osc2_detune = 12; p.osc2_level = 90;
        p.flt_type = FLT_LP12; p.flt_cutoff = 68; p.flt_reso = 24; p.flt_env2_amt = 28;
        p.env1_a = 58; p.env1_d = 64; p.env1_s = 98; p.env1_r = 78;
        p.env2_a = 50; p.env2_d = 70; p.env2_s = 60; p.env2_r = 70;
        p.lfo_shape = LFO_TRI; p.lfo_rate = 18; p.lfo_depth = 38; p.lfo_dest = LFO_DEST_WT1;
        p.fx_chorus_mix = 78; p.fx_chorus_rate = 24; p.fx_delay_mix = 52; p.fx_delay_fb = 58;
        bank->presets[24] = p;
    }
    { /* P26: JUNO PWM */
        SynthPatch p = make_base_patch("JUNO PWM", CAT_PAD);
        p.osc1_wt = 1; p.osc1_pos = 52; p.osc1_warp = WARP_PWM; p.osc1_warp_amt = 48; p.osc1_detune = -8;
        p.osc2_wt = 1; p.osc2_pos = 78; p.osc2_detune = 8; p.osc2_level = 82;
        p.sub_shape = SUB_SQR; p.sub_level = 36;
        p.flt_type = FLT_LP24; p.flt_cutoff = 62; p.flt_reso = 22; p.flt_env2_amt = 24;
        p.env1_a = 44; p.env1_s = 96; p.env1_r = 70;
        p.lfo_shape = LFO_SIN; p.lfo_rate = 22; p.lfo_depth = 42; p.lfo_dest = LFO_DEST_WT1;
        p.fx_chorus_mix = 86; p.fx_chorus_rate = 34; p.fx_delay_mix = 38;
        bank->presets[25] = p;
    }
    { /* P27: CS80 BLAD */
        SynthPatch p = make_base_patch("CS80 BLAD", CAT_PAD);
        p.osc1_wt = 12; p.osc1_pos = 64; p.osc1_detune = -12;
        p.osc2_wt = 5; p.osc2_pos = 82; p.osc2_detune = 14; p.osc2_level = 88;
        p.flt_type = FLT_LP24; p.flt_cutoff = 42; p.flt_reso = 28; p.flt_env2_amt = 46;
        p.env1_a = 62; p.env1_d = 76; p.env1_s = 92; p.env1_r = 86;
        p.env2_a = 68; p.env2_d = 82; p.env2_s = 50; p.env2_r = 76;
        p.lfo_shape = LFO_SIN; p.lfo_rate = 28; p.lfo_depth = 14; p.lfo_dest = LFO_DEST_PITCH;
        p.fx_chorus_mix = 68; p.fx_delay_mix = 62; p.fx_delay_fb = 64;
        bank->presets[26] = p;
    }
    { /* P28: WARM STR */
        SynthPatch p = make_base_patch("WARM STR", CAT_PAD);
        p.osc1_wt = 12; p.osc1_pos = 52; p.osc1_detune = -12;
        p.osc2_wt = 5; p.osc2_pos = 64; p.osc2_detune = 12; p.osc2_level = 85;
        p.flt_cutoff = 72; p.flt_reso = 20;
        p.env1_a = 48; p.env1_d = 54; p.env1_s = 104; p.env1_r = 72;
        p.fx_chorus_mix = 74; p.fx_delay_mix = 32;
        bank->presets[27] = p;
    }
    { /* P29: CHOIR WT */
        SynthPatch p = make_base_patch("CHOIR WT", CAT_PAD);
        p.osc1_wt = 3; p.osc1_pos = 74;
        p.osc2_wt = 3; p.osc2_pos = 24; p.osc2_detune = 10; p.osc2_level = 82;
        p.noise_color = 1; p.noise_level = 16;
        p.flt_cutoff = 82; p.flt_reso = 32;
        p.env1_a = 54; p.env1_s = 102; p.env1_r = 74;
        p.lfo_rate = 34; p.lfo_depth = 28; p.lfo_dest = LFO_DEST_WT1;
        p.fx_chorus_mix = 68; p.fx_delay_mix = 48;
        bank->presets[28] = p;
    }
    { /* P30: TAPE LOFI */
        SynthPatch p = make_base_patch("TAPE LOFI", CAT_PAD);
        p.osc1_wt = 1; p.osc1_pos = 48; p.osc1_detune = -8;
        p.osc2_wt = 6; p.osc2_pos = 52; p.osc2_detune = 9; p.osc2_level = 74;
        p.noise_color = 1; p.noise_level = 24;
        p.flt_type = FLT_LP24; p.flt_cutoff = 54; p.flt_reso = 24;
        p.env1_a = 40; p.env1_s = 96; p.env1_r = 68;
        p.lfo_shape = LFO_TRI; p.lfo_rate = 24; p.lfo_depth = 22; p.lfo_dest = LFO_DEST_PITCH;
        p.fx_chorus_mix = 54; p.fx_delay_mix = 42;
        bank->presets[29] = p;
    }
    { /* P31: GLACIAL */
        SynthPatch p = make_base_patch("GLACIAL", CAT_PAD);
        p.osc1_wt = 11; p.osc1_pos = 88; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 40;
        p.osc2_wt = 2; p.osc2_pos = 64; p.osc2_semi = 12; p.osc2_level = 64;
        p.flt_type = FLT_HP12; p.flt_cutoff = 26; p.flt_reso = 34;
        p.env1_a = 64; p.env1_s = 90; p.env1_r = 88;
        p.lfo_rate = 14; p.lfo_depth = 44; p.lfo_dest = LFO_DEST_WT1;
        p.fx_chorus_mix = 68; p.fx_delay_mix = 72; p.fx_delay_fb = 68;
        bank->presets[30] = p;
    }
    { /* P32: DARK DRON */
        SynthPatch p = make_base_patch("DARK DRON", CAT_PAD);
        p.osc1_wt = 13; p.osc1_pos = 76; p.osc1_warp = WARP_RM; p.osc1_warp_amt = 60;
        p.osc2_wt = 10; p.osc2_pos = 60; p.osc2_semi = -12; p.osc2_detune = -12; p.osc2_level = 85;
        p.noise_color = 1; p.noise_level = 32;
        p.flt_type = FLT_BP12; p.flt_cutoff = 52; p.flt_reso = 74;
        p.env1_a = 68; p.env1_s = 110; p.env1_r = 90;
        p.lfo_shape = LFO_SH; p.lfo_rate = 28; p.lfo_depth = 48; p.lfo_dest = LFO_DEST_CUTOFF;
        p.fx_chorus_mix = 60; p.fx_delay_mix = 64; p.fx_delay_fb = 70;
        bank->presets[31] = p;
    }
    { /* P33: HOLLOW FL */
        SynthPatch p = make_base_patch("HOLLOW FL", CAT_PAD);
        p.osc1_wt = 11; p.osc1_pos = 48; p.osc1_warp = WARP_PWM; p.osc1_warp_amt = 36;
        p.osc2_wt = 11; p.osc2_pos = 80; p.osc2_detune = 14; p.osc2_level = 78;
        p.flt_cutoff = 64; p.flt_reso = 40;
        p.env1_a = 48; p.env1_s = 92; p.env1_r = 74;
        p.lfo_rate = 18; p.lfo_depth = 30; p.lfo_dest = LFO_DEST_PAN;
        p.fx_chorus_mix = 72; p.fx_delay_mix = 46;
        bank->presets[32] = p;
    }
    { /* P34: CYBER NOR */
        SynthPatch p = make_base_patch("CYBER NOR", CAT_PAD);
        p.osc1_wt = 8; p.osc1_pos = 58; p.osc1_warp = WARP_SYNC; p.osc1_warp_amt = 34;
        p.osc2_wt = 5; p.osc2_pos = 76; p.osc2_detune = 12; p.osc2_level = 84;
        p.flt_type = FLT_LP24; p.flt_cutoff = 58; p.flt_reso = 36; p.flt_env2_amt = 36;
        p.env1_a = 46; p.env1_s = 96; p.env1_r = 72; p.env2_a = 44; p.env2_d = 68;
        p.fx_chorus_mix = 66; p.fx_delay_mix = 54;
        bank->presets[33] = p;
    }
    { /* P35: EVOLVE WT */
        SynthPatch p = make_base_patch("EVOLVE WT", CAT_PAD);
        p.osc1_wt = 15; p.osc1_pos = 32; p.osc1_warp = WARP_FM; p.osc1_warp_amt = 38;
        p.osc2_wt = 3; p.osc2_pos = 88; p.osc2_detune = -11; p.osc2_level = 80;
        p.flt_type = FLT_LP12; p.flt_cutoff = 66; p.flt_reso = 44;
        p.env1_a = 60; p.env1_s = 100; p.env1_r = 82;
        p.lfo_shape = LFO_TRI; p.lfo_rate = 16; p.lfo_depth = 68; p.lfo_dest = LFO_DEST_WT1;
        p.fx_chorus_mix = 70; p.fx_delay_mix = 58;
        bank->presets[34] = p;
    }
    { /* P36: SHIMMER */
        SynthPatch p = make_base_patch("SHIMMER", CAT_PAD);
        p.osc1_wt = 2; p.osc1_pos = 64;
        p.osc2_wt = 11; p.osc2_pos = 96; p.osc2_semi = 12; p.osc2_detune = 8; p.osc2_level = 76;
        p.flt_type = FLT_NOTCH; p.flt_cutoff = 68; p.flt_reso = 44;
        p.env1_a = 40; p.env1_s = 88; p.env1_r = 84;
        p.fx_chorus_mix = 62; p.fx_delay_mix = 72; p.fx_delay_fb = 68;
        bank->presets[35] = p;
    }
    { /* P37: ALIEN ATM */
        SynthPatch p = make_base_patch("ALIEN ATM", CAT_PAD);
        p.osc1_wt = 15; p.osc1_pos = 54; p.osc1_warp = WARP_RM; p.osc1_warp_amt = 68;
        p.osc2_wt = 13; p.osc2_pos = 40; p.osc2_semi = 7; p.osc2_level = 72;
        p.flt_type = FLT_BP12; p.flt_cutoff = 56; p.flt_reso = 62;
        p.env1_a = 64; p.env1_s = 94; p.env1_r = 86;
        p.lfo_shape = LFO_SIN; p.lfo_rate = 20; p.lfo_depth = 56; p.lfo_dest = LFO_DEST_CUTOFF;
        p.fx_delay_mix = 68; p.fx_delay_fb = 72;
        bank->presets[36] = p;
    }
    { /* P38: DUB WASH */
        SynthPatch p = make_base_patch("DUB WASH", CAT_PAD);
        p.osc1_wt = 1; p.osc1_pos = 40; p.noise_color = 1; p.noise_level = 28;
        p.flt_type = FLT_LP24; p.flt_cutoff = 42; p.flt_reso = 48;
        p.env1_a = 44; p.env1_s = 86; p.env1_r = 76;
        p.chord_mode = CHORD_7TH; p.scale_type = SCALE_MINOR;
        p.lfo_rate = 22; p.lfo_depth = 34; p.lfo_dest = LFO_DEST_CUTOFF;
        p.fx_chorus_mix = 52; p.fx_delay_mix = 76; p.fx_delay_fb = 74; p.fx_delay_time = 64;
        bank->presets[37] = p;
    }
    { /* P39: SWELL BRS */
        SynthPatch p = make_base_patch("SWELL BRS", CAT_PAD);
        p.osc1_wt = 12; p.osc1_pos = 72; p.osc1_detune = -9;
        p.osc2_wt = 12; p.osc2_pos = 88; p.osc2_detune = 9; p.osc2_level = 84;
        p.flt_type = FLT_LP24; p.flt_cutoff = 36; p.flt_reso = 26; p.flt_env2_amt = 52;
        p.env1_a = 62; p.env1_s = 98; p.env1_r = 64; p.env2_a = 66; p.env2_d = 70; p.env2_s = 54;
        p.fx_chorus_mix = 64; p.fx_delay_mix = 44;
        bank->presets[38] = p;
    }
    { /* P40: CATHEDRAL */
        SynthPatch p = make_base_patch("CATHEDRAL", CAT_PAD);
        p.osc1_wt = 6; p.osc1_pos = 74; p.osc2_wt = 6; p.osc2_pos = 44; p.osc2_semi = 12; p.osc2_level = 68;
        p.flt_cutoff = 74; p.flt_reso = 18;
        p.env1_a = 52; p.env1_s = 106; p.env1_r = 82;
        p.fx_chorus_mix = 74; p.fx_delay_mix = 66; p.fx_delay_fb = 64;
        bank->presets[39] = p;
    }
    { /* P41: DEEP SUBP */
        SynthPatch p = make_base_patch("DEEP SUBP", CAT_PAD);
        p.osc1_wt = 14; p.osc1_pos = 28; p.sub_shape = SUB_SIN; p.sub_level = 84;
        p.flt_type = FLT_LP24; p.flt_cutoff = 48; p.flt_reso = 22;
        p.env1_a = 54; p.env1_s = 104; p.env1_r = 76;
        p.lfo_rate = 16; p.lfo_depth = 26; p.lfo_dest = LFO_DEST_CUTOFF;
        p.fx_chorus_mix = 58; p.fx_delay_mix = 40;
        bank->presets[40] = p;
    }
    { /* P42: GLASS HRM */
        SynthPatch p = make_base_patch("GLASS HRM", CAT_PAD);
        p.osc1_wt = 2; p.osc1_pos = 54; p.osc1_warp = WARP_FM; p.osc1_warp_amt = 28;
        p.osc2_wt = 11; p.osc2_pos = 84; p.osc2_semi = 19; p.osc2_level = 48;
        p.flt_cutoff = 92; p.flt_reso = 30;
        p.env1_a = 42; p.env1_s = 86; p.env1_r = 78;
        p.fx_chorus_mix = 62; p.fx_delay_mix = 58;
        bank->presets[41] = p;
    }
    { /* P43: VAPOR DRM */
        SynthPatch p = make_base_patch("VAPOR DRM", CAT_PAD);
        p.osc1_wt = 5; p.osc1_pos = 56; p.osc1_detune = -10;
        p.osc2_wt = 1; p.osc2_pos = 64; p.osc2_detune = 10; p.osc2_level = 80;
        p.flt_type = FLT_LP12; p.flt_cutoff = 52; p.flt_reso = 28;
        p.env1_a = 46; p.env1_s = 94; p.env1_r = 74;
        p.lfo_shape = LFO_SIN; p.lfo_rate = 20; p.lfo_depth = 20; p.lfo_dest = LFO_DEST_PITCH;
        p.chord_mode = CHORD_7TH; p.fx_chorus_mix = 84; p.fx_delay_mix = 52;
        bank->presets[42] = p;
    }
    { /* P44: METAL SWM */
        SynthPatch p = make_base_patch("METAL SWM", CAT_PAD);
        p.osc1_wt = 13; p.osc1_pos = 48; p.osc1_detune = -14;
        p.osc2_wt = 13; p.osc2_pos = 88; p.osc2_detune = 14; p.osc2_level = 82;
        p.flt_type = FLT_BP12; p.flt_cutoff = 66; p.flt_reso = 54;
        p.env1_a = 58; p.env1_s = 94; p.env1_r = 80;
        p.lfo_rate = 26; p.lfo_depth = 42; p.lfo_dest = LFO_DEST_WT1;
        p.fx_chorus_mix = 66; p.fx_delay_mix = 56;
        bank->presets[43] = p;
    }
    { /* P45: RULE30 AM */
        SynthPatch p = make_base_patch("RULE30 AM", CAT_PAD);
        p.osc1_wt = 9; p.osc1_pos = 40; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 48;
        p.osc2_wt = 10; p.osc2_pos = 72; p.osc2_detune = 10; p.osc2_level = 72;
        p.flt_type = FLT_LP24; p.flt_cutoff = 58; p.flt_reso = 36;
        p.env1_a = 56; p.env1_s = 90; p.env1_r = 82;
        p.lfo_rate = 18; p.lfo_depth = 52; p.lfo_dest = LFO_DEST_WT1;
        p.fx_chorus_mix = 64; p.fx_delay_mix = 64;
        bank->presets[44] = p;
    }
    { /* P46: COSMIC NT */
        SynthPatch p = make_base_patch("COSMIC NT", CAT_PAD);
        p.osc1_wt = 4; p.osc1_pos = 44; p.osc2_wt = 11; p.osc2_pos = 72; p.osc2_semi = 7; p.osc2_level = 68;
        p.flt_type = FLT_LP12; p.flt_cutoff = 62; p.flt_reso = 38;
        p.env1_a = 54; p.env1_s = 92; p.env1_r = 84;
        p.lfo_rate = 14; p.lfo_depth = 34; p.lfo_dest = LFO_DEST_PAN;
        p.fx_chorus_mix = 76; p.fx_delay_mix = 68; p.fx_delay_fb = 66;
        bank->presets[45] = p;
    }
    { /* P47: VELVET PL */
        SynthPatch p = make_base_patch("VELVET PL", CAT_PAD);
        p.osc1_wt = 0; p.osc1_pos = 34; p.osc1_detune = -7;
        p.osc2_wt = 0; p.osc2_pos = 58; p.osc2_detune = 7; p.osc2_level = 84;
        p.flt_type = FLT_LP24; p.flt_cutoff = 56; p.flt_reso = 18;
        p.env1_a = 46; p.env1_s = 100; p.env1_r = 72;
        p.fx_chorus_mix = 72; p.fx_delay_mix = 44;
        bank->presets[46] = p;
    }
    { /* P48: OCEAN WAV */
        SynthPatch p = make_base_patch("OCEAN WAV", CAT_PAD);
        p.osc1_wt = 14; p.osc1_pos = 36; p.noise_color = 1; p.noise_level = 42;
        p.osc2_wt = 11; p.osc2_pos = 64; p.osc2_detune = 12; p.osc2_level = 64;
        p.flt_type = FLT_LP12; p.flt_cutoff = 46; p.flt_reso = 32;
        p.env1_a = 72; p.env1_s = 96; p.env1_r = 88;
        p.lfo_shape = LFO_SIN; p.lfo_rate = 12; p.lfo_depth = 52; p.lfo_dest = LFO_DEST_CUTOFF;
        p.fx_chorus_mix = 68; p.fx_delay_mix = 58;
        bank->presets[47] = p;
    }

    /* =====================================================================
     * CATEGORY 3: PLUCK (12 Presets: 48..59)
     * ===================================================================== */
    {
        SynthPatch p = make_base_patch("SERUM PLK", CAT_PLUCK);
        p.osc1_wt = 14; p.osc1_pos = 56; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 48;
        p.osc2_wt = 0; p.osc2_pos = 64; p.osc2_semi = 12; p.osc2_level = 55;
        p.flt_type = FLT_LP24; p.flt_cutoff = 42; p.flt_reso = 34; p.flt_env2_amt = 56;
        p.env1_a = 2; p.env1_d = 46; p.env1_s = 12; p.env1_r = 35;
        p.env2_a = 1; p.env2_d = 32; p.fx_chorus_mix = 36; p.fx_delay_mix = 44;
        bank->presets[48] = p;
    }
    {
        SynthPatch p = make_base_patch("FM BELL", CAT_PLUCK);
        p.osc1_wt = 2; p.osc1_pos = 78; p.osc1_warp = WARP_FM; p.osc1_warp_amt = 58;
        p.osc2_wt = 11; p.osc2_pos = 40; p.osc2_semi = 12; p.osc2_level = 50;
        p.flt_cutoff = 120; p.env1_d = 82; p.env1_s = 0; p.env1_r = 76;
        p.env2_d = 45; p.env2_dest = ENV2_DEST_WT1; p.flt_env2_amt = -32;
        p.fx_chorus_mix = 42; p.fx_delay_mix = 48;
        bank->presets[49] = p;
    }
    {
        SynthPatch p = make_base_patch("HARP WT", CAT_PLUCK);
        p.osc1_wt = 12; p.osc1_pos = 42; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 30;
        p.flt_cutoff = 72; p.flt_reso = 24; p.flt_env2_amt = 44;
        p.env1_d = 68; p.env1_s = 10; p.env1_r = 52; p.env2_d = 36;
        p.fx_chorus_mix = 34; p.fx_delay_mix = 44;
        bank->presets[50] = p;
    }
    {
        SynthPatch p = make_base_patch("KALIMBA", CAT_PLUCK);
        p.osc1_wt = 14; p.osc1_pos = 18; p.osc2_wt = 13; p.osc2_pos = 24; p.osc2_semi = 19; p.osc2_level = 24;
        p.flt_cutoff = 92; p.flt_reso = 26; p.env1_d = 44; p.env1_s = 0; p.env1_r = 28; p.fx_delay_mix = 36;
        bank->presets[51] = p;
    }
    {
        SynthPatch p = make_base_patch("MARIMBA", CAT_PLUCK);
        p.osc1_wt = 11; p.osc1_pos = 20; p.osc2_wt = 2; p.osc2_semi = 24; p.osc2_level = 30;
        p.flt_cutoff = 82; p.flt_env2_amt = 34; p.env1_d = 34; p.env1_s = 0; p.env2_d = 14; p.fx_delay_mix = 30;
        bank->presets[52] = p;
    }
    {
        SynthPatch p = make_base_patch("MAU5 PLK", CAT_PLUCK);
        p.osc1_wt = 5; p.osc1_pos = 88; p.osc1_detune = -10;
        p.osc2_wt = 5; p.osc2_pos = 88; p.osc2_detune = 10; p.osc2_level = 90;
        p.flt_type = FLT_LP24; p.flt_cutoff = 30; p.flt_reso = 24; p.flt_env2_amt = 58;
        p.env1_d = 42; p.env1_s = 16; p.env2_d = 26; p.fx_chorus_mix = 44; p.fx_delay_mix = 48;
        bank->presets[53] = p;
    }
    {
        SynthPatch p = make_base_patch("ACID PLK", CAT_PLUCK);
        p.osc1_wt = 4; p.osc1_pos = 76; p.flt_type = FLT_LP24; p.flt_cutoff = 34; p.flt_reso = 76; p.flt_env2_amt = 54;
        p.env1_d = 38; p.env1_s = 0; p.env2_d = 24; p.fx_delay_mix = 40;
        bank->presets[54] = p;
    }
    {
        SynthPatch p = make_base_patch("PIZZICATO", CAT_PLUCK);
        p.osc1_wt = 12; p.osc1_pos = 32; p.osc2_wt = 0; p.osc2_pos = 64; p.osc2_detune = 6; p.osc2_level = 48;
        p.flt_cutoff = 56; p.flt_env2_amt = 40; p.env1_d = 24; p.env1_s = 0; p.env1_r = 16; p.env2_d = 18;
        p.fx_chorus_mix = 32;
        bank->presets[55] = p;
    }
    {
        SynthPatch p = make_base_patch("GLASS PLK", CAT_PLUCK);
        p.osc1_wt = 11; p.osc1_pos = 88; p.osc1_warp = WARP_FM; p.osc1_warp_amt = 34;
        p.osc2_wt = 2; p.osc2_semi = 12; p.osc2_level = 58;
        p.flt_type = FLT_HP12; p.flt_cutoff = 24; p.env1_d = 52; p.env1_s = 0; p.env1_r = 46;
        p.fx_chorus_mix = 44; p.fx_delay_mix = 52;
        bank->presets[56] = p;
    }
    {
        SynthPatch p = make_base_patch("CYBER PLK", CAT_PLUCK);
        p.osc1_wt = 8; p.osc1_pos = 54; p.osc1_warp = WARP_SYNC; p.osc1_warp_amt = 46;
        p.flt_cutoff = 46; p.flt_reso = 44; p.flt_env2_amt = 54;
        p.env1_d = 36; p.env1_s = 8; p.env2_d = 22; p.fx_delay_mix = 46;
        bank->presets[57] = p;
    }
    {
        SynthPatch p = make_base_patch("HARMONIC", CAT_PLUCK);
        p.osc1_wt = 14; p.osc1_pos = 92; p.osc2_wt = 2; p.osc2_semi = 19; p.osc2_level = 44;
        p.flt_cutoff = 78; p.flt_reso = 32; p.env1_d = 56; p.env1_s = 0; p.env1_r = 44; p.fx_delay_mix = 42;
        bank->presets[58] = p;
    }
    {
        SynthPatch p = make_base_patch("KOTO FM", CAT_PLUCK);
        p.osc1_wt = 2; p.osc1_pos = 64; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 68;
        p.noise_color = 0; p.noise_level = 14;
        p.flt_cutoff = 88; p.flt_env2_amt = 38; p.env1_d = 48; p.env1_s = 0; p.env2_d = 16; p.fx_delay_mix = 34;
        bank->presets[59] = p;
    }

    /* =====================================================================
     * CATEGORY 4: PIANO / KEYS (12 Presets: 60..71)
     * ===================================================================== */
    {
        SynthPatch p = make_base_patch("RHODES EP", CAT_PIANO);
        p.osc1_wt = 2; p.osc1_pos = 24; p.osc2_wt = 11; p.osc2_pos = 32; p.osc2_semi = 12; p.osc2_level = 42;
        p.flt_cutoff = 66; p.flt_env2_amt = 40; p.env1_d = 68; p.env1_s = 36; p.env1_r = 40; p.env2_d = 28;
        p.lfo_rate = 28; p.lfo_depth = 22; p.lfo_dest = LFO_DEST_PAN; p.fx_chorus_mix = 52;
        bank->presets[60] = p;
    }
    {
        SynthPatch p = make_base_patch("DX7 EPIAN", CAT_PIANO);
        p.osc1_wt = 2; p.osc1_pos = 48; p.osc1_warp = WARP_FM; p.osc1_warp_amt = 36;
        p.osc2_wt = 2; p.osc2_pos = 18; p.osc2_semi = 12; p.osc2_detune = 6; p.osc2_level = 58;
        p.flt_cutoff = 96; p.env1_d = 76; p.env1_s = 28; p.env1_r = 46;
        p.fx_chorus_mix = 58; p.fx_delay_mix = 32;
        bank->presets[61] = p;
    }
    {
        SynthPatch p = make_base_patch("WURLITZER", CAT_PIANO);
        p.osc1_wt = 14; p.osc1_pos = 40; p.osc2_wt = 0; p.osc2_pos = 24; p.osc2_level = 45;
        p.flt_cutoff = 62; p.flt_drive = 34; p.flt_env2_amt = 44;
        p.env1_d = 56; p.env1_s = 24; p.env1_r = 32; p.lfo_rate = 56; p.lfo_depth = 20; p.lfo_dest = LFO_DEST_AMP;
        bank->presets[62] = p;
    }
    {
        SynthPatch p = make_base_patch("CLAVINET", CAT_PIANO);
        p.osc1_wt = 1; p.osc1_pos = 88; p.osc1_warp = WARP_PWM; p.osc1_warp_amt = 58;
        p.flt_cutoff = 58; p.flt_reso = 34; p.flt_drive = 28; p.flt_env2_amt = 54;
        p.env1_d = 38; p.env1_s = 12; p.env1_r = 14; p.env2_d = 22;
        bank->presets[63] = p;
    }
    {
        SynthPatch p = make_base_patch("DRAWBAR", CAT_PIANO);
        p.osc1_wt = 6; p.osc1_pos = 64; p.osc2_wt = 6; p.osc2_pos = 96; p.osc2_semi = 12; p.osc2_level = 65;
        p.env1_a = 1; p.env1_d = 10; p.env1_s = 120; p.env1_r = 16;
        p.lfo_rate = 62; p.lfo_depth = 20; p.lfo_dest = LFO_DEST_AMP; p.fx_chorus_mix = 55; p.fx_chorus_rate = 58;
        bank->presets[64] = p;
    }
    {
        SynthPatch p = make_base_patch("TOY PIANO", CAT_PIANO);
        p.osc1_wt = 2; p.osc1_pos = 84; p.osc2_wt = 11; p.osc2_semi = 24; p.osc2_level = 38;
        p.flt_cutoff = 116; p.env1_d = 42; p.env1_s = 0; p.env1_r = 28; p.fx_delay_mix = 24;
        bank->presets[65] = p;
    }
    {
        SynthPatch p = make_base_patch("FELT KEYS", CAT_PIANO);
        p.osc1_wt = 0; p.osc1_pos = 22; p.osc2_wt = 11; p.osc2_pos = 18; p.osc2_level = 40;
        p.flt_type = FLT_LP24; p.flt_cutoff = 44; p.flt_reso = 14; p.flt_env2_amt = 28;
        p.env1_a = 6; p.env1_d = 72; p.env1_s = 22; p.env1_r = 48; p.fx_delay_mix = 36;
        bank->presets[66] = p;
    }
    {
        SynthPatch p = make_base_patch("HONKY SYN", CAT_PIANO);
        p.osc1_wt = 12; p.osc1_pos = 48; p.osc1_detune = -12;
        p.osc2_wt = 12; p.osc2_pos = 48; p.osc2_detune = 12; p.osc2_level = 92;
        p.flt_cutoff = 84; p.env1_d = 54; p.env1_s = 32; p.env1_r = 30; p.fx_chorus_mix = 44;
        bank->presets[67] = p;
    }
    {
        SynthPatch p = make_base_patch("CHOIR KEY", CAT_PIANO);
        p.osc1_wt = 3; p.osc1_pos = 48; p.osc2_wt = 2; p.osc2_pos = 32; p.osc2_level = 58;
        p.flt_cutoff = 76; p.env1_d = 66; p.env1_s = 48; p.env1_r = 52; p.fx_chorus_mix = 54; p.fx_delay_mix = 38;
        bank->presets[68] = p;
    }
    {
        SynthPatch p = make_base_patch("HARPSICHD", CAT_PIANO);
        p.osc1_wt = 12; p.osc1_pos = 92; p.osc2_wt = 0; p.osc2_pos = 84; p.osc2_semi = 12; p.osc2_level = 48;
        p.flt_cutoff = 112; p.env1_a = 0; p.env1_d = 52; p.env1_s = 12; p.env1_r = 22;
        bank->presets[69] = p;
    }
    {
        SynthPatch p = make_base_patch("LOFI KEYS", CAT_PIANO);
        p.osc1_wt = 8; p.osc1_pos = 28; p.noise_color = 1; p.noise_level = 16;
        p.flt_type = FLT_LP24; p.flt_cutoff = 52; p.env1_d = 62; p.env1_s = 28; p.env1_r = 42;
        p.lfo_rate = 24; p.lfo_depth = 18; p.lfo_dest = LFO_DEST_PITCH; p.fx_chorus_mix = 48;
        bank->presets[70] = p;
    }
    {
        SynthPatch p = make_base_patch("CELESTE", CAT_PIANO);
        p.osc1_wt = 2; p.osc1_pos = 24; p.osc2_wt = 11; p.osc2_semi = 12; p.osc2_level = 46;
        p.flt_cutoff = 108; p.env1_d = 58; p.env1_s = 0; p.env1_r = 48; p.fx_delay_mix = 46;
        bank->presets[71] = p;
    }

    /* =====================================================================
     * CATEGORY 5: SEQUENCE / MULTI-NOTE ARP (24 Presets + 24 Patterns: 72..95)
     * Every SEQ preset enables Multi-Note Arpeggiator (arp_on = 1) with
     * curated chord intervals, scales, octaves & rhythms, PLUS a 16-step pattern.
     * ===================================================================== */
    { /* P73 (idx 72): BERLIN 16 */
        SynthPatch p = make_base_patch("BERLIN 16", CAT_SEQ);
        p.osc1_wt = 0; p.osc1_pos = 76; p.osc2_wt = 0; p.osc2_pos = 76; p.osc2_detune = 10; p.osc2_level = 78;
        p.flt_type = FLT_LP24; p.flt_cutoff = 38; p.flt_reso = 44; p.flt_env2_amt = 52;
        p.env1_d = 38; p.env1_s = 14; p.env2_d = 28; p.fx_delay_mix = 58; p.fx_delay_fb = 64;
        p.arp_on = 1; p.arp_mode = ARP_UP; p.arp_div = 2; p.arp_oct = 2; p.arp_gate = 78;
        p.chord_mode = CHORD_TRIAD; p.scale_type = SCALE_MINOR;
        bank->presets[72] = p;
        const uint8_t n[16] = {48,51,55,36, 48,53,55,43, 48,51,58,36, 55,53,51,43};
        const uint8_t a[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        const uint8_t c[16] = { 1, 0, 0, 1,  0, 0, 1, 0,  1, 0, 1, 0,  1, 0, 0, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[0], 118, 16, n, a, c, h);
    }
    { /* P74 (idx 73): ACID 303 */
        SynthPatch p = make_base_patch("ACID 303", CAT_SEQ);
        p.osc1_wt = 4; p.osc1_pos = 88; p.osc1_warp = WARP_SYNC; p.osc1_warp_amt = 34; p.osc1_semi = -12;
        p.flt_type = FLT_LP24; p.flt_cutoff = 28; p.flt_reso = 96; p.flt_drive = 64; p.flt_env2_amt = 60;
        p.env1_d = 36; p.env1_s = 0; p.env2_d = 24; p.poly_mode = 1; p.glide = 18; p.fx_dist_drive = 44; p.fx_delay_mix = 30;
        p.arp_on = 1; p.arp_mode = ARP_UPDN; p.arp_div = 2; p.arp_oct = 2; p.arp_gate = 62;
        p.chord_mode = CHORD_OCT; p.scale_type = SCALE_MINOR;
        bank->presets[73] = p;
        const uint8_t n[16] = {36,48,36,39, 43,36,48,43, 36,36,46,43, 36,51,48,43};
        const uint8_t a[16] = { 1, 1, 0, 1,  1, 0, 1, 1,  1, 1, 0, 1,  1, 1, 0, 1};
        const uint8_t c[16] = { 1, 1, 0, 0,  1, 0, 1, 0,  0, 0, 0, 1,  0, 1, 0, 1};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[1], 134, 16, n, a, c, h);
    }
    { /* P75 (idx 74): PSY ROLL */
        SynthPatch p = make_base_patch("PSY ROLL", CAT_SEQ);
        p.osc1_wt = 0; p.osc1_pos = 84; p.osc1_semi = -12;
        p.flt_type = FLT_LP24; p.flt_cutoff = 30; p.flt_reso = 48; p.flt_env2_amt = 58;
        p.env1_a = 1; p.env1_d = 22; p.env1_s = 0; p.env2_a = 0; p.env2_d = 16; p.fx_dist_drive = 24;
        p.arp_on = 1; p.arp_mode = ARP_UP; p.arp_div = 3; p.arp_oct = 2; p.arp_gate = 58;
        p.chord_mode = CHORD_5TH; p.scale_type = SCALE_PENT_MIN;
        bank->presets[74] = p;
        const uint8_t n[16] = {36,36,36,36, 36,36,36,36, 36,36,36,36, 36,37,36,43};
        const uint8_t a[16] = { 0, 1, 1, 1,  0, 1, 1, 1,  0, 1, 1, 1,  0, 1, 1, 1};
        const uint8_t c[16] = { 0, 0, 0, 1,  0, 0, 0, 1,  0, 0, 0, 1,  0, 1, 0, 1};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[2], 142, 16, n, a, c, h);
    }
    { /* P76 (idx 75): HYPNO TEC */
        SynthPatch p = make_base_patch("HYPNO TEC", CAT_SEQ);
        p.osc1_wt = 2; p.osc1_pos = 64; p.osc1_warp = WARP_FM; p.osc1_warp_amt = 52;
        p.flt_type = FLT_BP12; p.flt_cutoff = 54; p.flt_reso = 58; p.flt_env2_amt = 48;
        p.env1_d = 32; p.env1_s = 0; p.env2_d = 20; p.fx_delay_mix = 52; p.fx_delay_fb = 64;
        p.arp_on = 1; p.arp_mode = ARP_DOWN; p.arp_div = 2; p.arp_oct = 2; p.arp_gate = 66;
        p.chord_mode = CHORD_SUS2; p.scale_type = SCALE_DORIAN;
        bank->presets[75] = p;
        const uint8_t n[16] = {48,51,55,48, 53,55,51,48, 58,55,51,48, 60,55,51,43};
        const uint8_t a[16] = { 1, 1, 0, 1,  1, 0, 1, 1,  1, 0, 1, 0,  1, 1, 0, 1};
        const uint8_t c[16] = { 1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 1};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[3], 132, 16, n, a, c, h);
    }
    { /* P77 (idx 76): SYNTHWAVE */
        SynthPatch p = make_base_patch("SYNTHWAVE", CAT_SEQ);
        p.osc1_wt = 5; p.osc1_pos = 84; p.osc1_detune = -10;
        p.osc2_wt = 1; p.osc2_pos = 64; p.osc2_detune = 10; p.osc2_level = 82;
        p.flt_type = FLT_LP24; p.flt_cutoff = 48; p.flt_reso = 30; p.flt_env2_amt = 48;
        p.env1_d = 42; p.env1_s = 28; p.env2_d = 28; p.fx_chorus_mix = 68; p.fx_delay_mix = 44;
        p.arp_on = 1; p.arp_mode = ARP_UPDN; p.arp_div = 2; p.arp_oct = 2; p.arp_gate = 84;
        p.chord_mode = CHORD_TRIAD; p.scale_type = SCALE_MINOR;
        bank->presets[76] = p;
        const uint8_t n[16] = {48,55,60,55, 48,55,60,55, 44,51,56,51, 46,53,58,53};
        const uint8_t a[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        const uint8_t c[16] = { 1, 0, 1, 0,  1, 0, 1, 0,  1, 0, 1, 0,  1, 0, 1, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[4], 112, 16, n, a, c, h);
    }
    { /* P78 (idx 77): CHIP ARP */
        SynthPatch p = make_base_patch("CHIP ARP", CAT_SEQ);
        p.osc1_wt = 7; p.osc1_pos = 32; p.osc2_wt = 7; p.osc2_pos = 96; p.osc2_semi = 12; p.osc2_level = 45;
        p.env1_a = 1; p.env1_d = 26; p.env1_s = 24; p.env1_r = 10; p.fx_dist_crush = 18; p.fx_delay_mix = 24;
        p.arp_on = 1; p.arp_mode = ARP_UP; p.arp_div = 3; p.arp_oct = 2; p.arp_gate = 95;
        p.chord_mode = CHORD_TRIAD; p.scale_type = SCALE_MAJOR;
        bank->presets[77] = p;
        const uint8_t n[16] = {60,63,67,72, 67,63,60,67, 56,60,63,68, 58,62,65,70};
        const uint8_t a[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        const uint8_t c[16] = { 1, 0, 0, 1,  0, 0, 1, 0,  1, 0, 0, 1,  1, 0, 0, 1};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[5], 138, 16, n, a, c, h);
    }
    { /* P79 (idx 78): DUB CHORD */
        SynthPatch p = make_base_patch("DUB CHORD", CAT_SEQ);
        p.osc1_wt = 1; p.osc1_pos = 48; p.noise_color = 1; p.noise_level = 20;
        p.flt_type = FLT_LP24; p.flt_cutoff = 36; p.flt_reso = 42; p.flt_env2_amt = 44;
        p.env1_d = 38; p.env1_s = 0; p.env1_r = 32; p.env2_d = 24;
        p.chord_mode = CHORD_7TH; p.scale_type = SCALE_MINOR;
        p.arp_on = 1; p.arp_mode = ARP_DOWN; p.arp_div = 1; p.arp_oct = 1; p.arp_gate = 65;
        p.fx_chorus_mix = 44; p.fx_delay_mix = 76; p.fx_delay_fb = 72; p.fx_delay_time = 64;
        bank->presets[78] = p;
        const uint8_t n[16] = {48,48,48,48, 48,48,51,48, 48,48,48,48, 48,48,55,48};
        const uint8_t a[16] = { 0, 0, 1, 0,  0, 0, 1, 0,  0, 0, 1, 0,  0, 0, 1, 0};
        const uint8_t c[16] = { 0, 0, 1, 0,  0, 0, 0, 0,  0, 0, 1, 0,  0, 0, 1, 0};
        const uint8_t h[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        set_pat(&bank->seq_patterns[6], 122, 16, n, a, c, h);
    }
    { /* P80 (idx 79): TRANCE GT */
        SynthPatch p = make_base_patch("TRANCE GT", CAT_SEQ);
        p.osc1_wt = 5; p.osc1_pos = 96; p.osc1_detune = -12;
        p.osc2_wt = 5; p.osc2_pos = 96; p.osc2_detune = 12; p.osc2_level = 90;
        p.flt_type = FLT_LP24; p.flt_cutoff = 52; p.flt_reso = 36; p.flt_env2_amt = 52;
        p.env1_d = 32; p.env1_s = 12; p.chord_mode = CHORD_TRIAD; p.scale_type = SCALE_MINOR;
        p.arp_on = 1; p.arp_mode = ARP_UP; p.arp_div = 2; p.arp_oct = 3; p.arp_gate = 82;
        p.fx_chorus_mix = 60; p.fx_delay_mix = 52;
        bank->presets[79] = p;
        const uint8_t n[16] = {48,48,48,48, 48,48,51,51, 56,56,56,56, 55,55,58,58};
        const uint8_t a[16] = { 1, 1, 0, 1,  1, 0, 1, 0,  1, 1, 0, 1,  1, 0, 1, 1};
        const uint8_t c[16] = { 1, 0, 0, 1,  0, 0, 1, 0,  1, 0, 0, 1,  0, 0, 1, 0};
        const uint8_t h[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        set_pat(&bank->seq_patterns[7], 136, 16, n, a, c, h);
    }
    { /* P81 (idx 80): DARK EBM */
        SynthPatch p = make_base_patch("DARK EBM", CAT_SEQ);
        p.osc1_wt = 13; p.osc1_pos = 64; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 56; p.osc1_semi = -12;
        p.flt_type = FLT_LP24; p.flt_cutoff = 42; p.flt_reso = 44; p.flt_drive = 64; p.flt_env2_amt = 54;
        p.env1_d = 30; p.env1_s = 0; p.fx_dist_drive = 50;
        p.arp_on = 1; p.arp_mode = ARP_ORDER; p.arp_div = 2; p.arp_oct = 3; p.arp_gate = 70;
        p.chord_mode = CHORD_5TH; p.scale_type = SCALE_BLUES;
        bank->presets[80] = p;
        const uint8_t n[16] = {36,36,48,36, 36,37,36,43, 36,36,48,36, 44,43,39,37};
        const uint8_t a[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        const uint8_t c[16] = { 1, 0, 1, 0,  0, 1, 0, 1,  1, 0, 1, 0,  1, 0, 1, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[8], 126, 16, n, a, c, h);
    }
    { /* P82 (idx 81): DETROIT */
        SynthPatch p = make_base_patch("DETROIT", CAT_SEQ);
        p.osc1_wt = 11; p.osc1_pos = 58; p.osc2_wt = 2; p.osc2_semi = 12; p.osc2_level = 48;
        p.flt_cutoff = 56; p.flt_reso = 36; p.flt_env2_amt = 48;
        p.chord_mode = CHORD_7TH; p.scale_type = SCALE_DORIAN;
        p.arp_on = 1; p.arp_mode = ARP_UPDN; p.arp_div = 2; p.arp_oct = 2; p.arp_gate = 80;
        p.fx_chorus_mix = 52; p.fx_delay_mix = 64; p.fx_delay_fb = 64;
        bank->presets[81] = p;
        const uint8_t n[16] = {48,51,55,58, 48,55,58,53, 51,55,58,60, 58,55,53,51};
        const uint8_t a[16] = { 1, 0, 1, 1,  0, 1, 0, 1,  1, 0, 1, 0,  1, 0, 1, 0};
        const uint8_t c[16] = { 1, 0, 0, 1,  0, 0, 0, 1,  1, 0, 0, 0,  1, 0, 0, 0};
        const uint8_t h[16] = { 1, 0, 0, 1,  0, 0, 0, 1,  0, 0, 1, 0,  0, 0, 1, 0};
        set_pat(&bank->seq_patterns[9], 128, 16, n, a, c, h);
    }
    { /* P83 (idx 82): ELECTRO */
        SynthPatch p = make_base_patch("ELECTRO", CAT_SEQ);
        p.osc1_wt = 1; p.osc1_pos = 64; p.osc1_warp = WARP_PWM; p.osc1_warp_amt = 52; p.osc1_semi = -12;
        p.flt_cutoff = 66; p.flt_reso = 42; p.env1_d = 26; p.env1_s = 0; p.env2_d = 12; p.env2_dest = ENV2_DEST_PITCH; p.flt_env2_amt = 24;
        p.fx_delay_mix = 34; p.fx_delay_time = 24;
        p.arp_on = 1; p.arp_mode = ARP_UP; p.arp_div = 2; p.arp_oct = 2; p.arp_gate = 64;
        p.chord_mode = CHORD_SUS2; p.scale_type = SCALE_MINOR;
        bank->presets[82] = p;
        const uint8_t n[16] = {36,48,39,36, 48,36,43,39, 36,48,36,46, 43,36,51,48};
        const uint8_t a[16] = { 1, 0, 1, 1,  0, 0, 1, 0,  1, 0, 1, 1,  0, 1, 1, 0};
        const uint8_t c[16] = { 1, 0, 0, 0,  0, 0, 1, 0,  1, 0, 0, 1,  0, 0, 1, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[10], 124, 16, n, a, c, h);
    }
    { /* P84 (idx 83): AMBIENT */
        SynthPatch p = make_base_patch("AMBIENT", CAT_SEQ);
        p.osc1_wt = 2; p.osc1_pos = 42; p.osc2_wt = 11; p.osc2_pos = 72; p.osc2_semi = 12; p.osc2_level = 64;
        p.flt_cutoff = 72; p.env1_a = 12; p.env1_d = 76; p.env1_s = 28; p.env1_r = 72;
        p.fx_chorus_mix = 68; p.fx_delay_mix = 74; p.fx_delay_fb = 72;
        p.arp_on = 1; p.arp_mode = ARP_UPDN; p.arp_div = 1; p.arp_oct = 2; p.arp_gate = 96;
        p.chord_mode = CHORD_7TH; p.scale_type = SCALE_PENT_MAJ;
        bank->presets[83] = p;
        const uint8_t n[16] = {60,67,72,63, 70,67,60,75, 67,63,72,65, 70,67,63,60};
        const uint8_t a[16] = { 1, 0, 1, 0,  1, 0, 0, 1,  1, 0, 1, 0,  1, 0, 1, 0};
        const uint8_t c[16] = { 1, 0, 0, 0,  1, 0, 0, 1,  0, 0, 1, 0,  0, 0, 0, 0};
        const uint8_t h[16] = { 1, 0, 0, 0,  0, 0, 0, 1,  0, 0, 0, 0,  1, 0, 0, 0};
        set_pat(&bank->seq_patterns[11], 92, 16, n, a, c, h);
    }
    { /* P85 (idx 84): IDM GLTCH */
        SynthPatch p = make_base_patch("IDM GLTCH", CAT_SEQ);
        p.osc1_wt = 9; p.osc1_pos = 40; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 74;
        p.flt_type = FLT_HP12; p.flt_cutoff = 34; p.flt_reso = 62;
        p.lfo_shape = LFO_SH; p.lfo_rate = 82; p.lfo_depth = 76; p.lfo_dest = LFO_DEST_WT1;
        p.fx_dist_crush = 42; p.fx_delay_mix = 44; p.fx_delay_time = 20;
        p.arp_on = 1; p.arp_mode = ARP_RAND; p.arp_div = 3; p.arp_oct = 3; p.arp_gate = 52;
        p.chord_mode = CHORD_SUS2; p.scale_type = SCALE_CHROM;
        bank->presets[84] = p;
        const uint8_t n[16] = {60,72,48,67, 79,51,63,36, 72,58,67,43, 84,60,55,48};
        const uint8_t a[16] = { 1, 1, 1, 0,  1, 1, 0, 1,  1, 0, 1, 1,  1, 1, 0, 1};
        const uint8_t c[16] = { 1, 0, 1, 0,  1, 0, 0, 1,  0, 0, 1, 0,  1, 0, 0, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[12], 130, 16, n, a, c, h);
    }
    { /* P86 (idx 85): MIN PLUCK */
        SynthPatch p = make_base_patch("MIN PLUCK", CAT_SEQ);
        p.osc1_wt = 14; p.osc1_pos = 54; p.flt_type = FLT_LP24; p.flt_cutoff = 40; p.flt_reso = 42; p.flt_env2_amt = 52;
        p.env1_d = 30; p.env1_s = 0; p.env2_d = 20; p.fx_delay_mix = 48; p.fx_delay_fb = 58;
        p.arp_on = 1; p.arp_mode = ARP_UP; p.arp_div = 2; p.arp_oct = 2; p.arp_gate = 62;
        p.chord_mode = CHORD_5TH; p.scale_type = SCALE_MINOR;
        bank->presets[85] = p;
        const uint8_t n[16] = {48,55,51,48, 60,55,48,58, 48,55,51,60, 48,63,58,55};
        const uint8_t a[16] = { 1, 0, 1, 1,  0, 1, 1, 0,  1, 0, 1, 1,  0, 1, 0, 1};
        const uint8_t c[16] = { 1, 0, 0, 0,  0, 0, 1, 0,  0, 0, 0, 1,  0, 1, 0, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[13], 125, 16, n, a, c, h);
    }
    { /* P87 (idx 86): HOUSE ORG */
        SynthPatch p = make_base_patch("HOUSE ORG", CAT_SEQ);
        p.osc1_wt = 6; p.osc1_pos = 76; p.osc2_wt = 0; p.osc2_semi = 7; p.osc2_level = 64;
        p.flt_cutoff = 58; p.flt_reso = 36; p.flt_env2_amt = 48;
        p.env1_d = 32; p.env1_s = 16; p.chord_mode = CHORD_7TH; p.scale_type = SCALE_MINOR;
        p.arp_on = 1; p.arp_mode = ARP_DOWN; p.arp_div = 2; p.arp_oct = 1; p.arp_gate = 74;
        p.fx_chorus_mix = 44; p.fx_delay_mix = 46;
        bank->presets[86] = p;
        const uint8_t n[16] = {48,48,48,51, 48,48,55,48, 48,48,53,48, 51,48,55,58};
        const uint8_t a[16] = { 1, 0, 0, 1,  0, 0, 1, 0,  0, 0, 1, 0,  1, 0, 1, 0};
        const uint8_t c[16] = { 1, 0, 0, 1,  0, 0, 1, 0,  0, 0, 0, 0,  1, 0, 0, 0};
        const uint8_t h[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        set_pat(&bank->seq_patterns[14], 124, 16, n, a, c, h);
    }
    { /* P88 (idx 87): LOFI CHIL */
        SynthPatch p = make_base_patch("LOFI CHIL", CAT_SEQ);
        p.osc1_wt = 2; p.osc1_pos = 28; p.noise_color = 1; p.noise_level = 16;
        p.flt_type = FLT_LP24; p.flt_cutoff = 52; p.env1_d = 60; p.env1_s = 28; p.env1_r = 42;
        p.lfo_rate = 22; p.lfo_depth = 16; p.lfo_dest = LFO_DEST_PITCH;
        p.chord_mode = CHORD_7TH; p.scale_type = SCALE_DORIAN;
        p.arp_on = 1; p.arp_mode = ARP_UPDN; p.arp_div = 1; p.arp_oct = 2; p.arp_gate = 94;
        p.fx_chorus_mix = 52; p.fx_delay_mix = 42;
        bank->presets[87] = p;
        const uint8_t n[16] = {48,53,55,51, 48,55,58,53, 44,51,53,48, 46,53,58,55};
        const uint8_t a[16] = { 1, 0, 0, 1,  0, 1, 0, 0,  1, 0, 0, 1,  0, 1, 0, 0};
        const uint8_t c[16] = { 1, 0, 0, 0,  0, 1, 0, 0,  1, 0, 0, 0,  0, 1, 0, 0};
        const uint8_t h[16] = { 1, 0, 0, 1,  0, 0, 0, 0,  1, 0, 0, 1,  0, 0, 0, 0};
        set_pat(&bank->seq_patterns[15], 86, 16, n, a, c, h);
    }
    { /* P89 (idx 88): IND PULSE */
        SynthPatch p = make_base_patch("IND PULSE", CAT_SEQ);
        p.osc1_wt = 10; p.osc1_pos = 84; p.osc1_warp = WARP_RM; p.osc1_warp_amt = 62;
        p.flt_type = FLT_BP12; p.flt_cutoff = 62; p.flt_reso = 68; p.flt_drive = 60;
        p.env1_d = 26; p.env1_s = 0; p.fx_dist_drive = 52; p.fx_delay_mix = 36;
        p.arp_on = 1; p.arp_mode = ARP_RAND; p.arp_div = 2; p.arp_oct = 3; p.arp_gate = 56;
        p.chord_mode = CHORD_OCT; p.scale_type = SCALE_PENT_MIN;
        bank->presets[88] = p;
        const uint8_t n[16] = {36,36,48,37, 36,43,36,48, 36,37,36,48, 43,37,36,48};
        const uint8_t a[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        const uint8_t c[16] = { 1, 0, 0, 1,  0, 1, 0, 0,  1, 1, 0, 0,  1, 0, 1, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[16], 135, 16, n, a, c, h);
    }
    { /* P90 (idx 89): SPACE ODY (12-step polymetric!) */
        SynthPatch p = make_base_patch("SPACE ODY", CAT_SEQ);
        p.osc1_wt = 15; p.osc1_pos = 76; p.osc1_warp = WARP_SYNC; p.osc1_warp_amt = 40;
        p.flt_type = FLT_NOTCH; p.flt_cutoff = 60; p.flt_reso = 54;
        p.lfo_rate = 28; p.lfo_depth = 48; p.fx_chorus_mix = 54; p.fx_delay_mix = 74; p.fx_delay_fb = 70;
        p.arp_on = 1; p.arp_mode = ARP_UPDN; p.arp_div = 2; p.arp_oct = 3; p.arp_gate = 90;
        p.chord_mode = CHORD_SUS2; p.scale_type = SCALE_DORIAN;
        bank->presets[89] = p;
        const uint8_t n[16] = {48,55,60,62, 63,67,60,55, 58,62,67,72, 48,55,60,67};
        const uint8_t a[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  0, 0, 0, 0};
        const uint8_t c[16] = { 1, 0, 0, 1,  0, 0, 1, 0,  0, 1, 0, 0,  0, 0, 0, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[17], 104, 12, n, a, c, h);
    }
    { /* P91 (idx 90): GOA LEAD */
        SynthPatch p = make_base_patch("GOA LEAD", CAT_SEQ);
        p.osc1_wt = 4; p.osc1_pos = 96; p.osc1_warp = WARP_BEND; p.osc1_warp_amt = 62;
        p.flt_type = FLT_LP24; p.flt_cutoff = 42; p.flt_reso = 82; p.flt_env2_amt = 58;
        p.env1_d = 28; p.env1_s = 12; p.env2_d = 22; p.fx_delay_mix = 52; p.fx_delay_fb = 62;
        p.arp_on = 1; p.arp_mode = ARP_UP; p.arp_div = 3; p.arp_oct = 2; p.arp_gate = 68;
        p.chord_mode = CHORD_TRIAD; p.scale_type = SCALE_MINOR;
        bank->presets[90] = p;
        const uint8_t n[16] = {48,49,52,55, 56,55,52,49, 48,55,60,61, 64,61,60,55};
        const uint8_t a[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        const uint8_t c[16] = { 1, 0, 0, 1,  1, 0, 0, 0,  1, 0, 1, 0,  1, 0, 0, 1};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[18], 144, 16, n, a, c, h);
    }
    { /* P92 (idx 91): BRK SUB */
        SynthPatch p = make_base_patch("BRK SUB", CAT_SEQ);
        p.osc1_wt = 14; p.osc1_pos = 48; p.osc1_semi = -12; p.sub_shape = SUB_SIN; p.sub_level = 92;
        p.flt_type = FLT_LP24; p.flt_cutoff = 46; p.flt_reso = 36; p.flt_env2_amt = 48;
        p.env1_d = 42; p.env1_s = 28; p.poly_mode = 1; p.glide = 24;
        p.arp_on = 1; p.arp_mode = ARP_DOWN; p.arp_div = 2; p.arp_oct = 3; p.arp_gate = 76;
        p.chord_mode = CHORD_OCT; p.scale_type = SCALE_PENT_MIN;
        bank->presets[91] = p;
        const uint8_t n[16] = {36,36,48,36, 43,36,39,36, 48,36,46,36, 43,39,37,36};
        const uint8_t a[16] = { 1, 0, 1, 0,  0, 1, 1, 0,  1, 0, 1, 0,  0, 1, 0, 1};
        const uint8_t c[16] = { 1, 0, 1, 0,  0, 0, 1, 0,  1, 0, 0, 0,  0, 1, 0, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[19], 130, 16, n, a, c, h);
    }
    { /* P93 (idx 92): VAPOR CHD */
        SynthPatch p = make_base_patch("VAPOR CHD", CAT_SEQ);
        p.osc1_wt = 5; p.osc1_pos = 58; p.osc2_wt = 1; p.osc2_pos = 64; p.osc2_detune = 12; p.osc2_level = 78;
        p.flt_cutoff = 58; p.env1_a = 12; p.env1_d = 68; p.env1_s = 38; p.env1_r = 60;
        p.chord_mode = CHORD_7TH; p.scale_type = SCALE_MAJOR;
        p.arp_on = 1; p.arp_mode = ARP_UPDN; p.arp_div = 1; p.arp_oct = 2; p.arp_gate = 98;
        p.fx_chorus_mix = 82; p.fx_delay_mix = 58;
        bank->presets[92] = p;
        const uint8_t n[16] = {48,48,51,51, 56,56,53,53, 46,46,51,51, 55,55,58,58};
        const uint8_t a[16] = { 1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 1, 0};
        const uint8_t c[16] = { 1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0};
        const uint8_t h[16] = { 1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 1, 0};
        set_pat(&bank->seq_patterns[20], 96, 16, n, a, c, h);
    }
    { /* P94 (idx 93): CYBER RUN */
        SynthPatch p = make_base_patch("CYBER RUN", CAT_SEQ);
        p.osc1_wt = 1; p.osc1_pos = 64; p.osc1_warp = WARP_SYNC; p.osc1_warp_amt = 68;
        p.osc2_wt = 8; p.osc2_semi = -12; p.osc2_level = 70;
        p.flt_type = FLT_LP24; p.flt_cutoff = 46; p.flt_reso = 54; p.flt_env2_amt = 52;
        p.env1_d = 35; p.env1_s = 22; p.fx_delay_mix = 45;
        p.arp_on = 1; p.arp_mode = ARP_UP; p.arp_div = 2; p.arp_oct = 3; p.arp_gate = 80;
        p.chord_mode = CHORD_TRIAD; p.scale_type = SCALE_MINOR;
        bank->presets[93] = p;
        const uint8_t n[16] = {48,60,51,63, 55,67,58,70, 60,72,58,70, 55,67,51,63};
        const uint8_t a[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1};
        const uint8_t c[16] = { 1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0,  1, 0, 0, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[21], 128, 16, n, a, c, h);
    }
    { /* P95 (idx 94): DEEP PLS */
        SynthPatch p = make_base_patch("DEEP PLS", CAT_SEQ);
        p.osc1_wt = 11; p.osc1_pos = 42; p.sub_shape = SUB_SIN; p.sub_level = 64;
        p.flt_type = FLT_LP24; p.flt_cutoff = 48; p.flt_reso = 32; p.flt_env2_amt = 40;
        p.env1_d = 44; p.env1_s = 16; p.fx_chorus_mix = 54; p.fx_delay_mix = 58;
        p.arp_on = 1; p.arp_mode = ARP_ORDER; p.arp_div = 2; p.arp_oct = 2; p.arp_gate = 82;
        p.chord_mode = CHORD_5TH; p.scale_type = SCALE_DORIAN;
        bank->presets[94] = p;
        const uint8_t n[16] = {48,55,58,60, 55,51,48,55, 44,51,55,56, 51,48,46,55};
        const uint8_t a[16] = { 1, 1, 0, 1,  1, 0, 1, 1,  1, 1, 0, 1,  1, 0, 1, 0};
        const uint8_t c[16] = { 1, 0, 0, 1,  0, 0, 0, 1,  1, 0, 0, 1,  0, 0, 0, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[22], 116, 16, n, a, c, h);
    }
    { /* P96 (idx 95): POLY BELL (11-step polymetric!) */
        SynthPatch p = make_base_patch("POLY BELL", CAT_SEQ);
        p.osc1_wt = 2; p.osc1_pos = 72; p.osc2_wt = 11; p.osc2_semi = 12; p.osc2_level = 48;
        p.flt_cutoff = 112; p.env1_d = 58; p.env1_s = 0; p.env1_r = 46;
        p.fx_chorus_mix = 42; p.fx_delay_mix = 56; p.fx_delay_fb = 62;
        p.arp_on = 1; p.arp_mode = ARP_RAND; p.arp_div = 2; p.arp_oct = 3; p.arp_gate = 88;
        p.chord_mode = CHORD_7TH; p.scale_type = SCALE_PENT_MAJ;
        bank->presets[95] = p;
        const uint8_t n[16] = {60,67,72,63, 75,67,60,70, 74,63,79,60, 67,72,63,67};
        const uint8_t a[16] = { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 0,  0, 0, 0, 0};
        const uint8_t c[16] = { 1, 0, 0, 1,  0, 0, 1, 0,  1, 0, 0, 0,  0, 0, 0, 0};
        const uint8_t h[16] = {0};
        set_pat(&bank->seq_patterns[23], 110, 11, n, a, c, h);
    }

    /* Boot onto Preset 24 (PAD: LUSH PAD) or Preset 0 (LEAD: INIT SAW) + load Berlin 16 sequence so PLAY works immediately */
    memcpy(bank->seq, bank->seq_patterns[0].steps, sizeof(bank->seq));
    bank->bpm = bank->seq_patterns[0].bpm;
    bank->seq_len = bank->seq_patterns[0].seq_len;
    bank_load_preset(bank, 0); /* Starts on CAT_LEAD / P01 INIT SAW */
}

#ifdef __NDS__
static void ensure_dir_exists(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) {
        mkdir(path, 0777);
    }
}

static bool write_bank_atomic(const char *dir, const PatchBank *bank) {
    char tmp_path[64];
    char bin_path[64];
    ensure_dir_exists(dir);
    snprintf(tmp_path, sizeof(tmp_path), "%s/bank.tmp", dir);
    snprintf(bin_path, sizeof(bin_path), "%s/bank.bin", dir);

    FILE *f = fopen(tmp_path, "wb");
    if (!f) return false;
    size_t written = fwrite(bank, 1, sizeof(*bank), f);
    fflush(f);
    fclose(f);
    if (written != sizeof(*bank)) {
        remove(tmp_path);
        return false;
    }
    remove(bin_path);
    if (rename(tmp_path, bin_path) != 0) {
        return false;
    }
    return true;
}

static PatchBank s_load_tmp;

static bool read_bank_file(const char *path, PatchBank *bank) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    size_t got = fread(&s_load_tmp, 1, sizeof(s_load_tmp), f);
    fclose(f);
    if (got != sizeof(s_load_tmp)) return false;
    if (s_load_tmp.magic != PATCH_BANK_MAGIC || s_load_tmp.version != PATCH_BANK_VERSION) return false;
    if (s_load_tmp.active_category >= CAT_COUNT) s_load_tmp.active_category = 0;
    if (s_load_tmp.current_preset >= SHRUB_NUM_PRESETS) s_load_tmp.current_preset = 0;
    if (s_load_tmp.bpm < 40 || s_load_tmp.bpm > 240) s_load_tmp.bpm = 120;
    if (s_load_tmp.seq_len < 1 || s_load_tmp.seq_len > SHRUB_SEQ_STEPS) s_load_tmp.seq_len = 16;
    for (int i = 0; i < SHRUB_SEQ_STEPS; i++) {
        if (s_load_tmp.seq[i].len < 1 || s_load_tmp.seq[i].len > SHRUB_SEQ_STEPS) {
            s_load_tmp.seq[i].len = 1;
        }
    }
    for (int p = 0; p < SHRUB_NUM_SEQ_PATS; p++) {
        if (s_load_tmp.seq_patterns[p].seq_len < 1 || s_load_tmp.seq_patterns[p].seq_len > SHRUB_SEQ_STEPS) {
            s_load_tmp.seq_patterns[p].seq_len = 16;
        }
        for (int i = 0; i < SHRUB_SEQ_STEPS; i++) {
            if (s_load_tmp.seq_patterns[p].steps[i].len < 1 || s_load_tmp.seq_patterns[p].steps[i].len > SHRUB_SEQ_STEPS) {
                s_load_tmp.seq_patterns[p].steps[i].len = 1;
            }
        }
    }
    *bank = s_load_tmp;
    return true;
}

bool bank_save_sd(const PatchBank *bank) {
    if (write_bank_atomic("sd:/ecto_ds", bank)) return true;
    if (write_bank_atomic("fat:/ecto_ds", bank)) return true;
    return false;
}

bool bank_load_sd(PatchBank *bank) {
    if (read_bank_file("sd:/ecto_ds/bank.bin", bank)) return true;
    if (read_bank_file("fat:/ecto_ds/bank.bin", bank)) return true;
    if (read_bank_file("sd:/shrub_dsi/bank.bin", bank)) return true;
    return false;
}
#else
bool bank_save_sd(const PatchBank *bank) { (void)bank; return true; }
bool bank_load_sd(PatchBank *bank) { (void)bank; return false; }
#endif
