#ifndef SHRUB_RENDER_H
#define SHRUB_RENDER_H

#include "controls.h"
#include "../synth/dsp.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SCREEN_W 256
#define SCREEN_H 192

/* BGR555 with alpha bit 15 ALWAYS set (required for DS/DSi BG_BMP16_256x256) */
static inline uint16_t bgr555(uint8_t r8, uint8_t g8, uint8_t b8) {
    uint16_t r = (uint16_t)(r8 >> 3);
    uint16_t g = (uint16_t)(g8 >> 3);
    uint16_t b = (uint16_t)(b8 >> 3);
    return (uint16_t)(0x8000u | (b << 10) | (g << 5) | r);
}

void render_studio_splash(uint16_t *fb_top, uint16_t *fb_bot, uint8_t fade_0_31, uint8_t progress_0_100);
void render_top_chrome(uint16_t *fb, const UiState *ui, const SynthEngine *s);
void render_top_lcd(uint16_t *fb, const UiState *ui, const SynthEngine *s);
void render_top_screen(uint16_t *fb, const UiState *ui, const SynthEngine *s);
void render_bottom_screen(uint16_t *fb, const UiState *ui, const SynthEngine *s);

#ifdef __cplusplus
}
#endif

#endif /* SHRUB_RENDER_H */
