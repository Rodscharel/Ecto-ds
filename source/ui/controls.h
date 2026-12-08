#ifndef ECTO_CONTROLS_H
#define ECTO_CONTROLS_H

#include "../synth/dsp.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Bitmasks matching libnds KEY_* values so host tests and NDS share identical logic */
#ifdef __NDS__
#include <nds.h>
#else
#define KEY_A      (1u << 0)
#define KEY_B      (1u << 1)
#define KEY_SELECT (1u << 2)
#define KEY_START  (1u << 3)
#define KEY_RIGHT  (1u << 4)
#define KEY_LEFT   (1u << 5)
#define KEY_UP     (1u << 6)
#define KEY_DOWN   (1u << 7)
#define KEY_R      (1u << 8)
#define KEY_L      (1u << 9)
#define KEY_X      (1u << 10)
#define KEY_Y      (1u << 11)
#define KEY_TOUCH  (1u << 12)
#endif

typedef enum {
    MODE_HOME = 0,
    MODE_EDIT,
    MODE_ENV,
    MODE_LFO,
    MODE_FX,
    MODE_SEL,
    MODE_ARP,
    MODE_SEQ,
    MODE_GLO,
    MODE_SAVE,
    MODE_COUNT
} UiMode;

typedef enum {
    BTN_FX = 0,
    BTN_SEL,
    BTN_ENV,
    BTN_LFO,
    BTN_EDIT,
    BTN_GLO,
    BTN_HOME,
    BTN_SAVE,
    BTN_ARP,
    BTN_SEQ,
    BTN_PLAY,
    BTN_REC,
    BTN_OCT_MINUS,
    BTN_HOLD,
    BTN_OCT_PLUS,
    BTN_SEQ_DECK,
    BTN_NONE = -1
} UiButtonId;

#define UI_BTN_COUNT 16

typedef enum {
    TURCHESE_BTN_OCT_MINUS = 0,
    TURCHESE_BTN_OCT_PLUS,
    TURCHESE_BTN_HOLD,
    TURCHESE_BTN_SCALE,
    TURCHESE_BTN_BACK,
    TURCHESE_BTN_COUNT
} TurcheseBarBtnId;

#define TURCHESE_COLS      8
#define TURCHESE_ROWS      6
#define TURCHESE_NUM_PADS (TURCHESE_COLS * TURCHESE_ROWS)

typedef enum {
    SEQ_BTN_PLAY = 0,
    SEQ_BTN_REC,
    SEQ_BTN_LEN,
    SEQ_BTN_DUR,
    SEQ_BTN_CHORD,
    SEQ_BTN_BACK,
    SEQ_BTN_COUNT
} SeqBarBtnId;

#define SEQ_PAGE_COUNT    4
#define SEQ_PADS_PER_PAGE 16
#define SEQ_GRID_COLS     4
#define SEQ_GRID_ROWS     4

typedef enum {
    KNOB_L_UP = 0,    /* Master Vol */
    KNOB_L_LEFT,      /* Page */
    KNOB_L_RIGHT,     /* Preset */
    KNOB_L_DOWN,      /* Macro / Morph */
    KNOB_R_Y,         /* K1 */
    KNOB_R_X,         /* K2 */
    KNOB_R_A,         /* K3 */
    KNOB_R_B,         /* K4 */
    KNOB_COUNT
} KnobId;

typedef struct {
    UiMode   mode;
    uint8_t  subpage[MODE_COUNT];
    KnobId   active_knob;
    int8_t   octave;          /* -3..+3 (0 => base C3 = MIDI 48) */
    int8_t   active_key;      /* 0..26 (piano) or 0..47 (turchese) or -1 */
    int8_t   active_btn;      /* UiButtonId / TurcheseBarBtnId or -1 */

    bool     turchese_grid_mode;  /* SELECT toggles 8x6 Isomorphic Pad grid */
    bool     seq_deck_mode;   /* Strip 3 SEQ64 toggles 64-step drum-machine touch screen */
    uint8_t  seq_page;        /* 0..3 (01-16, 17-32, 33-48, 49-64) */
    bool     select_was_held;
    bool     select_combo_used;

    uint16_t lr_hold_frames;
    bool     prev_touch;
    uint16_t save_toast_frames;
    char     status_msg[28];
} UiState;

typedef struct {
    int16_t x, y, w, h;
    const char *label;
} UiRectBtn;

typedef struct {
    char label[8];
    char val_str[10];
    uint8_t norm_0_127;
} KnobSlotInfo;

typedef struct {
    int16_t x, y, w, h;
    uint8_t semitone; /* 0..26 */
    bool    is_black;
} PianoKeyGeom;

typedef struct {
    int16_t x, y, w, h;
    uint8_t midi_note;
    bool    is_root;
    bool    is_in_scale;
} TurchesePadGeom;

void ui_init(UiState *ui);
void ui_update(UiState *ui, SynthEngine *s, uint32_t k_down, uint32_t k_held,
               bool touching, uint16_t tx, uint16_t ty);

/* Geometry & Hit-testing helpers (shared by controls + renderer + tests) */
const UiRectBtn *ui_get_button_rect(int btn_id);
int ui_hit_test_button(int tx, int ty);
int ui_hit_test_piano(int tx, int ty);
void ui_get_piano_key_geom(int key_semitone_0_26, PianoKeyGeom *out);

const UiRectBtn *ui_get_turchese_bar_rect(int btn_id);
int ui_hit_test_turchese_bar(int tx, int ty);
int ui_hit_test_turchese_pad(int tx, int ty);
void ui_get_turchese_pad_geom(const UiState *ui, const SynthEngine *s, int pad_idx_0_47, TurchesePadGeom *out);

const UiRectBtn *ui_get_seq_bar_rect(int btn_id);
int ui_hit_test_seq_bar(int tx, int ty);
const UiRectBtn *ui_get_seq_page_rect(int page_0_3);
int ui_hit_test_seq_page(int tx, int ty);
void ui_get_seq_pad_rect(int pad_0_15, int16_t *x, int16_t *y, int16_t *w, int16_t *h);
int ui_hit_test_seq_pad(int tx, int ty);

uint8_t ui_get_mode_page_count(UiMode m);
void ui_get_right_knob_info(const UiState *ui, const SynthEngine *s, int slot_0_3, KnobSlotInfo *out);
void ui_get_left_knob_info(const UiState *ui, const SynthEngine *s, int slot_0_3, KnobSlotInfo *out);

#ifdef __cplusplus
}
#endif

#endif /* ECTO_CONTROLS_H */
