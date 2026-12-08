#include "controls.h"
#include "../synth/sequencer.h"
#include <stdio.h>
#include <string.h>

/* 12 function buttons (2 rows of 6) + OCT-, HOLD, SEQ64, OCT+ */
static const UiRectBtn BTN_RECTS[UI_BTN_COUNT] = {
    /* Row 1 (y = 4..31, h=28, 6 buttons across 256px: x = 4 + i*42, w=38) */
    {   4,  4, 38, 28, "FX"   }, /* BTN_FX   */
    {  46,  4, 38, 28, "SEL"  }, /* BTN_SEL  */
    {  88,  4, 38, 28, "ENV"  }, /* BTN_ENV  */
    { 130,  4, 38, 28, "LFO"  }, /* BTN_LFO  */
    { 172,  4, 38, 28, "EDIT" }, /* BTN_EDIT */
    { 214,  4, 38, 28, "GLO"  }, /* BTN_GLO  */

    /* Row 2 (y = 35..62, h=28) */
    {   4, 35, 38, 28, "HOME" }, /* BTN_HOME */
    {  46, 35, 38, 28, "SAVE" }, /* BTN_SAVE */
    {  88, 35, 38, 28, "ARP"  }, /* BTN_ARP  */
    { 130, 35, 38, 28, "SEQ"  }, /* BTN_SEQ  */
    { 172, 35, 38, 28, "PLAY" }, /* BTN_PLAY */
    { 214, 35, 38, 28, "REC"  }, /* BTN_REC  */

    /* Strip 3: Octave, Hold & SEQ64 Launcher (y = 67..92, h=26) */
    {   4, 67, 56, 26, "OCT-"  }, /* BTN_OCT_MINUS */
    {  64, 67, 62, 26, "HOLD"  }, /* BTN_HOLD      */
    { 196, 67, 56, 26, "OCT+"  }, /* BTN_OCT_PLUS  */
    { 130, 67, 62, 26, "SEQ64" }  /* BTN_SEQ_DECK  */
};

/* 27-key piano: C to D (semitones 0..26).
 * 16 white keys (16 px each across 256 px) + 11 black keys (10 px wide).
 */
typedef struct {
    uint8_t semitone;
    uint8_t is_black;
    uint8_t white_pos;
} KeyMapEntry;

static const KeyMapEntry PIANO_MAP[27] = {
    { 0, 0,  0 }, /* C  */
    { 1, 1,  0 }, /* C# */
    { 2, 0,  1 }, /* D  */
    { 3, 1,  1 }, /* D# */
    { 4, 0,  2 }, /* E  */
    { 5, 0,  3 }, /* F  */
    { 6, 1,  3 }, /* F# */
    { 7, 0,  4 }, /* G  */
    { 8, 1,  4 }, /* G# */
    { 9, 0,  5 }, /* A  */
    {10, 1,  5 }, /* A# */
    {11, 0,  6 }, /* B  */
    {12, 0,  7 }, /* C  */
    {13, 1,  7 }, /* C# */
    {14, 0,  8 }, /* D  */
    {15, 1,  8 }, /* D# */
    {16, 0,  9 }, /* E  */
    {17, 0, 10 }, /* F  */
    {18, 1, 10 }, /* F# */
    {19, 0, 11 }, /* G  */
    {20, 1, 11 }, /* G# */
    {21, 0, 12 }, /* A  */
    {22, 1, 12 }, /* A# */
    {23, 0, 13 }, /* B  */
    {24, 0, 14 }, /* C  */
    {25, 1, 14 }, /* C# */
    {26, 0, 15 }  /* D  */
};

#define PIANO_Y_TOP     96
#define PIANO_Y_BOTTOM  191
#define PIANO_BLACK_H   56

/* Turchese 8x6 Grid Top Bar (y = 2..18, h = 17) */
static const UiRectBtn TURCHESE_BAR_RECTS[TURCHESE_BTN_COUNT] = {
    {   4, 2, 34, 17, "OCT-"  }, /* TURCHESE_BTN_OCT_MINUS */
    {  40, 2, 34, 17, "OCT+"  }, /* TURCHESE_BTN_OCT_PLUS  */
    {  76, 2, 42, 17, "HOLD"  }, /* TURCHESE_BTN_HOLD      */
    { 120, 2, 82, 17, "SCALE" }, /* TURCHESE_BTN_SCALE     */
    { 204, 2, 48, 17, "KEYS"  }  /* TURCHESE_BTN_BACK      */
};

#define TURCHESE_GRID_X0   5
#define TURCHESE_GRID_Y0   23
#define TURCHESE_PAD_W     29
#define TURCHESE_PAD_H     26
#define TURCHESE_GAP_X     2
#define TURCHESE_GAP_Y     2

static const uint8_t TURCHESE_SCALE_DEGS[SCALE_COUNT][7] = {
    /* SCALE_CHROM (natural degrees highlight) */ { 0, 2, 4, 5, 7, 9, 11 },
    /* SCALE_MAJOR                             */ { 0, 2, 4, 5, 7, 9, 11 },
    /* SCALE_MINOR                             */ { 0, 2, 3, 5, 7, 8, 10 },
    /* SCALE_DORIAN                            */ { 0, 2, 3, 5, 7, 9, 10 },
    /* SCALE_PENT_MAJ                          */ { 0, 2, 4, 7, 9, 0,  0 },
    /* SCALE_PENT_MIN                          */ { 0, 3, 5, 7,10, 0,  0 },
    /* SCALE_BLUES                             */ { 0, 3, 5, 6, 7,10,  0 }
};

static const uint8_t TURCHESE_SCALE_LENS[SCALE_COUNT] = {
    12, 7, 7, 7, 5, 5, 6
};

const UiRectBtn *ui_get_turchese_bar_rect(int btn_id) {
    if (btn_id < 0 || btn_id >= TURCHESE_BTN_COUNT) return NULL;
    return &TURCHESE_BAR_RECTS[btn_id];
}

int ui_hit_test_turchese_bar(int tx, int ty) {
    for (int i = 0; i < TURCHESE_BTN_COUNT; i++) {
        const UiRectBtn *b = &TURCHESE_BAR_RECTS[i];
        if (tx >= b->x && tx < b->x + b->w && ty >= b->y && ty < b->y + b->h) {
            return i;
        }
    }
    return BTN_NONE;
}

void ui_get_turchese_pad_geom(const UiState *ui, const SynthEngine *s, int pad_idx, TurchesePadGeom *out) {
    if (pad_idx < 0) pad_idx = 0;
    if (pad_idx >= TURCHESE_NUM_PADS) pad_idx = TURCHESE_NUM_PADS - 1;

    int row_top = pad_idx / TURCHESE_COLS;
    int col = pad_idx % TURCHESE_COLS;
    int row_bot = (TURCHESE_ROWS - 1) - row_top;

    out->x = (int16_t)(TURCHESE_GRID_X0 + col * (TURCHESE_PAD_W + TURCHESE_GAP_X));
    out->y = (int16_t)(TURCHESE_GRID_Y0 + row_top * (TURCHESE_PAD_H + TURCHESE_GAP_Y));
    out->w = TURCHESE_PAD_W;
    out->h = TURCHESE_PAD_H;

    const SynthPatch *p = &s->bank.live_patch;
    uint8_t stype = p->scale_type % SCALE_COUNT;
    uint8_t sroot = p->scale_root % 12u;
    int base = 36 + ((int)ui->octave * 12) + (int)sroot;

    int midi = base;
    bool is_root = false;
    bool is_in_scale = false;

    if (stype == SCALE_CHROM) {
        int semi = row_bot * 5 + col;
        midi = base + semi;
        int deg = semi % 12;
        is_root = (deg == 0);
        for (int i = 0; i < 7; i++) {
            if (TURCHESE_SCALE_DEGS[SCALE_MAJOR][i] == deg) {
                is_in_scale = true;
                break;
            }
        }
    } else {
        uint8_t len = TURCHESE_SCALE_LENS[stype];
        int deg_idx = row_bot * 3 + col;
        int oct = deg_idx / (int)len;
        int step = deg_idx % (int)len;
        midi = base + oct * 12 + (int)TURCHESE_SCALE_DEGS[stype][step];
        is_root = (step == 0);
        is_in_scale = true;
    }

    if (midi < 12) midi = 12;
    if (midi > 108) midi = 108;
    out->midi_note = (uint8_t)midi;
    out->is_root = is_root;
    out->is_in_scale = is_in_scale;
}

int ui_hit_test_turchese_pad(int tx, int ty) {
    if (tx < TURCHESE_GRID_X0 || ty < TURCHESE_GRID_Y0) return -1;
    int stride_x = TURCHESE_PAD_W + TURCHESE_GAP_X;
    int stride_y = TURCHESE_PAD_H + TURCHESE_GAP_Y;
    int col = (tx - TURCHESE_GRID_X0) / stride_x;
    int row = (ty - TURCHESE_GRID_Y0) / stride_y;
    if (col < 0 || col >= TURCHESE_COLS || row < 0 || row >= TURCHESE_ROWS) return -1;
    int lx = (tx - TURCHESE_GRID_X0) - col * stride_x;
    int ly = (ty - TURCHESE_GRID_Y0) - row * stride_y;
    if (lx >= TURCHESE_PAD_W || ly >= TURCHESE_PAD_H) return -1;
    return row * TURCHESE_COLS + col;
}

const UiRectBtn *ui_get_button_rect(int btn_id) {
    if (btn_id < 0 || btn_id >= UI_BTN_COUNT) return NULL;
    return &BTN_RECTS[btn_id];
}

int ui_hit_test_button(int tx, int ty) {
    for (int i = 0; i < UI_BTN_COUNT; i++) {
        const UiRectBtn *b = &BTN_RECTS[i];
        if (tx >= b->x && tx < b->x + b->w && ty >= b->y && ty < b->y + b->h) {
            return i;
        }
    }
    return BTN_NONE;
}

/* 64-Step Touch Drum-Machine Screen Geometry */
static const UiRectBtn SEQ_BAR_RECTS[SEQ_BTN_COUNT] = {
    {   4, 3, 38, 18, "PLAY" }, /* SEQ_BTN_PLAY  */
    {  44, 3, 34, 18, "REC"  }, /* SEQ_BTN_REC   */
    {  80, 3, 44, 18, "LEN"  }, /* SEQ_BTN_LEN   */
    { 126, 3, 44, 18, "DUR"  }, /* SEQ_BTN_DUR   */
    { 172, 3, 34, 18, "CHD"  }, /* SEQ_BTN_CHORD */
    { 208, 3, 44, 18, "KEYS" }  /* SEQ_BTN_BACK  */
};

static const UiRectBtn SEQ_PAGE_RECTS[SEQ_PAGE_COUNT] = {
    {   4, 24, 60, 16, "01-16" },
    {  66, 24, 61, 16, "17-32" },
    { 129, 24, 61, 16, "33-48" },
    { 192, 24, 60, 16, "49-64" }
};

#define SEQ_GRID_X0    4
#define SEQ_GRID_Y0    44
#define SEQ_PAD_W      59
#define SEQ_PAD_H      28
#define SEQ_PAD_GAP_X  4
#define SEQ_PAD_GAP_Y  3

const UiRectBtn *ui_get_seq_bar_rect(int btn_id) {
    if (btn_id < 0 || btn_id >= SEQ_BTN_COUNT) return NULL;
    return &SEQ_BAR_RECTS[btn_id];
}

int ui_hit_test_seq_bar(int tx, int ty) {
    for (int i = 0; i < SEQ_BTN_COUNT; i++) {
        const UiRectBtn *b = &SEQ_BAR_RECTS[i];
        if (tx >= b->x && tx < b->x + b->w && ty >= b->y && ty < b->y + b->h) {
            return i;
        }
    }
    return BTN_NONE;
}

const UiRectBtn *ui_get_seq_page_rect(int page_0_3) {
    if (page_0_3 < 0 || page_0_3 >= SEQ_PAGE_COUNT) return NULL;
    return &SEQ_PAGE_RECTS[page_0_3];
}

int ui_hit_test_seq_page(int tx, int ty) {
    for (int i = 0; i < SEQ_PAGE_COUNT; i++) {
        const UiRectBtn *b = &SEQ_PAGE_RECTS[i];
        if (tx >= b->x && tx < b->x + b->w && ty >= b->y && ty < b->y + b->h) {
            return i;
        }
    }
    return -1;
}

void ui_get_seq_pad_rect(int pad_0_15, int16_t *x, int16_t *y, int16_t *w, int16_t *h) {
    if (pad_0_15 < 0) pad_0_15 = 0;
    if (pad_0_15 >= SEQ_PADS_PER_PAGE) pad_0_15 = SEQ_PADS_PER_PAGE - 1;
    int col = pad_0_15 % SEQ_GRID_COLS;
    int row = pad_0_15 / SEQ_GRID_COLS;
    *x = (int16_t)(SEQ_GRID_X0 + col * (SEQ_PAD_W + SEQ_PAD_GAP_X));
    *y = (int16_t)(SEQ_GRID_Y0 + row * (SEQ_PAD_H + SEQ_PAD_GAP_Y));
    *w = SEQ_PAD_W;
    *h = SEQ_PAD_H;
}

int ui_hit_test_seq_pad(int tx, int ty) {
    if (tx < SEQ_GRID_X0 || ty < SEQ_GRID_Y0) return -1;
    int sx = SEQ_PAD_W + SEQ_PAD_GAP_X;
    int sy = SEQ_PAD_H + SEQ_PAD_GAP_Y;
    int col = (tx - SEQ_GRID_X0) / sx;
    int row = (ty - SEQ_GRID_Y0) / sy;
    if (col < 0 || col >= SEQ_GRID_COLS || row < 0 || row >= SEQ_GRID_ROWS) return -1;
    int lx = (tx - SEQ_GRID_X0) - col * sx;
    int ly = (ty - SEQ_GRID_Y0) - row * sy;
    if (lx >= SEQ_PAD_W || ly >= SEQ_PAD_H) return -1;
    return row * SEQ_GRID_COLS + col;
}

void ui_get_piano_key_geom(int semitone, PianoKeyGeom *out) {
    if (semitone < 0) semitone = 0;
    if (semitone > 26) semitone = 26;
    const KeyMapEntry *e = &PIANO_MAP[semitone];
    out->semitone = e->semitone;
    out->is_black = (e->is_black != 0);
    if (out->is_black) {
        out->x = (int16_t)((e->white_pos + 1) * 16 - 5);
        out->y = PIANO_Y_TOP;
        out->w = 10;
        out->h = PIANO_BLACK_H;
    } else {
        out->x = (int16_t)(e->white_pos * 16);
        out->y = PIANO_Y_TOP;
        out->w = 16;
        out->h = PIANO_Y_BOTTOM - PIANO_Y_TOP + 1;
    }
}

int ui_hit_test_piano(int tx, int ty) {
    if (tx < 0 || tx >= 256 || ty < PIANO_Y_TOP || ty > PIANO_Y_BOTTOM) {
        return -1;
    }
    if (ty < PIANO_Y_TOP + PIANO_BLACK_H) {
        for (int i = 0; i < 27; i++) {
            if (!PIANO_MAP[i].is_black) continue;
            PianoKeyGeom g;
            ui_get_piano_key_geom(i, &g);
            if (tx >= g.x && tx < g.x + g.w && ty >= g.y && ty < g.y + g.h) {
                return i;
            }
        }
    }
    int w_idx = tx / 16;
    if (w_idx < 0) w_idx = 0;
    if (w_idx > 15) w_idx = 15;
    for (int i = 0; i < 27; i++) {
        if (!PIANO_MAP[i].is_black && PIANO_MAP[i].white_pos == w_idx) {
            return i;
        }
    }
    return -1;
}

uint8_t ui_get_mode_page_count(UiMode m) {
    switch (m) {
    case MODE_HOME: return 2;
    case MODE_EDIT: return 3;
    case MODE_ENV:  return 2;
    case MODE_LFO:  return 1;
    case MODE_FX:   return 2;
    case MODE_SEL:  return 1;
    case MODE_ARP:  return 2;
    case MODE_SEQ:  return 2;
    case MODE_GLO:  return 1;
    case MODE_SAVE: return 1;
    default:        return 1;
    }
}

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void adj_u8(uint8_t *v, int delta, int lo, int hi) {
    *v = (uint8_t)clamp_int((int)(*v) + delta, lo, hi);
}

static void adj_i8(int8_t *v, int delta, int lo, int hi) {
    *v = (int8_t)clamp_int((int)(*v) + delta, lo, hi);
}

static void adjust_right_knob(UiState *ui, SynthEngine *s, int slot, int delta) {
    SynthPatch *p = &s->bank.live_patch;
    uint8_t pg = ui->subpage[ui->mode] % ui_get_mode_page_count(ui->mode);

    switch (ui->mode) {
    case MODE_HOME:
        if (pg == 0) {
            if (slot == 0) adj_u8(&p->flt_cutoff, delta, 0, 127);
            else if (slot == 1) adj_u8(&p->flt_reso, delta, 0, 127);
            else if (slot == 2) adj_u8(&p->osc1_pos, delta, 0, 127);
            else adj_u8(&p->fx_delay_mix, delta, 0, 127);
        } else {
            if (slot == 0) adj_u8(&p->flt_type, delta > 0 ? 1 : -1, 0, FLT_COUNT - 1);
            else if (slot == 1) adj_u8(&p->flt_drive, delta, 0, 127);
            else if (slot == 2) adj_i8(&p->flt_env2_amt, delta, -64, 63);
            else adj_u8(&p->macro_val, delta, 0, 127);
        }
        break;

    case MODE_EDIT:
        if (pg == 0) {
            if (slot == 0) adj_u8(&p->osc1_wt, delta > 0 ? 1 : -1, 0, ECTO_NUM_WAVETABLES - 1);
            else if (slot == 1) adj_u8(&p->osc1_pos, delta, 0, 127);
            else if (slot == 2) adj_u8(&p->osc1_warp, delta > 0 ? 1 : -1, 0, WARP_COUNT - 1);
            else adj_u8(&p->osc1_warp_amt, delta, 0, 127);
        } else if (pg == 1) {
            if (slot == 0) adj_u8(&p->osc2_wt, delta > 0 ? 1 : -1, 0, ECTO_NUM_WAVETABLES - 1);
            else if (slot == 1) adj_u8(&p->osc2_pos, delta, 0, 127);
            else if (slot == 2) adj_i8(&p->osc2_semi, delta > 0 ? 1 : -1, -24, 24);
            else adj_u8(&p->osc2_level, delta, 0, 127);
        } else {
            if (slot == 0) adj_u8(&p->sub_shape, delta > 0 ? 1 : -1, 0, SUB_COUNT - 1);
            else if (slot == 1) adj_u8(&p->sub_level, delta, 0, 127);
            else if (slot == 2) adj_u8(&p->noise_color, delta > 0 ? 1 : -1, 0, 1);
            else adj_u8(&p->noise_level, delta, 0, 127);
        }
        break;

    case MODE_ENV:
        if (pg == 0) {
            if (slot == 0) adj_u8(&p->env1_a, delta, 0, 127);
            else if (slot == 1) adj_u8(&p->env1_d, delta, 0, 127);
            else if (slot == 2) adj_u8(&p->env1_s, delta, 0, 127);
            else adj_u8(&p->env1_r, delta, 0, 127);
        } else {
            if (slot == 0) adj_u8(&p->env2_a, delta, 0, 127);
            else if (slot == 1) adj_u8(&p->env2_d, delta, 0, 127);
            else if (slot == 2) adj_u8(&p->env2_dest, delta > 0 ? 1 : -1, 0, ENV2_DEST_COUNT - 1);
            else adj_i8(&p->flt_env2_amt, delta, -64, 63);
        }
        break;

    case MODE_LFO:
        if (slot == 0) adj_u8(&p->lfo_shape, delta > 0 ? 1 : -1, 0, LFO_COUNT - 1);
        else if (slot == 1) adj_u8(&p->lfo_rate, delta, 0, 127);
        else if (slot == 2) adj_u8(&p->lfo_depth, delta, 0, 127);
        else adj_u8(&p->lfo_dest, delta > 0 ? 1 : -1, 0, LFO_DEST_COUNT - 1);
        break;

    case MODE_FX:
        if (pg == 0) {
            if (slot == 0) adj_u8(&p->fx_dist_drive, delta, 0, 127);
            else if (slot == 1) adj_u8(&p->fx_dist_crush, delta, 0, 127);
            else if (slot == 2) adj_u8(&p->fx_chorus_mix, delta, 0, 127);
            else adj_u8(&p->fx_chorus_rate, delta, 0, 127);
        } else {
            if (slot == 0) adj_u8(&p->fx_delay_mix, delta, 0, 127);
            else if (slot == 1) adj_u8(&p->fx_delay_fb, delta, 0, 127);
            else if (slot == 2) adj_u8(&p->fx_delay_time, delta, 0, 127);
            else adj_u8(&p->flt_drive, delta, 0, 127);
        }
        break;

    case MODE_SEL:
        if (slot == 0) adj_u8(&p->scale_type, delta > 0 ? 1 : -1, 0, SCALE_COUNT - 1);
        else if (slot == 1) adj_u8(&p->scale_root, delta > 0 ? 1 : -1, 0, 11);
        else if (slot == 2) adj_u8(&p->chord_mode, delta > 0 ? 1 : -1, 0, CHORD_COUNT - 1);
        else adj_u8(&p->poly_mode, delta > 0 ? 1 : -1, 0, 1);
        seq_rebuild_arp_pool(s);
        break;

    case MODE_ARP:
        if (pg == 0) {
            if (slot == 0) {
                uint8_t prev = p->arp_on;
                adj_u8(&p->arp_on, delta > 0 ? 1 : -1, 0, 1);
                if (prev && !p->arp_on && !s->hold_active && s->held_key_idx < 0) synth_all_notes_off(s);
                else if (p->arp_on && (s->hold_active || s->held_key_idx >= 0)) s->clock_acc = 0x7FFFFFFFu;
            }
            else if (slot == 1) adj_u8(&p->arp_mode, delta > 0 ? 1 : -1, 0, ARP_COUNT - 1);
            else if (slot == 2) adj_u8(&p->arp_div, delta > 0 ? 1 : -1, 0, 3);
            else adj_u8(&p->arp_oct, delta > 0 ? 1 : -1, 1, 3);
        } else {
            if (slot == 0) adj_u8(&p->chord_mode, delta > 0 ? 1 : -1, 0, CHORD_COUNT - 1);
            else if (slot == 1) adj_u8(&p->arp_gate, delta, 15, 127);
            else if (slot == 2) adj_u8(&s->bank.bpm, delta, 40, 240);
            else adj_u8(&p->scale_type, delta > 0 ? 1 : -1, 0, SCALE_COUNT - 1);
        }
        seq_rebuild_arp_pool(s);
        break;

    case MODE_SEQ: {
        uint8_t step = s->seq_edit_step % ECTO_SEQ_STEPS;
        if (pg == 0) {
            if (slot == 0) {
                int ns = ((int)s->seq_edit_step + (delta > 0 ? 1 : -1) + ECTO_SEQ_STEPS) % ECTO_SEQ_STEPS;
                s->seq_edit_step = (uint8_t)ns;
                ui->seq_page = (uint8_t)(s->seq_edit_step / SEQ_PADS_PER_PAGE);
            } else if (slot == 1) {
                adj_u8(&s->bank.seq[step].active, delta > 0 ? 1 : -1, 0, 1);
                if (s->bank.seq[step].active && s->bank.seq[step].len < 1u) {
                    s->bank.seq[step].len = 1u;
                }
            } else if (slot == 2) {
                adj_u8(&s->bank.seq[step].note, delta > 0 ? 1 : -1, 24, 96);
            } else {
                if (s->bank.seq[step].len < 1u) s->bank.seq[step].len = 1u;
                adj_u8(&s->bank.seq[step].len, delta > 0 ? 1 : -1, 1, ECTO_SEQ_STEPS);
            }
        } else {
            if (slot == 0) adj_u8(&s->bank.bpm, delta, 40, 240);
            else if (slot == 1) adj_u8(&s->bank.seq_len, delta > 0 ? 1 : -1, 1, ECTO_SEQ_STEPS);
            else if (slot == 2) adj_u8(&p->arp_gate, delta, 15, 127);
            else {
                uint8_t fl = (s->bank.seq[step].accent ? 1u : 0u) | (s->bank.seq[step].chord ? 2u : 0u);
                fl = (uint8_t)((fl + (delta > 0 ? 1u : 3u)) & 3u);
                s->bank.seq[step].accent = (uint8_t)(fl & 1u);
                s->bank.seq[step].chord  = (uint8_t)((fl >> 1) & 1u);
            }
        }
        break;
    }

    case MODE_GLO:
        if (slot == 0) adj_u8(&s->bank.bpm, delta, 40, 240);
        else if (slot == 1) adj_u8(&p->poly_mode, delta > 0 ? 1 : -1, 0, 1);
        else if (slot == 2) adj_u8(&p->glide, delta, 0, 127);
        else adj_i8(&p->osc2_detune, delta, -64, 63);
        break;

    case MODE_SAVE:
        if (slot == 0) {
            bank_step_preset_in_category(&s->bank, delta > 0 ? 1 : -1);
        } else if (slot == 1 && delta > 0) {
            bank_store_live_to_preset(&s->bank, s->bank.current_preset);
            bool ok = bank_save_sd(&s->bank);
            snprintf(ui->status_msg, sizeof(ui->status_msg), ok ? "SAVED TO SD!" : "SD SAVE UNAVAIL");
            ui->save_toast_frames = 90;
        } else if (slot == 2 && delta > 0) {
            bank_store_live_to_preset(&s->bank, s->bank.current_preset);
            snprintf(ui->status_msg, sizeof(ui->status_msg), "STORED IN P%02d", s->bank.current_preset + 1);
            ui->save_toast_frames = 90;
        } else if (slot == 3 && delta > 0) {
            bank_init_defaults(&s->bank);
            snprintf(ui->status_msg, sizeof(ui->status_msg), "FACTORY RESTORED");
            ui->save_toast_frames = 90;
        }
        break;

    default:
        break;
    }
}

static void adjust_knob(UiState *ui, SynthEngine *s, KnobId k, int delta) {
    switch (k) {
    case KNOB_L_UP:
        adj_u8(&s->bank.master_vol, delta, 0, 127);
        break;
    case KNOB_L_LEFT: {
        uint8_t cnt = ui_get_mode_page_count(ui->mode);
        int pg = (int)ui->subpage[ui->mode] + (delta > 0 ? 1 : -1);
        if (pg < 0) pg = cnt - 1;
        if (pg >= cnt) pg = 0;
        ui->subpage[ui->mode] = (uint8_t)pg;
        break;
    }
    case KNOB_L_RIGHT: {
        int step = (delta > 0) ? (delta >= 8 ? 4 : 1) : (delta <= -8 ? -4 : -1);
        bank_step_preset_in_category(&s->bank, step);
        synth_clear_fx_tails(s);
        seq_rebuild_arp_pool(s);
        break;
    }
    case KNOB_L_DOWN: {
        /* D-Pad Down = vALGO: switches across 6 Synth Categories (LEAD/BASS/PAD/PLUCK/PIANO/SEQ) */
        int ncat = ((int)s->bank.active_category + (delta > 0 ? 1 : -1) + CAT_COUNT) % CAT_COUNT;
        bank_select_category(&s->bank, (uint8_t)ncat);
        synth_clear_fx_tails(s);
        uint8_t slen = s->bank.seq_len < 1 ? 16 : s->bank.seq_len;
        s->seq_edit_step = (uint8_t)(s->seq_edit_step % slen);
        seq_rebuild_arp_pool(s);
        break;
    }
    case KNOB_R_Y: adjust_right_knob(ui, s, 0, delta); break;
    case KNOB_R_X: adjust_right_knob(ui, s, 1, delta); break;
    case KNOB_R_A: adjust_right_knob(ui, s, 2, delta); break;
    case KNOB_R_B: adjust_right_knob(ui, s, 3, delta); break;
    default: break;
    }
}

void ui_init(UiState *ui) {
    memset(ui, 0, sizeof(*ui));
    ui->mode = MODE_HOME;
    ui->active_knob = KNOB_R_Y;
    ui->octave = 0;
    ui->active_key = -1;
    ui->active_btn = BTN_NONE;
    snprintf(ui->status_msg, sizeof(ui->status_msg), "ECTO DS READY");
}

static void ensure_step_in_seq_len(PatchBank *bank, uint8_t step) {
    if (step >= bank->seq_len) {
        uint8_t page_end = (uint8_t)(((step / SEQ_PADS_PER_PAGE) + 1u) * SEQ_PADS_PER_PAGE);
        if (page_end > ECTO_SEQ_STEPS) page_end = ECTO_SEQ_STEPS;
        bank->seq_len = page_end;
    }
}

static uint8_t cycle_step_len(uint8_t cur) {
    static const uint8_t LENS[6] = { 1, 2, 4, 8, 16, 32 };
    for (int i = 0; i < 6; i++) {
        if (cur < LENS[i]) return LENS[i];
        if (cur == LENS[i]) return LENS[(i + 1) % 6];
    }
    return 1;
}

static void audition_step_note(SynthEngine *s, const SeqStep *st) {
    if (s->seq_playing) return;
    uint8_t note = st->note;
    if (note < 12) note = 48;
    if (note > 108) note = 108;
    int vi = synth_note_on(s, note, st->accent ? 127 : 98);
    if (vi >= 0 && vi < ECTO_MAX_VOICES) {
        s->voice_gate_left[vi] = 3600u; /* ~163 ms preview; releases into full ambient tail */
    }
}

void ui_update(UiState *ui, SynthEngine *s, uint32_t k_down, uint32_t k_held,
               bool touching, uint16_t tx, uint16_t ty) {
    if (ui->save_toast_frames > 0) ui->save_toast_frames--;

    /* 0. Track SELECT press so tap toggles Turchese 8x6 deck without colliding with SELECT+START or SELECT+L/R */
    if (k_down & KEY_SELECT) {
        ui->select_was_held = true;
        ui->select_combo_used = false;
    }
    if ((k_held & KEY_SELECT) && (k_down & (KEY_START | KEY_L | KEY_R))) {
        ui->select_combo_used = true;
    }

    if ((k_down & KEY_START) && !(k_held & KEY_SELECT)) {
        seq_toggle_play(s);
    }

    /* L / R directional repeat */
    int dir = 0;
    bool trigger_step = false;
    if (k_down & KEY_L) { dir = -1; trigger_step = true; ui->lr_hold_frames = 0; }
    else if (k_down & KEY_R) { dir = +1; trigger_step = true; ui->lr_hold_frames = 0; }
    else if ((k_held & KEY_L) && !(k_held & KEY_R)) {
        dir = -1;
        ui->lr_hold_frames++;
        if (ui->lr_hold_frames > 14 && (ui->lr_hold_frames % 3) == 0) trigger_step = true;
    } else if ((k_held & KEY_R) && !(k_held & KEY_L)) {
        dir = +1;
        ui->lr_hold_frames++;
        if (ui->lr_hold_frames > 14 && (ui->lr_hold_frames % 3) == 0) trigger_step = true;
    } else {
        ui->lr_hold_frames = 0;
    }

    if (ui->seq_deck_mode) {
        /* Drum-Machine Controls: D-Pad navigates 64 steps; A=Add, Y=Delete, X=Length, B=Accent, L/R=Pitch */
        int step = (int)(s->seq_edit_step % ECTO_SEQ_STEPS);
        bool moved = false;
        if (k_down & KEY_LEFT)  { step = (step + ECTO_SEQ_STEPS - 1) % ECTO_SEQ_STEPS; moved = true; }
        if (k_down & KEY_RIGHT) { step = (step + 1) % ECTO_SEQ_STEPS; moved = true; }
        if (k_down & KEY_UP)    { step = (step + ECTO_SEQ_STEPS - 4) % ECTO_SEQ_STEPS; moved = true; }
        if (k_down & KEY_DOWN)  { step = (step + 4) % ECTO_SEQ_STEPS; moved = true; }
        if (moved) {
            s->seq_edit_step = (uint8_t)step;
            ui->seq_page = (uint8_t)((step / SEQ_PADS_PER_PAGE) & 3);
        }

        SeqStep *st = &s->bank.seq[s->seq_edit_step % ECTO_SEQ_STEPS];
        if (k_down & KEY_A) {
            if (st->note < 24 || st->note > 96) st->note = 48;
            if (st->len < 1 || st->len > ECTO_SEQ_STEPS) st->len = 1;
            st->active = 1;
            ensure_step_in_seq_len(&s->bank, s->seq_edit_step);
            audition_step_note(s, st);
        }
        if (k_down & KEY_Y) {
            st->active = 0;
            st->accent = 0;
            st->chord  = 0;
            st->len    = 1;
        }
        if (k_down & KEY_X) {
            st->len = cycle_step_len(st->len);
            if (st->note < 24 || st->note > 96) st->note = 48;
            st->active = 1;
            ensure_step_in_seq_len(&s->bank, s->seq_edit_step);
            audition_step_note(s, st);
        }
        if (k_down & KEY_B) {
            st->accent = st->accent ? 0u : 1u;
        }
        if (trigger_step && dir != 0) {
            if (k_held & KEY_SELECT) ui->select_combo_used = true;
            int step_amt = (k_held & KEY_SELECT) ? 12 : 1;
            adj_u8(&st->note, dir * step_amt, 24, 96);
            if (k_down & (KEY_L | KEY_R)) audition_step_note(s, st);
        }
    } else {
        /* 1. Knob Selection via D-Pad (Left 4) and Y/X/A/B (Right 4) */
        if (k_down & KEY_UP)    ui->active_knob = KNOB_L_UP;
        if (k_down & KEY_LEFT)  ui->active_knob = KNOB_L_LEFT;
        if (k_down & KEY_RIGHT) ui->active_knob = KNOB_L_RIGHT;
        if (k_down & KEY_DOWN)  ui->active_knob = KNOB_L_DOWN;
        if (k_down & KEY_Y)     ui->active_knob = KNOB_R_Y;
        if (k_down & KEY_X)     ui->active_knob = KNOB_R_X;
        if (k_down & KEY_A)     ui->active_knob = KNOB_R_A;
        if (k_down & KEY_B)     ui->active_knob = KNOB_R_B;

        if (trigger_step && dir != 0) {
            if (k_held & KEY_SELECT) ui->select_combo_used = true;
            int mult = (k_held & KEY_SELECT) ? 8 : (ui->lr_hold_frames > 36 ? 3 : 1);
            adjust_knob(ui, s, ui->active_knob, dir * mult);
        }
    }

    /* Toggle Isomorphic 8x6 Pad grid on clean SELECT release */
    if (!(k_held & KEY_SELECT) && ui->select_was_held) {
        ui->select_was_held = false;
        if (!ui->select_combo_used) {
            if (ui->seq_deck_mode) {
                ui->seq_deck_mode = false;
                ui->turchese_grid_mode = true;
            } else {
                ui->turchese_grid_mode = !ui->turchese_grid_mode;
            }
            if (ui->active_key >= 0) {
                ui->active_key = -1;
                seq_trigger_key_up(s);
            }
            ui->active_btn = BTN_NONE;
        }
    }

    /* 3. Touchscreen Input: SEQ64 Drum-Machine Deck OR Turchese 8x6 Deck OR Standard Deck */
    if (ui->seq_deck_mode) {
        if (touching) {
            bool fresh_tap = !ui->prev_touch;
            int hit_bar  = ui_hit_test_seq_bar(tx, ty);
            int hit_page = ui_hit_test_seq_page(tx, ty);
            int hit_pad  = ui_hit_test_seq_pad(tx, ty);

            ui->active_btn = (hit_bar != BTN_NONE) ? (int8_t)hit_bar : BTN_NONE;

            if (fresh_tap && hit_bar != BTN_NONE) {
                SeqStep *st = &s->bank.seq[s->seq_edit_step % ECTO_SEQ_STEPS];
                switch (hit_bar) {
                case SEQ_BTN_PLAY:
                    seq_toggle_play(s);
                    break;
                case SEQ_BTN_REC:
                    seq_toggle_rec(s);
                    break;
                case SEQ_BTN_LEN:
                    if (s->bank.seq_len < 16) s->bank.seq_len = 16;
                    else if (s->bank.seq_len < 32) s->bank.seq_len = 32;
                    else if (s->bank.seq_len < 48) s->bank.seq_len = 48;
                    else if (s->bank.seq_len < 64) s->bank.seq_len = 64;
                    else s->bank.seq_len = 16;
                    break;
                case SEQ_BTN_DUR:
                    st->len = cycle_step_len(st->len);
                    if (st->note < 24 || st->note > 96) st->note = 48;
                    st->active = 1;
                    ensure_step_in_seq_len(&s->bank, s->seq_edit_step);
                    audition_step_note(s, st);
                    break;
                case SEQ_BTN_CHORD:
                    st->chord = st->chord ? 0u : 1u;
                    break;
                case SEQ_BTN_BACK:
                    ui->seq_deck_mode = false;
                    ui->active_btn = BTN_NONE;
                    break;
                default:
                    break;
                }
            } else if (fresh_tap && hit_page >= 0 && hit_page < SEQ_PAGE_COUNT) {
                ui->seq_page = (uint8_t)hit_page;
                s->seq_edit_step = (uint8_t)(hit_page * SEQ_PADS_PER_PAGE + (s->seq_edit_step & 15));
            } else if (fresh_tap && hit_pad >= 0 && hit_pad < SEQ_PADS_PER_PAGE) {
                uint8_t step_idx = (uint8_t)(ui->seq_page * SEQ_PADS_PER_PAGE + hit_pad);
                SeqStep *st = &s->bank.seq[step_idx];
                if (s->seq_edit_step == step_idx) {
                    st->active = st->active ? 0u : 1u;
                    if (st->active) {
                        if (st->note < 24 || st->note > 96) st->note = 48;
                        if (st->len < 1 || st->len > ECTO_SEQ_STEPS) st->len = 1;
                        ensure_step_in_seq_len(&s->bank, step_idx);
                        audition_step_note(s, st);
                    }
                } else {
                    s->seq_edit_step = step_idx;
                    if (st->active) audition_step_note(s, st);
                }
            }
        } else {
            ui->active_btn = BTN_NONE;
        }
    } else if (ui->turchese_grid_mode) {
        if (touching) {
            bool fresh_tap = !ui->prev_touch;
            int hit_bar = ui_hit_test_turchese_bar(tx, ty);
            int hit_pad = ui_hit_test_turchese_pad(tx, ty);

            ui->active_btn = (hit_bar != BTN_NONE) ? (int8_t)hit_bar : BTN_NONE;

            if (fresh_tap && hit_bar != BTN_NONE) {
                switch (hit_bar) {
                case TURCHESE_BTN_OCT_MINUS:
                    if (ui->octave > -3) ui->octave--;
                    break;
                case TURCHESE_BTN_OCT_PLUS:
                    if (ui->octave < 3) ui->octave++;
                    break;
                case TURCHESE_BTN_HOLD:
                    seq_set_hold(s, !s->hold_active);
                    break;
                case TURCHESE_BTN_SCALE:
                    s->bank.live_patch.scale_type = (uint8_t)((s->bank.live_patch.scale_type + 1u) % SCALE_COUNT);
                    seq_rebuild_arp_pool(s);
                    break;
                case TURCHESE_BTN_BACK:
                    ui->turchese_grid_mode = false;
                    ui->active_btn = BTN_NONE;
                    if (ui->active_key >= 0) {
                        ui->active_key = -1;
                        seq_trigger_key_up(s);
                    }
                    break;
                default:
                    break;
                }
            }

            if (ui->turchese_grid_mode) {
                if (hit_pad >= 0) {
                    if (hit_pad != ui->active_key) {
                        TurchesePadGeom pg;
                        ui_get_turchese_pad_geom(ui, s, hit_pad, &pg);
                        ui->active_key = (int8_t)hit_pad;
                        seq_trigger_key_down(s, (int8_t)hit_pad, pg.midi_note);
                    }
                } else if (ui->active_key >= 0 && hit_bar == BTN_NONE) {
                    ui->active_key = -1;
                    seq_trigger_key_up(s);
                }
            }
        } else {
            ui->active_btn = BTN_NONE;
            if (ui->active_key >= 0) {
                ui->active_key = -1;
                seq_trigger_key_up(s);
            }
        }
    } else if (touching) {
        bool fresh_tap = !ui->prev_touch;
        int hit_btn = ui_hit_test_button(tx, ty);
        int hit_key = ui_hit_test_piano(tx, ty);

        ui->active_btn = (hit_btn != BTN_NONE) ? (int8_t)hit_btn : BTN_NONE;

        if (fresh_tap && hit_btn != BTN_NONE) {
            switch (hit_btn) {
            case BTN_FX:
                if (ui->mode == MODE_FX) ui->subpage[MODE_FX] = (uint8_t)((ui->subpage[MODE_FX] + 1) % ui_get_mode_page_count(MODE_FX));
                ui->mode = MODE_FX;
                break;
            case BTN_SEL:  ui->mode = MODE_SEL; break;
            case BTN_ENV:
                if (ui->mode == MODE_ENV) ui->subpage[MODE_ENV] = (uint8_t)((ui->subpage[MODE_ENV] + 1) % ui_get_mode_page_count(MODE_ENV));
                ui->mode = MODE_ENV;
                break;
            case BTN_LFO:  ui->mode = MODE_LFO; break;
            case BTN_EDIT:
                if (ui->mode == MODE_EDIT) ui->subpage[MODE_EDIT] = (uint8_t)((ui->subpage[MODE_EDIT] + 1) % ui_get_mode_page_count(MODE_EDIT));
                ui->mode = MODE_EDIT;
                break;
            case BTN_GLO:  ui->mode = MODE_GLO; break;
            case BTN_HOME:
                if (ui->mode == MODE_HOME) ui->subpage[MODE_HOME] = (uint8_t)((ui->subpage[MODE_HOME] + 1) % ui_get_mode_page_count(MODE_HOME));
                ui->mode = MODE_HOME;
                break;
            case BTN_SAVE: {
                ui->mode = MODE_SAVE;
                bank_store_live_to_preset(&s->bank, s->bank.current_preset);
                bool ok = bank_save_sd(&s->bank);
                snprintf(ui->status_msg, sizeof(ui->status_msg), ok ? "SAVED TO SD!" : "SD SAVE UNAVAIL");
                ui->save_toast_frames = 90;
                break;
            }
            case BTN_ARP:
                if (ui->mode == MODE_ARP) {
                    s->bank.live_patch.arp_on = s->bank.live_patch.arp_on ? 0u : 1u;
                    if (!s->bank.live_patch.arp_on && !s->hold_active && s->held_key_idx < 0) {
                        synth_all_notes_off(s);
                    } else if (s->bank.live_patch.arp_on) {
                        seq_rebuild_arp_pool(s);
                        if (s->hold_active || s->held_key_idx >= 0) s->clock_acc = 0x7FFFFFFFu;
                    }
                } else {
                    ui->mode = MODE_ARP;
                }
                break;
            case BTN_SEQ:
                if (ui->mode == MODE_SEQ) ui->subpage[MODE_SEQ] = (uint8_t)((ui->subpage[MODE_SEQ] + 1) % ui_get_mode_page_count(MODE_SEQ));
                ui->mode = MODE_SEQ;
                break;
            case BTN_PLAY:
                seq_toggle_play(s);
                break;
            case BTN_REC:
                seq_toggle_rec(s);
                if (s->seq_rec_arm) ui->mode = MODE_SEQ;
                break;
            case BTN_OCT_MINUS:
                if (ui->octave > -3) ui->octave--;
                break;
            case BTN_OCT_PLUS:
                if (ui->octave < 3) ui->octave++;
                break;
            case BTN_HOLD:
                seq_set_hold(s, !s->hold_active);
                break;
            case BTN_SEQ_DECK:
                ui->seq_deck_mode = true;
                ui->turchese_grid_mode = false;
                ui->mode = MODE_SEQ;
                ui->seq_page = (uint8_t)((s->seq_edit_step / SEQ_PADS_PER_PAGE) & 3u);
                ui->active_btn = BTN_NONE;
                if (ui->active_key >= 0) {
                    ui->active_key = -1;
                    seq_trigger_key_up(s);
                }
                break;
            default:
                break;
            }
        }

        if (hit_key >= 0) {
            if (hit_key != ui->active_key) {
                ui->active_key = (int8_t)hit_key;
                int midi = 48 + ((int)ui->octave * 12) + hit_key;
                if (midi < 12) midi = 12;
                if (midi > 108) midi = 108;
                seq_trigger_key_down(s, (int8_t)hit_key, (uint8_t)midi);
            }
        } else if (ui->active_key >= 0 && hit_btn == BTN_NONE) {
            ui->active_key = -1;
            seq_trigger_key_up(s);
        }
    } else {
        ui->active_btn = BTN_NONE;
        if (ui->active_key >= 0) {
            ui->active_key = -1;
            seq_trigger_key_up(s);
        }
    }

    ui->prev_touch = touching;
}

static void set_slot(KnobSlotInfo *out, const char *lbl, const char *val, int norm) {
    snprintf(out->label, sizeof(out->label), "%s", lbl);
    snprintf(out->val_str, sizeof(out->val_str), "%s", val);
    out->norm_0_127 = (uint8_t)clamp_int(norm, 0, 127);
}

void ui_get_left_knob_info(const UiState *ui, const SynthEngine *s, int slot, KnobSlotInfo *out) {
    char buf[10];

    switch (slot) {
    case 0:
        snprintf(buf, sizeof(buf), "%d", s->bank.master_vol);
        set_slot(out, "^VOLUME", buf, s->bank.master_vol);
        break;
    case 1: {
        uint8_t cnt = ui_get_mode_page_count(ui->mode);
        uint8_t pg = (ui->subpage[ui->mode] % cnt) + 1;
        snprintf(buf, sizeof(buf), "%d/%d", pg, cnt);
        set_slot(out, "<PAGE", buf, (pg * 127) / cnt);
        break;
    }
    case 2: {
        uint16_t start = 0, count = 12;
        bank_get_cat_range(s->bank.active_category, &start, &count);
        unsigned c = (count > 99u) ? 99u : (unsigned)count;
        int rel = (int)s->bank.current_preset - (int)start;
        if (rel < 0 || rel >= (int)c) rel = 0;
        snprintf(buf, sizeof(buf), "%02u/%02u", (unsigned)(rel + 1), c);
        set_slot(out, ">PRESET", buf, count > 1 ? ((rel * 127) / ((int)count - 1)) : 0);
        break;
    }
    default: {
        uint8_t cat = s->bank.active_category % CAT_COUNT;
        set_slot(out, "vALGO", cat_get_name(cat), (cat * 127) / (CAT_COUNT - 1));
        break;
    }
    }
}

void ui_get_right_knob_info(const UiState *ui, const SynthEngine *s, int slot, KnobSlotInfo *out) {
    const SynthPatch *p = &s->bank.live_patch;
    uint8_t pg = ui->subpage[ui->mode] % ui_get_mode_page_count(ui->mode);
    char b[10];

    switch (ui->mode) {
    case MODE_HOME:
        if (pg == 0) {
            if (slot == 0) { snprintf(b, sizeof(b), "%d", p->flt_cutoff); set_slot(out, "CUTOF", b, p->flt_cutoff); }
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->flt_reso); set_slot(out, "RESO", b, p->flt_reso); }
            else if (slot == 2) { snprintf(b, sizeof(b), "%d", p->osc1_pos); set_slot(out, "WTPOS", b, p->osc1_pos); }
            else { snprintf(b, sizeof(b), "%d", p->fx_delay_mix); set_slot(out, "DELAY", b, p->fx_delay_mix); }
        } else {
            if (slot == 0) set_slot(out, "FLT", flt_get_name(p->flt_type), (p->flt_type * 127) / (FLT_COUNT - 1));
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->flt_drive); set_slot(out, "DRIVE", b, p->flt_drive); }
            else if (slot == 2) { snprintf(b, sizeof(b), "%+d", p->flt_env2_amt); set_slot(out, "ENV2", b, p->flt_env2_amt + 64); }
            else { snprintf(b, sizeof(b), "%d", p->macro_val); set_slot(out, "MACRO", b, p->macro_val); }
        }
        break;

    case MODE_EDIT:
        if (pg == 0) {
            if (slot == 0) set_slot(out, "WT1", wt_get_name(p->osc1_wt), (p->osc1_wt * 127) / 15);
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->osc1_pos); set_slot(out, "POS1", b, p->osc1_pos); }
            else if (slot == 2) set_slot(out, "WARP", warp_get_name(p->osc1_warp), (p->osc1_warp * 127) / (WARP_COUNT - 1));
            else { snprintf(b, sizeof(b), "%d", p->osc1_warp_amt); set_slot(out, "W.AMT", b, p->osc1_warp_amt); }
        } else if (pg == 1) {
            if (slot == 0) set_slot(out, "WT2", wt_get_name(p->osc2_wt), (p->osc2_wt * 127) / 15);
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->osc2_pos); set_slot(out, "POS2", b, p->osc2_pos); }
            else if (slot == 2) { snprintf(b, sizeof(b), "%+d", p->osc2_semi); set_slot(out, "SEMI2", b, ((p->osc2_semi + 24) * 127) / 48); }
            else { snprintf(b, sizeof(b), "%d", p->osc2_level); set_slot(out, "LVL2", b, p->osc2_level); }
        } else {
            if (slot == 0) set_slot(out, "SUB", sub_get_name(p->sub_shape), (p->sub_shape * 127) / (SUB_COUNT - 1));
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->sub_level); set_slot(out, "SUBLV", b, p->sub_level); }
            else if (slot == 2) set_slot(out, "NOISE", p->noise_color ? "PINK" : "WHITE", p->noise_color ? 127 : 0);
            else { snprintf(b, sizeof(b), "%d", p->noise_level); set_slot(out, "NSELV", b, p->noise_level); }
        }
        break;

    case MODE_ENV:
        if (pg == 0) {
            if (slot == 0) { snprintf(b, sizeof(b), "%d", p->env1_a); set_slot(out, "ATK1", b, p->env1_a); }
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->env1_d); set_slot(out, "DEC1", b, p->env1_d); }
            else if (slot == 2) { snprintf(b, sizeof(b), "%d", p->env1_s); set_slot(out, "SUS1", b, p->env1_s); }
            else { snprintf(b, sizeof(b), "%d", p->env1_r); set_slot(out, "REL1", b, p->env1_r); }
        } else {
            if (slot == 0) { snprintf(b, sizeof(b), "%d", p->env2_a); set_slot(out, "ATK2", b, p->env2_a); }
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->env2_d); set_slot(out, "DEC2", b, p->env2_d); }
            else if (slot == 2) set_slot(out, "E2DST", env2_dest_get_name(p->env2_dest), (p->env2_dest * 127) / (ENV2_DEST_COUNT - 1));
            else { snprintf(b, sizeof(b), "%+d", p->flt_env2_amt); set_slot(out, "E2AMT", b, p->flt_env2_amt + 64); }
        }
        break;

    case MODE_LFO:
        if (slot == 0) set_slot(out, "SHAPE", lfo_shape_get_name(p->lfo_shape), (p->lfo_shape * 127) / (LFO_COUNT - 1));
        else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->lfo_rate); set_slot(out, "RATE", b, p->lfo_rate); }
        else if (slot == 2) { snprintf(b, sizeof(b), "%d", p->lfo_depth); set_slot(out, "DEPTH", b, p->lfo_depth); }
        else set_slot(out, "DEST", lfo_dest_get_name(p->lfo_dest), (p->lfo_dest * 127) / (LFO_DEST_COUNT - 1));
        break;

    case MODE_FX:
        if (pg == 0) {
            if (slot == 0) { snprintf(b, sizeof(b), "%d", p->fx_dist_drive); set_slot(out, "DRIVE", b, p->fx_dist_drive); }
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->fx_dist_crush); set_slot(out, "CRUSH", b, p->fx_dist_crush); }
            else if (slot == 2) { snprintf(b, sizeof(b), "%d", p->fx_chorus_mix); set_slot(out, "CHR.M", b, p->fx_chorus_mix); }
            else { snprintf(b, sizeof(b), "%d", p->fx_chorus_rate); set_slot(out, "CHR.R", b, p->fx_chorus_rate); }
        } else {
            if (slot == 0) { snprintf(b, sizeof(b), "%d", p->fx_delay_mix); set_slot(out, "DLY.M", b, p->fx_delay_mix); }
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->fx_delay_fb); set_slot(out, "DLY.F", b, p->fx_delay_fb); }
            else if (slot == 2) { snprintf(b, sizeof(b), "%d", p->fx_delay_time); set_slot(out, "DLY.T", b, p->fx_delay_time); }
            else { snprintf(b, sizeof(b), "%d", p->flt_drive); set_slot(out, "F.DRV", b, p->flt_drive); }
        }
        break;

    case MODE_SEL: {
        static const char *ROOTS[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
        if (slot == 0) set_slot(out, "SCALE", scale_get_name(p->scale_type), (p->scale_type * 127) / (SCALE_COUNT - 1));
        else if (slot == 1) set_slot(out, "ROOT", ROOTS[p->scale_root % 12], (p->scale_root * 127) / 11);
        else if (slot == 2) set_slot(out, "CHORD", chord_get_name(p->chord_mode), (p->chord_mode * 127) / (CHORD_COUNT - 1));
        else set_slot(out, "VOICE", p->poly_mode ? "MONO" : "POLY", p->poly_mode ? 127 : 0);
        break;
    }

    case MODE_ARP:
        if (pg == 0) {
            if (slot == 0) set_slot(out, "ARP", p->arp_on ? "ON" : "OFF", p->arp_on ? 127 : 0);
            else if (slot == 1) set_slot(out, "MODE", arp_mode_get_name(p->arp_mode), (p->arp_mode * 127) / (ARP_COUNT - 1));
            else if (slot == 2) set_slot(out, "DIV", arp_div_get_name(p->arp_div), (p->arp_div * 127) / 3);
            else { snprintf(b, sizeof(b), "%d", p->arp_oct); set_slot(out, "OCT", b, (p->arp_oct * 127) / 3); }
        } else {
            if (slot == 0) set_slot(out, "CHORD", chord_get_name(p->chord_mode), (p->chord_mode * 127) / (CHORD_COUNT - 1));
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", p->arp_gate); set_slot(out, "GATE", b, p->arp_gate); }
            else if (slot == 2) { snprintf(b, sizeof(b), "%d", s->bank.bpm); set_slot(out, "BPM", b, ((s->bank.bpm - 40) * 127) / 200); }
            else set_slot(out, "SCALE", scale_get_name(p->scale_type), (p->scale_type * 127) / (SCALE_COUNT - 1));
        }
        break;

    case MODE_SEQ: {
        static const char *FLAGS[4] = { "OFF", "ACC", "CHD", "A+C" };
        uint8_t step = s->seq_edit_step % ECTO_SEQ_STEPS;
        const SeqStep *st = &s->bank.seq[step];
        uint8_t st_len = st->len < 1 ? 1 : (st->len > ECTO_SEQ_STEPS ? ECTO_SEQ_STEPS : st->len);
        char nb[4];
        if (pg == 0) {
            if (slot == 0) { snprintf(b, sizeof(b), "%02d", step + 1); set_slot(out, "STEP", b, (step * 127) / (ECTO_SEQ_STEPS - 1)); }
            else if (slot == 1) set_slot(out, "ON/OF", st->active ? "ON" : "OFF", st->active ? 127 : 0);
            else if (slot == 2) set_slot(out, "NOTE", note_get_name(st->note, nb), ((st->note - 24) * 127) / 72);
            else { snprintf(b, sizeof(b), "%dS", st_len); set_slot(out, "NLEN", b, (st_len * 127) / ECTO_SEQ_STEPS); }
        } else {
            uint8_t fl = (st->accent ? 1u : 0u) | (st->chord ? 2u : 0u);
            if (slot == 0) { snprintf(b, sizeof(b), "%d", s->bank.bpm); set_slot(out, "BPM", b, ((s->bank.bpm - 40) * 127) / 200); }
            else if (slot == 1) { snprintf(b, sizeof(b), "%d", s->bank.seq_len); set_slot(out, "LEN", b, (s->bank.seq_len * 127) / ECTO_SEQ_STEPS); }
            else if (slot == 2) {
                if (p->arp_gate >= 126) set_slot(out, "GATE", "TIE", 127);
                else { snprintf(b, sizeof(b), "%d", p->arp_gate); set_slot(out, "GATE", b, p->arp_gate); }
            }
            else set_slot(out, "FLAG", FLAGS[fl & 3u], (fl * 127) / 3);
        }
        break;
    }

    case MODE_GLO:
        if (slot == 0) { snprintf(b, sizeof(b), "%d", s->bank.bpm); set_slot(out, "BPM", b, ((s->bank.bpm - 40) * 127) / 200); }
        else if (slot == 1) set_slot(out, "POLY", p->poly_mode ? "MONO" : "POLY", p->poly_mode ? 127 : 0);
        else if (slot == 2) { snprintf(b, sizeof(b), "%d", p->glide); set_slot(out, "GLIDE", b, p->glide); }
        else { snprintf(b, sizeof(b), "%+d", p->osc2_detune); set_slot(out, "DET2", b, p->osc2_detune + 64); }
        break;

    case MODE_SAVE:
        if (slot == 0) { snprintf(b, sizeof(b), "P%02d", (s->bank.current_preset % ECTO_NUM_PRESETS) + 1); set_slot(out, "SLOT", b, (s->bank.current_preset * 127) / (ECTO_NUM_PRESETS - 1)); }
        else if (slot == 1) set_slot(out, "SD", "R->SAV", 0);
        else if (slot == 2) set_slot(out, "COPY", "R->STR", 64);
        else set_slot(out, "INIT", "R->RST", 0);
        break;

    default:
        set_slot(out, "-", "-", 0);
        break;
    }
}
