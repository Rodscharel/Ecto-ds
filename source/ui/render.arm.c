#include "render.h"
#include "font5x7.h"
#include "levelbeat_logo.h"
#include "ecto_splash_bot.h"
#include "../synth/wavetables.h"
#include <stdio.h>
#include <string.h>

/* =========================================================================
 * RETRO SYNTH DESIGN TOKENS (Mustard / Industrial Teal / Coral / Obsidian)
 * ========================================================================= */
#define COL_GIALLO      bgr555(224, 190,  58)
#define COL_OCRA   bgr555(184, 152,  36)

#define COL_OTTANIO        bgr555( 66, 160, 152)
#define COL_ACQUAMARINA     bgr555(116, 214, 204)
#define COL_PETROLIO     bgr555( 34,  96,  90)

#define COL_CORALLO       bgr555(235,  80,  74)
#define COL_SALMONE    bgr555(255, 134, 128)
#define COL_CARMINIO    bgr555(162,  42,  38)

#define COL_NERO         bgr555( 19,  27,  26)
#define COL_ARDESIA       bgr555( 30,  42,  41)
#define COL_PIOMBO    bgr555( 52,  72,  70)
#define COL_ANTRACITE        bgr555( 38,  54,  52)
#define COL_CREMA       bgr555(245, 246, 240)
#define COL_PERLA   bgr555(184, 192, 188)
#define COL_AMBRA       bgr555(248, 184,  58)

static inline void put_px(uint16_t *fb, int x, int y, uint16_t c) {
    if ((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H) {
        fb[y * SCREEN_W + x] = c;
    }
}

/* Fast 32-bit dual-pixel horizontal span fill for ARM32 60 FPS throughput */
static void fill_rect(uint16_t *fb, int x, int y, int w, int h, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w;
    int y1 = y + h > SCREEN_H ? SCREEN_H : y + h;
    if (x0 >= x1 || y0 >= y1) return;

    uint32_t c32 = ((uint32_t)c << 16) | c;
    for (int py = y0; py < y1; py++) {
        uint16_t *row = &fb[py * SCREEN_W];
        int px = x0;
        if ((px & 1) != 0) {
            row[px++] = c;
        }
        uint32_t *row32 = (uint32_t *)&row[px];
        int pairs = (x1 - px) >> 1;
        for (int i = 0; i < pairs; i++) {
            row32[i] = c32;
        }
        px += pairs << 1;
        if (px < x1) {
            row[px] = c;
        }
    }
}

/* Precomputed corner inset helper (radius 2..5, zero sqrt) */
static inline int corner_inset(int row_from_edge, int r) {
    if (r <= 1) return 0;
    if (r == 2) return (row_from_edge == 0) ? 1 : 0;
    if (r == 3) return (row_from_edge == 0) ? 2 : (row_from_edge == 1) ? 1 : 0;
    if (r == 4) return (row_from_edge == 0) ? 2 : (row_from_edge <= 2) ? 1 : 0;
    return (row_from_edge == 0) ? 3 : (row_from_edge == 1) ? 2 : (row_from_edge <= 3) ? 1 : 0;
}

static void fill_round_rect(uint16_t *fb, int x, int y, int w, int h, int r, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    if (r <= 0 || w < 2 * r + 2 || h < 2 * r + 2) {
        fill_rect(fb, x, y, w, h, c);
        return;
    }
    for (int row = 0; row < r; row++) {
        int ins = corner_inset(row, r);
        fill_rect(fb, x + ins, y + row, w - 2 * ins, 1, c);
        fill_rect(fb, x + ins, y + h - 1 - row, w - 2 * ins, 1, c);
    }
    fill_rect(fb, x, y + r, w, h - 2 * r, c);
}

static void draw_round_rect(uint16_t *fb, int x, int y, int w, int h, int r, uint16_t c) {
    if (w <= 2 || h <= 2) return;
    if (r <= 0 || w < 2 * r + 2 || h < 2 * r + 2) {
        fill_rect(fb, x, y, w, 1, c);
        fill_rect(fb, x, y + h - 1, w, 1, c);
        fill_rect(fb, x, y, 1, h, c);
        fill_rect(fb, x + w - 1, y, 1, h, c);
        return;
    }
    int prev_ins = corner_inset(0, r);
    fill_rect(fb, x + prev_ins, y, w - 2 * prev_ins, 1, c);
    fill_rect(fb, x + prev_ins, y + h - 1, w - 2 * prev_ins, 1, c);
    for (int row = 1; row < r; row++) {
        int ins = corner_inset(row, r);
        int span = prev_ins - ins;
        if (span < 1) span = 1;
        fill_rect(fb, x + ins, y + row, span, 1, c);
        fill_rect(fb, x + w - ins - span, y + row, span, 1, c);
        fill_rect(fb, x + ins, y + h - 1 - row, span, 1, c);
        fill_rect(fb, x + w - ins - span, y + h - 1 - row, span, 1, c);
        prev_ins = ins;
    }
    fill_rect(fb, x, y + r, 1, h - 2 * r, c);
    fill_rect(fb, x + w - 1, y + r, 1, h - 2 * r, c);
}

static void draw_line(uint16_t *fb, int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? -(y1 - y0) : -(y0 - y1);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        put_px(fb, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static void draw_char(uint16_t *fb, int x, int y, char ch, uint16_t c) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    if (ch < 32 || ch > 95) ch = '?';
    const uint8_t *cols = FONT5X7[ch - 32];
    for (int col = 0; col < 5; col++) {
        uint8_t bits = cols[col];
        for (int row = 0; row < 7; row++) {
            if (bits & (1u << row)) {
                put_px(fb, x + col, y + row, c);
            }
        }
    }
}

static void draw_text(uint16_t *fb, int x, int y, const char *str, uint16_t c) {
    while (*str) {
        draw_char(fb, x, y, *str, c);
        x += 6;
        str++;
    }
}

static void draw_text_centered(uint16_t *fb, int x, int y, int w, int h, const char *str, uint16_t c) {
    int len = (int)strlen(str);
    int tw = len > 0 ? len * 6 - 1 : 0;
    int tx = x + (w - tw) / 2;
    int ty = y + (h - 7) / 2;
    draw_text(fb, tx, ty, str, c);
}

static const char *mode_get_name(UiMode m) {
    static const char *NAMES[MODE_COUNT] = {
        "HOME", "EDIT", "ENV", "LFO", "FX", "SEL", "ARP", "SEQ", "GLO", "SAVE"
    };
    return NAMES[m % MODE_COUNT];
}

/* Rounded Retro flat-tactile button */
static void draw_ocra_round_button(uint16_t *fb, int x, int y, int w, int h, int r,
                                 const char *label, bool pressed, bool is_coral,
                                 bool is_dark, bool active_ring, uint16_t pip_col) {
    int dy = pressed ? 1 : 0;
    uint16_t face  = is_coral ? COL_CORALLO    : is_dark ? COL_ARDESIA    : COL_OTTANIO;
    uint16_t hi    = is_coral ? COL_SALMONE : is_dark ? COL_PIOMBO : COL_ACQUAMARINA;
    uint16_t skirt = is_coral ? COL_CARMINIO : is_dark ? COL_NERO      : COL_PETROLIO;
    uint16_t fg    = (is_coral || is_dark) ? COL_CREMA : COL_NERO;

    /* Soft rounded drop shadow */
    fill_round_rect(fb, x + 1, y + 2, w - 1, h - 1, r, COL_OCRA);

    int bx = x, by = y + dy, bw = w, bh = h - 1;
    fill_round_rect(fb, bx, by, bw, bh, r, face);
    /* Bottom rounded bevel lip */
    fill_rect(fb, bx + r, by + bh - 3, bw - 2 * r, 2, skirt);
    /* Top subtle highlight */
    fill_rect(fb, bx + r, by + 1, bw - 2 * r, 1, hi);
    draw_round_rect(fb, bx, by, bw, bh, r, COL_NERO);

    if (active_ring) {
        draw_round_rect(fb, bx + 1, by + 1, bw - 2, bh - 3, r > 1 ? r - 1 : 1, COL_CREMA);
    }

    if (pip_col != 0) {
        fill_round_rect(fb, bx + bw - 7, by + 3, 4, 3, 1, pip_col);
    }

    draw_text_centered(fb, bx, by - 1, bw, bh - 2, label, fg);
}

static void draw_lcd_grid(uint16_t *fb, int x, int y, int w, int h) {
    for (int gx = 1; gx < 6; gx++) {
        int px = x + (gx * w) / 6;
        for (int py = y + 2; py < y + h - 2; py += 4) put_px(fb, px, py, COL_ANTRACITE);
    }
    for (int gy = 1; gy < 4; gy++) {
        int py = y + (gy * h) / 4;
        for (int px = x + 2; px < x + w - 2; px += 4) put_px(fb, px, py, COL_ANTRACITE);
    }
}

static bool is_step_sustained(const PatchBank *bank, int step_idx) {
    int slen = bank->seq_len;
    if (slen < 1 || slen > ECTO_SEQ_STEPS) slen = 16;
    if (step_idx >= slen) return false;
    for (int d = 1; d < slen && d < 32; d++) {
        int prev = step_idx - d;
        if (prev < 0) prev += slen;
        const SeqStep *st = &bank->seq[prev];
        if (st->active) {
            uint8_t l = st->len < 1u ? 1u : st->len;
            if ((int)l > d) return true;
        }
    }
    return false;
}

void render_top_lcd(uint16_t *fb, const UiState *ui, const SynthEngine *s) {
    const int fx = 65, fy = 24, fw = 187, fh = 120;
    const int cx = fx + 3, cy = fy + 3, cw = fw - 6, ch = fh - 6; /* 181 x 114 */
    fill_round_rect(fb, cx, cy, cw, ch, 4, COL_NERO);
    draw_round_rect(fb, cx, cy, cw, ch, 4, COL_PETROLIO);

    const SynthPatch *p = &s->bank.live_patch;
    uint8_t pg = ui->subpage[ui->mode] % ui_get_mode_page_count(ui->mode);
    char line[36];

    /* Top LCD status bar (rounded Slate header strip) */
    fill_round_rect(fb, cx + 2, cy + 2, cw - 4, 14, 3, COL_ARDESIA);
    snprintf(line, sizeof(line), "P%02d %-9s", (s->bank.current_preset % ECTO_NUM_PRESETS) + 1, p->name);
    draw_text(fb, cx + 4, cy + 5, line, COL_CREMA);

    fill_round_rect(fb, cx + 84, cy + 3, 26, 12, 3, COL_CORALLO);
    draw_text_centered(fb, cx + 84, cy + 3, 26, 12, mode_get_name(ui->mode), COL_CREMA);

    snprintf(line, sizeof(line), "O%+d", ui->octave);
    draw_text(fb, cx + 112, cy + 5, line, COL_AMBRA);

    if (s->seq_rec_arm) {
        fill_round_rect(fb, cx + 131, cy + 3, 21, 12, 3, COL_CORALLO);
        draw_text_centered(fb, cx + 131, cy + 3, 21, 12, "REC", COL_CREMA);
    } else if (s->seq_playing) {
        fill_round_rect(fb, cx + 131, cy + 3, 21, 12, 3, COL_OTTANIO);
        draw_text_centered(fb, cx + 131, cy + 3, 21, 12, "PLY", COL_NERO);
    } else {
        snprintf(line, sizeof(line), "%3d", s->bank.bpm);
        draw_text(fb, cx + 132, cy + 5, line, COL_ACQUAMARINA);
    }

    if (s->hold_active) {
        fill_round_rect(fb, cx + 154, cy + 3, 23, 12, 3, COL_ACQUAMARINA);
        draw_text_centered(fb, cx + 154, cy + 3, 23, 12, "HLD", COL_NERO);
    } else {
        for (int v = 0; v < 4; v++) {
            bool on = (s->active_voices_mask & (1u << v)) != 0;
            int vx = cx + 155 + (v & 1) * 10;
            int vy = cy + 4 + (v >> 1) * 6;
            fill_round_rect(fb, vx, vy, 8, 4, 1, on ? COL_CORALLO : COL_ANTRACITE);
        }
    }

    const int vx = cx + 3, vy = cy + 17, vw = cw - 6, vh = ch - 20; /* 175 x 94 */
    draw_lcd_grid(fb, vx, vy, vw, vh);

    switch (ui->mode) {
    case MODE_HOME: {
        snprintf(line, sizeof(line), "%s %s:%d R:%d",
                 pg == 0 ? "SCOPE" : "FLT/M", flt_get_name(p->flt_type), p->flt_cutoff, p->flt_reso);
        draw_text(fb, vx + 2, vy + 2, line, COL_ACQUAMARINA);

        int midy = vy + 48;
        draw_line(fb, vx + 2, midy, vx + vw - 3, midy, COL_ANTRACITE);

        /* Zero-crossing locked oscilloscope (60 FPS smooth) */
        uint8_t rd0 = s->scope_wr;
        int trig_off = 0;
        for (int i = 1; i < ECTO_SCOPE_LEN / 2; i++) {
            int16_t s0 = s->scope_buf[(rd0 + i - 1) & (ECTO_SCOPE_LEN - 1u)];
            int16_t s1 = s->scope_buf[(rd0 + i) & (ECTO_SCOPE_LEN - 1u)];
            if (s0 <= 0 && s1 > 0) { trig_off = i; break; }
        }

        int prev_x = vx + 2, prev_y = midy;
        const int span = 96;
        for (int i = 0; i < span; i++) {
            int16_t smp = s->scope_buf[(rd0 + trig_off + i) & (ECTO_SCOPE_LEN - 1u)];
            int px = vx + 2 + (i * (vw - 5)) / (span - 1);
            int py = midy - (smp * 32) / 32768;
            if (py < vy + 12) py = vy + 12;
            if (py > vy + vh - 13) py = vy + vh - 13;
            if (i > 0) {
                draw_line(fb, prev_x, prev_y + 1, px, py + 1, COL_PETROLIO);
                draw_line(fb, prev_x, prev_y, px, py, COL_ACQUAMARINA);
            }
            prev_x = px;
            prev_y = py;
        }

        snprintf(line, sizeof(line), "WT:%-8s ARP:%s CHD:%s",
                 wt_get_name(p->osc1_wt), p->arp_on ? "ON" : "OF", chord_get_name(p->chord_mode));
        draw_text(fb, vx + 2, vy + vh - 10, line, COL_AMBRA);
        break;
    }

    case MODE_EDIT: {
        const char *pg_lbl = (pg == 0) ? "OSC1 3D WT" : (pg == 1) ? "OSC2 3D WT" : "SUB + NOISE";
        snprintf(line, sizeof(line), "%s (%d/3)", pg_lbl, pg + 1);
        draw_text(fb, vx + 2, vy + 2, line, COL_AMBRA);

        uint8_t wt_id = (pg == 1) ? p->osc2_wt : p->osc1_wt;
        static const int layer_frames[3] = { 7, 4, 2 };
        for (int l = 0; l < 3; l++) {
            int ox = vx + 10 + (2 - l) * 6;
            int oy = vy + 51 - (2 - l) * 6;
            uint16_t lc = (l == 0) ? COL_ANTRACITE : (l == 1) ? COL_PETROLIO : COL_OTTANIO;
            int prev_x = ox, prev_y = oy;
            for (int i = 0; i <= 46; i++) {
                uint8_t idx = (uint8_t)((i * 127) / 46);
                int16_t smp = synth_eval_wt_frame_preview(wt_id, (uint8_t)layer_frames[l], idx);
                int px = ox + (i * (vw - 36)) / 46;
                int py = oy - (smp * 15) / 32768;
                if (i > 0) draw_line(fb, prev_x, prev_y, px, py, lc);
                prev_x = px; prev_y = py;
            }
        }

        int fx0 = vx + 4, fy0 = vy + 57;
        int prev_x = fx0, prev_y = fy0;
        for (int i = 0; i <= 56; i++) {
            uint8_t idx = (uint8_t)((i * 255) / 56);
            int16_t smp = (pg == 1)
                ? wt_sample_q15(p->osc2_wt, p->osc2_pos, ((uint32_t)idx) << 24)
                : synth_eval_osc1_preview(p, idx);
            int px = fx0 + (i * (vw - 24)) / 56;
            int py = fy0 - (smp * 22) / 32768;
            if (i > 0) {
                draw_line(fb, prev_x, prev_y + 1, px, py + 1, COL_CARMINIO);
                draw_line(fb, prev_x, prev_y, px, py, COL_CORALLO);
                put_px(fb, px, py, COL_CREMA);
            }
            prev_x = px; prev_y = py;
        }

        snprintf(line, sizeof(line), "%-9s WRP:%s", wt_get_name(wt_id), warp_get_name(p->osc1_warp));
        draw_text(fb, vx + 2, vy + vh - 10, line, COL_CREMA);
        break;
    }

    case MODE_ENV: {
        bool is_e2 = (pg == 1);
        uint8_t a = is_e2 ? p->env2_a : p->env1_a;
        uint8_t d = is_e2 ? p->env2_d : p->env1_d;
        uint8_t sus = is_e2 ? p->env2_s : p->env1_s;
        uint8_t r = is_e2 ? p->env2_r : p->env1_r;

        snprintf(line, sizeof(line), "%s (%s)", is_e2 ? "ENV2 MOD" : "ENV1 AMP",
                 is_e2 ? env2_dest_get_name(p->env2_dest) : "VCA");
        draw_text(fb, vx + 2, vy + 2, line, COL_AMBRA);

        int bx0 = vx + 10, by0 = vy + vh - 12;
        int gw = vw - 20, gh = 58;
        draw_line(fb, bx0, by0, bx0 + gw, by0, COL_ANTRACITE);

        int ax = bx0 + 8 + (a * (gw / 4 - 4)) / 127;
        int dx = ax + 8 + (d * (gw / 4 - 4)) / 127;
        int sy = by0 - (sus * gh) / 127;
        int sx = dx + gw / 5;
        int rx = sx + 8 + (r * (gw / 4 - 4)) / 127;
        if (rx > bx0 + gw) rx = bx0 + gw;

        uint16_t ec = is_e2 ? COL_CORALLO : COL_ACQUAMARINA;
        draw_line(fb, bx0, by0, ax, by0 - gh, ec);
        draw_line(fb, ax, by0 - gh, dx, sy, ec);
        draw_line(fb, dx, sy, sx, sy, ec);
        draw_line(fb, sx, sy, rx, by0, ec);
        fill_round_rect(fb, ax - 2, by0 - gh - 2, 5, 5, 1, COL_CREMA);
        fill_round_rect(fb, dx - 2, sy - 2, 5, 5, 1, COL_CREMA);
        fill_round_rect(fb, sx - 2, sy - 2, 5, 5, 1, COL_CREMA);
        break;
    }

    case MODE_LFO: {
        snprintf(line, sizeof(line), "LFO1: %s -> %s",
                 lfo_shape_get_name(p->lfo_shape), lfo_dest_get_name(p->lfo_dest));
        draw_text(fb, vx + 2, vy + 2, line, COL_AMBRA);

        int midy = vy + 48;
        draw_line(fb, vx + 6, midy, vx + vw - 6, midy, COL_ANTRACITE);
        int prev_x = vx + 6, prev_y = midy;
        for (int i = 0; i <= 46; i++) {
            int32_t v = 0;
            uint8_t idx = (uint8_t)((i * 127) / 46);
            switch (p->lfo_shape) {
            case LFO_SIN: v = g_sin_lut[idx]; break;
            case LFO_TRI: v = (i < 12) ? (i * 2730) : (i < 35) ? (32767 - (i - 12) * 2730) : (-32767 + (i - 35) * 2730); break;
            case LFO_SAW: v = -32767 + i * 1424; break;
            case LFO_SQR: v = (i < 23) ? 30000 : -30000; break;
            default:      v = ((i / 6) % 2 ? 22000 : -18000); break;
            }
            int px = vx + 6 + (i * (vw - 12)) / 46;
            int py = midy - (v * 25) / 32768;
            if (i > 0) draw_line(fb, prev_x, prev_y, px, py, COL_ACQUAMARINA);
            prev_x = px; prev_y = py;
        }
        int cur_x = vx + 6 + ((int)(s->lfo_phase >> 25) * (vw - 12)) / 127;
        draw_line(fb, cur_x, vy + 15, cur_x, vy + vh - 14, COL_CORALLO);
        snprintf(line, sizeof(line), "RATE:%d  DEPTH:%d", p->lfo_rate, p->lfo_depth);
        draw_text(fb, vx + 2, vy + vh - 10, line, COL_CREMA);
        break;
    }

    case MODE_FX: {
        snprintf(line, sizeof(line), "FX CHAIN (%d/2)", pg + 1);
        draw_text(fb, vx + 2, vy + 2, line, COL_AMBRA);

        const char *fxn[4] = {"DIST", "CRSH", "CHOR", "DLAY"};
        uint8_t fxv[4] = {p->fx_dist_drive, p->fx_dist_crush, p->fx_chorus_mix, p->fx_delay_mix};
        for (int i = 0; i < 4; i++) {
            int bx = vx + 4 + i * 42;
            int by = vy + 18;
            bool on = fxv[i] > 0;
            fill_round_rect(fb, bx, by, 39, 58, 4, on ? COL_ARDESIA : COL_NERO);
            draw_round_rect(fb, bx, by, 39, 58, 4, on ? COL_OTTANIO : COL_ANTRACITE);
            draw_text_centered(fb, bx, by + 3, 39, 10, fxn[i], COL_CREMA);
            int bh = (fxv[i] * 30) / 127;
            if (bh > 0) fill_round_rect(fb, bx + 12, by + 48 - bh, 15, bh, 2, on ? COL_CORALLO : COL_ANTRACITE);
            snprintf(line, sizeof(line), "%d", fxv[i]);
            draw_text_centered(fb, bx, by + 49, 39, 8, line, COL_ACQUAMARINA);
        }
        break;
    }

    case MODE_SEL: {
        static const char *ROOTS[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
        draw_text(fb, vx + 2, vy + 4, "SCALE & HARMONY", COL_AMBRA);
        snprintf(line, sizeof(line), "SCALE:%-8s ROOT:%s", scale_get_name(p->scale_type), ROOTS[p->scale_root % 12]);
        draw_text(fb, vx + 2, vy + 23, line, COL_ACQUAMARINA);
        snprintf(line, sizeof(line), "CHORD:%-8s MODE:%s", chord_get_name(p->chord_mode), p->poly_mode ? "MONO" : "POLY");
        draw_text(fb, vx + 2, vy + 39, line, COL_CREMA);
        draw_text(fb, vx + 2, vy + 60, "POLY + CHORD + HOLD FOR", COL_OTTANIO);
        draw_text(fb, vx + 2, vy + 72, "1-STYLUS HARMONY!", COL_OTTANIO);
        break;
    }

    case MODE_ARP: {
        snprintf(line, sizeof(line), "MULTI-NOTE ARP (%d/2)", pg + 1);
        draw_text(fb, vx + 2, vy + 2, line, COL_AMBRA);
        snprintf(line, sizeof(line), "ARP:%s MODE:%-4s DIV:%s",
                 p->arp_on ? "ON " : "OFF", arp_mode_get_name(p->arp_mode), arp_div_get_name(p->arp_div));
        draw_text(fb, vx + 2, vy + 15, line, p->arp_on ? COL_CORALLO : COL_ANTRACITE);
        snprintf(line, sizeof(line), "CHD:%-5s OCT:%d POOL:%d",
                 chord_get_name(p->chord_mode), p->arp_oct, s->arp_note_count);
        draw_text(fb, vx + 2, vy + 27, line, COL_CREMA);

        if (s->arp_note_count > 0) {
            char pool_str[32];
            int pos = 0;
            int shown = s->arp_note_count > 6 ? 6 : s->arp_note_count;
            for (int n = 0; n < shown; n++) {
                char nb[4];
                note_get_name(s->arp_notes[n], nb);
                pos += snprintf(pool_str + pos, sizeof(pool_str) - (size_t)pos, "%s%s", nb, (n + 1 < shown) ? " " : "");
                if (pos >= (int)sizeof(pool_str) - 5) break;
            }
            draw_text(fb, vx + 2, vy + 40, pool_str, COL_ACQUAMARINA);
        } else {
            draw_text(fb, vx + 2, vy + 40, "PRESS KEY OR HOLD TO LATCH", COL_OTTANIO);
        }

        int pill_cnt = s->arp_note_count > 0 ? (s->arp_note_count > 8 ? 8 : s->arp_note_count) : 6;
        int cur_idx = (s->arp_note_count > 0) ? (int)(s->arp_pos % pill_cnt) : -1;
        for (int i = 0; i < pill_cnt; i++) {
            int bx = vx + 4 + i * 21;
            int step_h = (p->arp_mode == ARP_DOWN) ? (pill_cnt - 1 - i) : i;
            int by = vy + 78 - (step_h % 5) * 5;
            bool cur = (p->arp_on && s->arp_note_count > 0 && cur_idx == i);
            fill_round_rect(fb, bx, by, 18, 10, 3, cur ? COL_CORALLO : COL_ARDESIA);
            draw_round_rect(fb, bx, by, 18, 10, 3, cur ? COL_CREMA : COL_PETROLIO);
        }
        break;
    }

    case MODE_SEQ: {
        char nb[4];
        uint8_t slen = s->bank.seq_len;
        if (slen < 1 || slen > ECTO_SEQ_STEPS) slen = 16;
        uint8_t es = s->seq_edit_step % ECTO_SEQ_STEPS;
        uint8_t page = ui->seq_deck_mode ? (uint8_t)(ui->seq_page & 3u)
                                         : (uint8_t)((es / SEQ_PADS_PER_PAGE) & 3u);
        snprintf(line, sizeof(line), "64-STEP P%d/4 B:%d L:%d", page + 1, s->bank.bpm, slen);
        draw_text(fb, vx + 2, vy + 2, line, COL_AMBRA);

        uint8_t play_st = (uint8_t)((s->seq_cur_step + slen - 1u) % slen);
        int base = (int)page * SEQ_PADS_PER_PAGE;
        for (int i = 0; i < 16; i++) {
            int si = base + i;
            int col = i % 8;
            int row = i / 8;
            int bx = vx + 1 + col * 22;
            int by = vy + 15 + row * 32;
            const SeqStep *st = &s->bank.seq[si];
            bool is_play = s->seq_playing && ((int)play_st == si);
            bool is_edit = ((int)es == si);
            bool in_len  = (si < (int)slen);
            bool sustained = is_step_sustained(&s->bank, si);

            uint16_t bg = !in_len ? COL_NERO
                        : is_play ? COL_CREMA
                        : st->active ? COL_CORALLO
                        : sustained ? COL_PETROLIO
                        : COL_ARDESIA;
            uint16_t br = is_edit ? COL_AMBRA : st->active ? COL_NERO : COL_ANTRACITE;
            fill_round_rect(fb, bx, by, 20, 28, 3, bg);
            draw_round_rect(fb, bx, by, 20, 28, 3, br);
            note_get_name(st->note, nb);
            draw_text_centered(fb, bx, by + 3, 20, 10,
                               st->active ? nb : (sustained && in_len) ? "===" : "---",
                               is_play ? COL_NERO : st->active ? COL_CREMA : sustained ? COL_ACQUAMARINA : COL_ANTRACITE);
            if ((st->active && st->len > 1) || (sustained && in_len)) {
                fill_rect(fb, bx + 2, by + 24, 16, 2, COL_ACQUAMARINA);
            }
            if (st->accent && st->active && !is_play) {
                fill_round_rect(fb, bx + 7, by + 18, 6, 4, 1, COL_AMBRA);
            }
        }

        note_get_name(s->bank.seq[es].note, nb);
        uint8_t elen = s->bank.seq[es].len < 1u ? 1u : s->bank.seq[es].len;
        snprintf(line, sizeof(line), "S%02d:%s L%02d %s",
                 es + 1, nb, elen,
                 ui->seq_deck_mode ? "[A:ADD Y:DEL]" : s->seq_rec_arm ? "[REC KEY]" : "[SEQ64]");
        draw_text(fb, vx + 2, vy + vh - 10, line, s->seq_rec_arm ? COL_CORALLO : COL_CREMA);
        break;
    }

    case MODE_GLO: {
        draw_text(fb, vx + 2, vy + 4, "ECTO DS XL ENGINE", COL_AMBRA);
        draw_text(fb, vx + 2, vy + 20, "22050HZ 4-VOICE ITCM/DTCM", COL_ACQUAMARINA);
        snprintf(line, sizeof(line), "MODE:%s  BPM:%d", p->poly_mode ? "MONO" : "POLY", s->bank.bpm);
        draw_text(fb, vx + 2, vy + 36, line, COL_CREMA);
        snprintf(line, sizeof(line), "GLIDE:%d  DET2:%+d", p->glide, p->osc2_detune);
        draw_text(fb, vx + 2, vy + 50, line, COL_CREMA);
        draw_text(fb, vx + 2, vy + 68, "D-PAD:LEFT YXAB:RIGHT", COL_OTTANIO);
        draw_text(fb, vx + 2, vy + 80, "L/R:TURN SEL+STR:EXIT", COL_OTTANIO);
        break;
    }

    case MODE_SAVE: {
        draw_text(fb, vx + 2, vy + 4, "PRESET BANK (96)", COL_AMBRA);
        snprintf(line, sizeof(line), "SLOT: P%02d (%s)",
                 (s->bank.current_preset % ECTO_NUM_PRESETS) + 1, cat_get_name(s->bank.active_category));
        draw_text(fb, vx + 2, vy + 22, line, COL_ACQUAMARINA);
        snprintf(line, sizeof(line), "NAME: %s", p->name);
        draw_text(fb, vx + 2, vy + 36, line, COL_CREMA);
        draw_text(fb, vx + 2, vy + 54, "SD:/ECTO_DS/BANK.BIN", COL_OTTANIO);
        draw_text(fb, vx + 2, vy + 70, "[X]+R:SAVE SD [A]+R:COPY", COL_CREMA);
        draw_text(fb, vx + 2, vy + 82, "[B]+R:FACTORY RESET", COL_CORALLO);
        break;
    }

    default:
        break;
    }

    if (ui->save_toast_frames > 0) {
        fill_round_rect(fb, vx + 12, vy + 35, vw - 24, 22, 4, COL_CORALLO);
        draw_round_rect(fb, vx + 12, vy + 35, vw - 24, 22, 4, COL_CREMA);
        draw_text_centered(fb, vx + 12, vy + 35, vw - 24, 22, ui->status_msg, COL_CREMA);
    }
}

static inline uint16_t scale_bgr555(uint16_t c, uint8_t fade_0_31) {
    if (fade_0_31 >= 31u) return c;
    uint32_t r = ((c & 0x1Fu) * fade_0_31) >> 5;
    uint32_t g = (((c >> 5) & 0x1Fu) * fade_0_31) >> 5;
    uint32_t b = (((c >> 10) & 0x1Fu) * fade_0_31) >> 5;
    return (uint16_t)(0x8000u | (b << 10) | (g << 5) | r);
}

void render_studio_splash(uint16_t *fb_top, uint16_t *fb_bot, uint8_t fade_0_31, uint8_t progress_0_100) {
    uint16_t bg = scale_bgr555(bgr555(12, 16, 20), fade_0_31);
    fill_rect(fb_top, 0, 0, SCREEN_W, SCREEN_H, bg);

    uint16_t scaled_pal[32];
    for (int i = 0; i < 32; i++) {
        scaled_pal[i] = scale_bgr555(LEVELBEAT_PAL[i], fade_0_31);
    }

    /* Top Screen: Centered 120x120 Level Beat circular emblem */
    const int lx = (SCREEN_W - LEVELBEAT_LOGO_W) / 2;
    const int ly = 16;
    for (int row = 0; row < LEVELBEAT_LOGO_H; row++) {
        uint16_t *dst = &fb_top[(ly + row) * SCREEN_W + lx];
        const uint8_t *src = &LEVELBEAT_PIXELS[row * LEVELBEAT_LOGO_W];
        for (int col = 0; col < LEVELBEAT_LOGO_W; col++) {
            dst[col] = scaled_pal[src[col] & 31u];
        }
    }

    uint16_t tl = scale_bgr555(COL_OTTANIO, fade_0_31);
    uint16_t cr = scale_bgr555(COL_CORALLO, fade_0_31);
    uint16_t crm = scale_bgr555(COL_CREMA, fade_0_31);

    fill_round_rect(fb_top, 58, 145, 140, 2, 1, tl);
    draw_text_centered(fb_top, 0, 152, SCREEN_W, 12, "LEVEL BEAT PRESENTS", crm);
    draw_text_centered(fb_top, 0, 167, SCREEN_W, 10, "CHIPTUNE & AUDIO LAB", tl);

    /* Bottom Screen: Option 3 Clay ECTO DS Artwork (256x192, 128-color BGR555) */
    uint16_t bot_pal[128];
    for (int i = 0; i < 128; i++) {
        bot_pal[i] = scale_bgr555(ECTO_SPLASH_PAL[i], fade_0_31);
    }
    for (int i = 0; i < ECTO_SPLASH_W * ECTO_SPLASH_H; i++) {
        fb_bot[i] = bot_pal[ECTO_SPLASH_PIXELS[i] & 127u];
    }

    if (progress_0_100 < 100) {
        fill_round_rect(fb_bot, 56, 179, 144, 8, 2, bg);
        draw_round_rect(fb_bot, 56, 179, 144, 8, 2, tl);
        int pw = (progress_0_100 * 140) / 100;
        if (pw > 0) fill_round_rect(fb_bot, 58, 181, pw, 4, 1, cr);
    }
}

void render_top_chrome(uint16_t *fb, const UiState *ui, const SynthEngine *s) {
    /* Retro Synth Mustard Yellow Chassis */
    fill_rect(fb, 0, 0, SCREEN_W, SCREEN_H, COL_GIALLO);

    uint8_t act_cat = s->bank.active_category % CAT_COUNT;

    /* 1. Top 6-Category Rounded Ribbon (LEAD / BASS / PAD / PLUCK / PIANO / SEQ) */
    for (int c = 0; c < CAT_COUNT; c++) {
        int cx = 4 + c * 42;
        bool sel = (c == act_cat);
        draw_ocra_round_button(fb, cx, 4, 38, 17, 3, cat_get_name((uint8_t)c),
                             false, sel, false, sel, sel ? COL_CREMA : 0);
    }

    /* 2. Wider Left 4-Knob Column (x = 4..61, w = 58, rounded r = 4) */
    for (int i = 0; i < 4; i++) {
        KnobSlotInfo info;
        ui_get_left_knob_info(ui, s, i, &info);
        int ky = 24 + i * 30;
        bool act = (ui->active_knob == (KnobId)(KNOB_L_UP + i));
        fill_round_rect(fb, 5, ky + 2, 57, 27, 4, COL_OCRA);
        fill_round_rect(fb, 4, ky, 58, 28, 4, COL_ARDESIA);
        draw_round_rect(fb, 4, ky, 58, 28, 4, act ? COL_CORALLO : COL_NERO);
        if (act) draw_round_rect(fb, 5, ky + 1, 56, 26, 3, COL_CORALLO);

        draw_text(fb, 8, ky + 3, info.label, act ? COL_SALMONE : COL_ACQUAMARINA);
        draw_text(fb, 8, ky + 12, info.val_str, act ? COL_AMBRA : COL_CREMA);
        int bw = (info.norm_0_127 * 48) / 127;
        fill_round_rect(fb, 9, ky + 22, 48, 3, 1, COL_NERO);
        if (bw > 0) fill_round_rect(fb, 9, ky + 22, bw, 3, 1, act ? COL_CORALLO : COL_OTTANIO);
    }

    /* 3. Rounded Teal LCD Bezel (x = 65..251, y = 24..143) */
    fill_round_rect(fb, 65, 24, 187, 120, 5, COL_OTTANIO);
    draw_round_rect(fb, 65, 24, 187, 120, 5, COL_NERO);

    /* 4. Bottom 4-Knob Bar (Y, X, A, B) - rounded Retro cards */
    static const char *FACE_BADGE[4] = { "Y", "X", "A", "B" };
    for (int i = 0; i < 4; i++) {
        KnobSlotInfo info;
        ui_get_right_knob_info(ui, s, i, &info);
        int kx = 4 + i * 63;
        int kw = 59;
        int ky = 147;
        int kh = 41;
        bool act = (ui->active_knob == (KnobId)(KNOB_R_Y + i));
        fill_round_rect(fb, kx + 1, ky + 2, kw - 1, kh - 1, 4, COL_OCRA);
        fill_round_rect(fb, kx, ky, kw, kh - 1, 4, COL_ARDESIA);
        draw_round_rect(fb, kx, ky, kw, kh - 1, 4, act ? COL_CORALLO : COL_NERO);
        if (act) draw_round_rect(fb, kx + 1, ky + 1, kw - 2, kh - 3, 3, COL_CORALLO);

        fill_round_rect(fb, kx + 4, ky + 3, 10, 10, 2, act ? COL_CORALLO : COL_OTTANIO);
        draw_text(fb, kx + 6, ky + 5, FACE_BADGE[i], act ? COL_CREMA : COL_NERO);

        draw_text(fb, kx + 16, ky + 5, info.label, act ? COL_CREMA : COL_ACQUAMARINA);
        draw_text(fb, kx + 4, ky + 18, info.val_str, act ? COL_AMBRA : COL_CREMA);

        int bw = (info.norm_0_127 * (kw - 10)) / 127;
        fill_round_rect(fb, kx + 5, ky + 32, kw - 10, 4, 1, COL_NERO);
        if (bw > 0) fill_round_rect(fb, kx + 5, ky + 32, bw, 4, 1, act ? COL_CORALLO : COL_OTTANIO);
    }
}

void render_top_screen(uint16_t *fb, const UiState *ui, const SynthEngine *s) {
    render_top_chrome(fb, ui, s);
    render_top_lcd(fb, ui, s);
}

static void render_turchese_deck(uint16_t *fb, const UiState *ui, const SynthEngine *s) {
    static const char *ROOTS[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    const SynthPatch *p = &s->bank.live_patch;

    /* Retro Synth Mustard Yellow Chassis */
    fill_rect(fb, 0, 0, SCREEN_W, SCREEN_H, COL_GIALLO);
    fill_rect(fb, 4, 20, SCREEN_W - 8, 1, COL_OCRA);

    /* 1. Compact Control Ribbon (OCT- / OCT+ / HOLD / SCALE / KEYS) */
    for (int i = 0; i < TURCHESE_BTN_COUNT; i++) {
        const UiRectBtn *b = ui_get_turchese_bar_rect(i);
        bool pressed = (ui->active_btn == i);
        if (i == TURCHESE_BTN_OCT_MINUS) {
            bool on = (ui->octave < 0);
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, b->label, pressed, on, false, on, 0);
        } else if (i == TURCHESE_BTN_OCT_PLUS) {
            bool on = (ui->octave > 0);
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, b->label, pressed, on, false, on, 0);
        } else if (i == TURCHESE_BTN_HOLD) {
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, s->hold_active ? "HLD*" : "HOLD",
                                 pressed, s->hold_active, !s->hold_active, s->hold_active,
                                 s->hold_active ? COL_CREMA : 0);
        } else if (i == TURCHESE_BTN_SCALE) {
            char sbuf[16];
            snprintf(sbuf, sizeof(sbuf), "%s %-7s", ROOTS[p->scale_root % 12], scale_get_name(p->scale_type));
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, sbuf, pressed, false, true, false, COL_OTTANIO);
        } else {
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, b->label, pressed, false, false, false, 0);
        }
    }

    /* 2. 8x6 Rounded Isomorphic Pads (48 Notes!) */
    bool check_arp_hl = ((s->seq_playing || p->arp_on) && s->seq_gate_open);
    int active_midi = -1;
    if (ui->active_key >= 0 && ui->active_key < TURCHESE_NUM_PADS) {
        TurchesePadGeom ag;
        ui_get_turchese_pad_geom(ui, s, ui->active_key, &ag);
        active_midi = (int)ag.midi_note;
    }

    for (int i = 0; i < TURCHESE_NUM_PADS; i++) {
        TurchesePadGeom g;
        ui_get_turchese_pad_geom(ui, s, i, &g);

        bool pressed = (ui->active_key == i) || (active_midi >= 0 && (int)g.midi_note == active_midi);
        bool seq_on  = (check_arp_hl && g.midi_note == s->last_seq_note);
        bool latched = false;
        if (s->hold_active && p->arp_on) {
            for (int l = 0; l < (int)s->arp_latch_count; l++) {
                if (s->arp_latch_notes[l] == g.midi_note) { latched = true; break; }
            }
        }

        uint16_t face, hi, skirt, fg, border;
        if (pressed) {
            face = COL_CORALLO; hi = COL_SALMONE; skirt = COL_CARMINIO; fg = COL_CREMA; border = COL_CREMA;
        } else if (seq_on) {
            face = COL_ACQUAMARINA; hi = COL_CREMA; skirt = COL_OTTANIO; fg = COL_NERO; border = COL_CREMA;
        } else if (latched) {
            face = COL_AMBRA; hi = COL_CREMA; skirt = COL_OCRA; fg = COL_NERO; border = COL_NERO;
        } else if (g.is_root) {
            face = COL_OTTANIO; hi = COL_ACQUAMARINA; skirt = COL_PETROLIO; fg = COL_CREMA; border = COL_NERO;
        } else if (g.is_in_scale) {
            face = COL_CREMA; hi = COL_CREMA; skirt = COL_PERLA; fg = COL_NERO; border = COL_NERO;
        } else {
            face = COL_ARDESIA; hi = COL_PIOMBO; skirt = COL_NERO; fg = COL_ACQUAMARINA; border = COL_NERO;
        }

        int dy = (ui->active_key == i) ? 1 : 0;
        fill_round_rect(fb, g.x + 1, g.y + 1, g.w, g.h, 3, COL_OCRA);
        fill_round_rect(fb, g.x, g.y + dy, g.w, g.h - 1, 3, face);
        fill_rect(fb, g.x + 3, g.y + 1 + dy, g.w - 6, 1, hi);
        fill_rect(fb, g.x + 3, g.y + g.h - 3 + dy, g.w - 6, 2, skirt);
        draw_round_rect(fb, g.x, g.y + dy, g.w, g.h - 1, 3, border);

        if (g.is_root && !latched && !seq_on) {
            fill_rect(fb, g.x + g.w - 5, g.y + 3 + dy, 2, 2, COL_AMBRA);
        }

        char nb[4];
        note_get_name(g.midi_note, nb);
        draw_text_centered(fb, g.x, g.y + dy - 1, g.w, g.h - 2, nb, fg);
    }
}

static void render_seq_deck(uint16_t *fb, const UiState *ui, const SynthEngine *s) {
    uint8_t slen = s->bank.seq_len;
    if (slen < 1 || slen > ECTO_SEQ_STEPS) slen = 16;
    uint8_t es = s->seq_edit_step % ECTO_SEQ_STEPS;
    uint8_t page = ui->seq_page & 3u;
    uint8_t play_st = (uint8_t)((s->seq_cur_step + slen - 1u) % slen);
    const SeqStep *est = &s->bank.seq[es];
    uint8_t elen = est->len < 1u ? 1u : (est->len > ECTO_SEQ_STEPS ? ECTO_SEQ_STEPS : est->len);

    /* Retro Synth Mustard Yellow Chassis */
    fill_rect(fb, 0, 0, SCREEN_W, SCREEN_H, COL_GIALLO);
    fill_rect(fb, 4, 22, SCREEN_W - 8, 1, COL_OCRA);

    /* 1. Top Control Bar (PLAY / REC / LEN / DUR / CHD / KEYS) */
    for (int i = 0; i < SEQ_BTN_COUNT; i++) {
        const UiRectBtn *b = ui_get_seq_bar_rect(i);
        bool pressed = (ui->active_btn == i);
        char lbl[12];
        if (i == SEQ_BTN_PLAY) {
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, s->seq_playing ? "STOP" : "PLAY",
                                 pressed, s->seq_playing, false, s->seq_playing,
                                 s->seq_playing ? COL_CREMA : 0);
        } else if (i == SEQ_BTN_REC) {
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, "REC",
                                 pressed, s->seq_rec_arm, true, s->seq_rec_arm,
                                 s->seq_rec_arm ? COL_AMBRA : COL_CORALLO);
        } else if (i == SEQ_BTN_LEN) {
            snprintf(lbl, sizeof(lbl), "L:%d", slen);
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, lbl, pressed, false, true, false, COL_ACQUAMARINA);
        } else if (i == SEQ_BTN_DUR) {
            snprintf(lbl, sizeof(lbl), "D:%dS", elen);
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, lbl, pressed, false, true, false,
                                 elen > 1 ? COL_AMBRA : COL_ACQUAMARINA);
        } else if (i == SEQ_BTN_CHORD) {
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, "CHD",
                                 pressed, est->chord != 0, est->chord == 0, est->chord != 0,
                                 est->chord ? COL_AMBRA : 0);
        } else {
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, b->label, pressed, false, false, false, 0);
        }
    }

    /* 2. 4 Page Tabs (01-16 | 17-32 | 33-48 | 49-64) */
    for (int p = 0; p < SEQ_PAGE_COUNT; p++) {
        const UiRectBtn *b = ui_get_seq_page_rect(p);
        bool sel = ((int)page == p);
        bool has_play = s->seq_playing && ((int)(play_st / SEQ_PADS_PER_PAGE) == p);
        uint16_t pip = has_play ? (sel ? COL_CREMA : COL_ACQUAMARINA) : 0;
        draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 3, b->label, false, sel, !sel, sel, pip);
    }

    /* 3. 4x4 Rounded Drum-Machine Step Pads */
    int base = (int)page * SEQ_PADS_PER_PAGE;
    for (int i = 0; i < SEQ_PADS_PER_PAGE; i++) {
        int step_idx = base + i;
        int16_t px, py, pw, ph;
        ui_get_seq_pad_rect(i, &px, &py, &pw, &ph);
        const SeqStep *st = &s->bank.seq[step_idx];
        bool in_len    = (step_idx < (int)slen);
        bool is_play   = s->seq_playing && ((int)play_st == step_idx);
        bool is_edit   = ((int)es == step_idx);
        bool sustained = is_step_sustained(&s->bank, step_idx);
        uint8_t sl     = st->len < 1u ? 1u : st->len;

        uint16_t face, hi, skirt, fg, border;
        if (!in_len) {
            face = COL_NERO; hi = COL_NERO; skirt = COL_NERO; fg = COL_ANTRACITE; border = COL_ARDESIA;
        } else if (is_play) {
            face = COL_CREMA; hi = COL_CREMA; skirt = COL_PERLA; fg = COL_NERO; border = COL_CORALLO;
        } else if (st->active) {
            face = COL_CORALLO; hi = COL_SALMONE; skirt = COL_CARMINIO; fg = COL_CREMA; border = COL_NERO;
        } else if (sustained) {
            face = COL_PETROLIO; hi = COL_OTTANIO; skirt = COL_NERO; fg = COL_ACQUAMARINA; border = COL_NERO;
        } else {
            face = COL_ARDESIA; hi = COL_PIOMBO; skirt = COL_NERO; fg = COL_ACQUAMARINA; border = COL_NERO;
        }

        fill_round_rect(fb, px + 1, py + 1, pw, ph, 3, COL_OCRA);
        fill_round_rect(fb, px, py, pw, ph - 1, 3, face);
        fill_rect(fb, px + 3, py + 1, pw - 6, 1, hi);
        fill_rect(fb, px + 3, py + ph - 3, pw - 6, 2, skirt);
        draw_round_rect(fb, px, py, pw, ph - 1, 3, border);
        if (is_edit) {
            draw_round_rect(fb, px, py, pw, ph - 1, 3, COL_AMBRA);
            draw_round_rect(fb, px + 1, py + 1, pw - 2, ph - 3, 2, COL_AMBRA);
        }

        char snum[8], nb[4];
        snprintf(snum, sizeof(snum), "%02d", step_idx + 1);
        draw_text(fb, px + 4, py + 3, snum, is_play ? COL_NERO : COL_AMBRA);

        if (st->active && sl > 1) {
            char lbuf[6];
            snprintf(lbuf, sizeof(lbuf), "x%d", sl);
            draw_text(fb, px + pw - (sl >= 10 ? 21 : 15), py + 3, lbuf, is_play ? COL_NERO : COL_CREMA);
        }
        if (st->accent && st->active && !is_play) {
            fill_round_rect(fb, px + pw - 7, py + 11, 4, 4, 1, COL_AMBRA);
        }

        note_get_name(st->note, nb);
        draw_text_centered(fb, px, py + 11, pw, 12,
                           st->active ? nb : (sustained && in_len) ? "===" : "---", fg);

        if ((st->active && sl > 1) || (sustained && in_len)) {
            fill_rect(fb, px + 4, py + ph - 5, pw - 8, 2, is_play ? COL_OTTANIO : COL_ACQUAMARINA);
        }
    }

    /* 4. Bottom Status + Legend Bar (y = 168..188) */
    fill_round_rect(fb, 4, 168, 248, 21, 3, COL_NERO);
    draw_round_rect(fb, 4, 168, 248, 21, 3, COL_PETROLIO);
    char enb[4], status1[42];
    note_get_name(est->note, enb);
    snprintf(status1, sizeof(status1), "S%02d:%-3s LEN:%02d %s %s  BPM:%d",
             es + 1, est->active ? enb : "---", elen,
             est->accent ? "ACC" : "---", est->chord ? "CHD" : "1NT", s->bank.bpm);
    draw_text(fb, 9, 170, status1, COL_AMBRA);
    draw_text(fb, 9, 179, "A:ADD Y:DEL X:LEN B:ACC LR:NT", COL_ACQUAMARINA);
}

void render_bottom_screen(uint16_t *fb, const UiState *ui, const SynthEngine *s) {
    if (ui->seq_deck_mode) {
        render_seq_deck(fb, ui, s);
        return;
    }
    if (ui->turchese_grid_mode) {
        render_turchese_deck(fb, ui, s);
        return;
    }

    /* Retro Synth Mustard Yellow Deck */
    fill_rect(fb, 0, 0, SCREEN_W, SCREEN_H, COL_GIALLO);
    fill_rect(fb, 4, 64, SCREEN_W - 8, 2, COL_OCRA);
    fill_rect(fb, 0, 94, SCREEN_W, 2, COL_NERO);

    /* 1. 12 Function Buttons + OCT- / HOLD / SEQ64 / OCT+ with rounded corners (r = 4) */
    for (int i = 0; i < UI_BTN_COUNT; i++) {
        const UiRectBtn *b = ui_get_button_rect(i);
        bool pressed = (ui->active_btn == i);
        bool is_active_mode =
            (i == BTN_FX   && ui->mode == MODE_FX)   ||
            (i == BTN_SEL  && ui->mode == MODE_SEL)  ||
            (i == BTN_ENV  && ui->mode == MODE_ENV)  ||
            (i == BTN_LFO  && ui->mode == MODE_LFO)  ||
            (i == BTN_EDIT && ui->mode == MODE_EDIT) ||
            (i == BTN_GLO  && ui->mode == MODE_GLO)  ||
            (i == BTN_HOME && ui->mode == MODE_HOME) ||
            (i == BTN_SAVE && ui->mode == MODE_SAVE) ||
            (i == BTN_ARP  && ui->mode == MODE_ARP)  ||
            (i == BTN_SEQ  && ui->mode == MODE_SEQ);

        bool is_coral = is_active_mode;
        bool is_dark  = (i == BTN_SAVE || i == BTN_GLO);
        uint16_t pip  = 0;

        if (i == BTN_PLAY && s->seq_playing) {
            is_coral = true; is_dark = false; pip = COL_CREMA;
        } else if (i == BTN_REC && s->seq_rec_arm) {
            is_coral = true; is_dark = false; pip = COL_AMBRA;
        } else if (i == BTN_HOLD && s->hold_active) {
            is_coral = true; is_dark = false; pip = COL_CREMA;
        } else if (i == BTN_ARP && s->bank.live_patch.arp_on) {
            pip = is_active_mode ? COL_CREMA : COL_AMBRA;
        } else if (is_active_mode) {
            pip = COL_CREMA;
        } else if (i == BTN_REC) {
            pip = COL_CORALLO;
        }

        if (i == BTN_HOLD) {
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 4, s->hold_active ? "HLD*" : "HOLD",
                                 pressed, is_coral, true, s->hold_active, pip);
        } else if (i == BTN_SEQ_DECK) {
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 4, b->label, pressed,
                                 s->seq_playing, true, s->seq_playing,
                                 s->seq_playing ? COL_AMBRA : COL_ACQUAMARINA);
        } else if (i == BTN_OCT_MINUS || i == BTN_OCT_PLUS) {
            bool oct_on = (i == BTN_OCT_MINUS && ui->octave < 0) || (i == BTN_OCT_PLUS && ui->octave > 0);
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 4, b->label, pressed, oct_on, false, oct_on, 0);
            int dy = pressed ? 1 : 0;
            if (i == BTN_OCT_MINUS) {
                for (int o = 0; o < 3; o++) {
                    bool dot = (ui->octave <= -(3 - o));
                    fill_round_rect(fb, b->x + 15 + o * 10, b->y + 19 + dy, 6, 3, 1, dot ? COL_CREMA : COL_NERO);
                }
            } else {
                for (int o = 0; o < 3; o++) {
                    bool dot = (ui->octave >= (o + 1));
                    fill_round_rect(fb, b->x + 15 + o * 10, b->y + 19 + dy, 6, 3, 1, dot ? COL_CREMA : COL_NERO);
                }
            }
        } else {
            draw_ocra_round_button(fb, b->x, b->y, b->w, b->h, 4, b->label, pressed, is_coral, is_dark, is_active_mode, pip);
        }
    }

    /* 2. 27-Key Piano (y = 96..191): 16 white keys + 11 black keys with soft rounded key tips */
    int base_midi = 48 + ((int)ui->octave * 12);
    int seq_hl_key = -1;
    if ((s->seq_playing || s->bank.live_patch.arp_on) && s->seq_gate_open) {
        int diff = (int)s->last_seq_note - base_midi;
        if (diff >= 0 && diff < 27) seq_hl_key = diff;
    }

    for (int k = 0; k < 27; k++) {
        PianoKeyGeom g;
        ui_get_piano_key_geom(k, &g);
        if (g.is_black) continue;

        bool active = (ui->active_key == k);
        bool seq_on = (seq_hl_key == k);
        bool latched = false;
        if (s->hold_active && s->bank.live_patch.arp_on) {
            int km = base_midi + k;
            for (int l = 0; l < (int)s->arp_latch_count; l++) {
                if ((int)s->arp_latch_notes[l] == km) { latched = true; break; }
            }
        }
        uint16_t fill = active ? COL_CORALLO : seq_on ? COL_ACQUAMARINA : latched ? COL_AMBRA : COL_CREMA;
        fill_rect(fb, g.x, g.y, g.w, g.h - 2, fill);
        fill_rect(fb, g.x + 1, g.y + g.h - 2, g.w - 2, 2, active ? COL_CARMINIO : seq_on ? COL_OTTANIO : COL_PERLA);
        fill_rect(fb, g.x, g.y + g.h - 5, g.w, 3, active ? COL_CARMINIO : seq_on ? COL_OTTANIO : COL_PERLA);
        draw_line(fb, g.x + g.w - 1, g.y, g.x + g.w - 1, g.y + g.h - 2, COL_NERO);
        draw_line(fb, g.x, g.y, g.x + g.w - 1, g.y, COL_NERO);
        /* Soft rounded bottom corners on key */
        put_px(fb, g.x, g.y + g.h - 1, COL_NERO);
        put_px(fb, g.x + g.w - 1, g.y + g.h - 1, COL_NERO);

        if (k == 0 || k == 12 || k == 24) {
            char clbl[8];
            snprintf(clbl, sizeof(clbl), "C%d", (base_midi + k) / 12 - 1);
            draw_text_centered(fb, g.x, g.y + g.h - 18, g.w, 10, clbl, active ? COL_CREMA : COL_ARDESIA);
        }
    }

    for (int k = 0; k < 27; k++) {
        PianoKeyGeom g;
        ui_get_piano_key_geom(k, &g);
        if (!g.is_black) continue;

        bool active = (ui->active_key == k);
        bool seq_on = (seq_hl_key == k);
        bool latched = false;
        if (s->hold_active && s->bank.live_patch.arp_on) {
            int km = base_midi + k;
            for (int l = 0; l < (int)s->arp_latch_count; l++) {
                if ((int)s->arp_latch_notes[l] == km) { latched = true; break; }
            }
        }
        uint16_t fill = active ? COL_CORALLO : seq_on ? COL_OTTANIO : latched ? COL_AMBRA : COL_NERO;
        fill_round_rect(fb, g.x, g.y, g.w, g.h, 2, fill);
        draw_round_rect(fb, g.x, g.y, g.w, g.h, 2, active ? COL_CREMA : COL_NERO);
        if (!active && !seq_on) {
            fill_round_rect(fb, g.x + 2, g.y + 3, g.w - 4, g.h - 9, 1, COL_ARDESIA);
            fill_rect(fb, g.x + 2, g.y + 2, g.w - 4, 2, COL_PIOMBO);
        }
    }
}
