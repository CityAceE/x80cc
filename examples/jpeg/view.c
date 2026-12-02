/* view.c -- a JPEG on the Specialist's screen, decoded by picojpeg.
 *
 * picojpeg (Rich Geldreich, public domain, picojpeg.c and picojpeg.h beside this file, as they
 * are) hands the picture over a minimum coded unit at a time: an 8x8, 16x8, 8x16 or 16x16 block
 * of pixels, grey or red, green and blue. Each is put on the screen as it comes.
 *
 * The screen is 384x256 pixels, eight to a byte, the leftmost in the top bit, a column of bytes
 * after another; and a byte has one colour for its set pixels, whatever
 * was in the PPI's port C when it was written, on black. So a row of eight pixels becomes one
 * colour -- white if they are near enough grey, otherwise each of red, green and blue on if that
 * channel of the eight is above the middle of the brightest and the darkest -- and which of the
 * eight are lit is the brightness of each in that colour against a 4x4 ordered dither. A grey picture is white on black, dithered the same.
 *
 * A picture larger than the screen is shown by picojpeg's reduced mode, which decodes a pixel of
 * each minimum coded unit and nothing else: an eighth or a sixteenth of its size each way. A
 * smaller one is centred, on a byte boundary.
 *
 * The MSX (x80cc --target=msx) and the Master System (--target=sms) show it the same way, eight
 * pixels of a row in one of the eight colours on black: the MSX in SCREEN 2, 256x192, where each
 * eight have a colour byte of their own; the Master System in a window of 224x120 of its tiles,
 * 420 of the 448 it has room for. Their screens are smaller than the Specialist's, and a picture
 * larger than one is cropped to its middle rather than reduced, which would make 384x256 48x32.
 */
#include <stdint.h>

#include "picojpeg.h"

#if defined(X80_TARGET_MSX)
#include <msx.h>
#define SCREEN_W 256u
#define SCREEN_H 192u
#define CROP
#elif defined(X80_TARGET_SMS)
#include <sms.h>
#define SCREEN_W 224u
#define SCREEN_H 120u
#define CROP
/* The window: cells WIN_X.. and WIN_Y.., tile 1 + its cell's number in it (tile 0 the blank). */
#define WIN_X 2u
#define WIN_Y 4u
#else
#define SCREEN ((volatile uint8_t *)0x9000)
#define PPI_C (*(volatile uint8_t *)0xFF02u)
#define PPI_CTL (*(volatile uint8_t *)0xFF03u)
#define SCREEN_W 384u
#define SCREEN_H 256u
#endif

/* The picture: picture.h puts picture.jpg in with #embed. */
#include "picture.h"

static uint16_t in_pos;

static unsigned char need_bytes(unsigned char *buf, unsigned char size, unsigned char *got,
                                void *data) {
    (void)data;
    uint16_t left = (uint16_t)(sizeof picture - in_pos);
    uint8_t n = left < size ? (uint8_t)left : size;
    for (uint8_t i = 0; i < n; i++) buf[i] = picture[in_pos + i];
    in_pos += n;
    *got = n;
    return 0;
}

/* 4x4 Bayer thresholds, 8..248. */
static const uint8_t bayer[4][4] = {
    {8, 136, 40, 168}, {200, 72, 232, 104}, {56, 184, 24, 152}, {248, 120, 216, 88}};

#ifdef CROP
/* Where the picture's (0, 0) is on the screen, outside it when the picture is larger. */
static int16_t x0, y0;
#else
static uint16_t x0, y0;
#endif
static bool colour;

/* Up to eight pixels at (x, y) of the picture, x a multiple of eight: one byte of the screen. */
static void put8(uint16_t x, uint16_t y, const uint8_t *r, const uint8_t *g, const uint8_t *b,
                 uint8_t n) {
#ifdef CROP
    int16_t sx = (int16_t)(x0 + (int16_t)x), sy = (int16_t)(y0 + (int16_t)y);
    if (sx < 0 || sy < 0 || sx >= (int16_t)SCREEN_W || sy >= (int16_t)SCREEN_H) return;
#endif
    uint8_t on_r = 1, on_g = 1, on_b = 1;
    if (colour) {
        uint16_t sr = 0, sg = 0, sb = 0;
        for (uint8_t i = 0; i < n; i++) {
            sr += r[i];
            sg += g[i];
            sb += b[i];
        }
        uint16_t hi = sr > sg ? sr : sg, lo = sr < sg ? sr : sg;
        if (sb > hi) hi = sb;
        if (sb < lo) lo = sb;
        /* Grey enough is white; otherwise the channels above the middle of the brightest and
         * the darkest. */
        if (hi - lo >= (uint16_t)n * 40u) {
            uint16_t mid = (uint16_t)((hi + lo) / 2);
            on_r = sr > mid;
            on_g = sg > mid;
            on_b = sb > mid;
        }
    }
    /* A pixel is lit when the sum of its channels in that colour is above the dither's
     * threshold times their number: no division. */
    const uint8_t *row = bayer[(y0 + y) & 3];
    uint16_t t[4];
    for (uint8_t j = 0; j < 4; j++) {
        uint16_t v = 0;
        if (on_r) v += row[j];
        if (on_g) v += row[j];
        if (on_b) v += row[j];
        t[j] = v;
    }
    uint8_t bits = 0;
    for (uint8_t i = 0; i < 8; i++) {
        bits <<= 1;
        if (i >= n) continue;
        uint16_t v = 0;
        if (on_r) v += r[i];
        if (on_g) v += g[i];
        if (on_b) v += b[i];
        if (v > t[i & 3]) bits |= 1;
    }
#if defined(X80_TARGET_MSX)
    /* The eight colours, RGB, as the video chip's: the dots' in the colour byte's high half. */
    static const uint8_t ink[8] = {MSX_BLACK,     MSX_LIGHT_BLUE, MSX_LIGHT_GREEN,  MSX_CYAN,
                                   MSX_LIGHT_RED, MSX_MAGENTA,    MSX_LIGHT_YELLOW, MSX_WHITE};
    uint16_t at = MSX_GFX_DOTS((uint16_t)sx >> 3, (uint16_t)sy >> 3) + ((uint16_t)sy & 7u);
    msx_vram_at(at);
    msx_vram_put(bits);
    msx_vram_at((uint16_t)(at + 0x2000u));
    msx_vram_put(MSX_INK(ink[(on_r ? 4 : 0) | (on_g ? 2 : 0) | (on_b ? 1 : 0)], MSX_BLACK));
#elif defined(X80_TARGET_SMS)
    /* A row of a tile: four planes, a dot's colour of the palette's first eight its planes 0 to 2
     * -- blue, green, red, as the startup sets them. */
    uint16_t tile = (uint16_t)(1u + ((uint16_t)sy >> 3) * (SCREEN_W / 8u) + ((uint16_t)sx >> 3));
    sms_vram_at((uint16_t)(SMS_TILES + tile * 32u + ((uint16_t)sy & 7u) * 4u));
    sms_vram_put(on_b ? bits : 0);
    sms_vram_put(on_g ? bits : 0);
    sms_vram_put(on_r ? bits : 0);
#else
    /* A bit clear in port C for each of red, green and blue that is on. */
    PPI_C = (uint8_t)((on_r ? 0 : 0x80) | (on_g ? 0 : 0x40) | (on_b ? 0 : 0x10));
    SCREEN[(x0 + x) / 8 * 256u + y0 + y] = bits;
#endif
}

/* A row of the reduced picture, a pixel from each unit. */
static uint8_t line_r[SCREEN_W], line_g[SCREEN_W], line_b[SCREEN_W];

#if defined(X80_TARGET_MSX)
static void clear_screen(void) { msx_gfx(); }
#elif defined(X80_TARGET_SMS)
/* The window's cells each their own tile, the tiles blank: the picture is drawn into them. */
static void clear_screen(void) {
    sms_vram_fill(SMS_TILES + 32u, 0, (SCREEN_W / 8u) * (SCREEN_H / 8u) * 32u);
    uint16_t t = 1;
    for (uint8_t cy = 0; cy < SCREEN_H / 8u; cy++)
        for (uint8_t cx = 0; cx < SCREEN_W / 8u; cx++) sms_cell((uint8_t)(WIN_X + cx), (uint8_t)(WIN_Y + cy), t++);
}
#else
static void clear_screen(void) {
    PPI_CTL = 0x91; /* port C's upper half, the colour, an output; as the keyboard wants it */
    PPI_C = 0;
    for (volatile uint8_t *p = SCREEN; p != SCREEN + 0x3000; p++) *p = 0;
}
#endif

int main(void) {
    clear_screen();
    pjpeg_image_info_t info;
    if (pjpeg_decode_init(&info, need_bytes, 0, 0)) return 1;
    uint16_t w = (uint16_t)info.m_width, h = (uint16_t)info.m_height;
#ifdef CROP
    bool reduce = false;
#else
    bool reduce = w > SCREEN_W || h > SCREEN_H;
#endif
    if (reduce) {
        in_pos = 0;
        if (pjpeg_decode_init(&info, need_bytes, 0, 1)) return 1;
        w = (uint16_t)info.m_MCUSPerRow;
        h = (uint16_t)info.m_MCUSPerCol;
        if (w > SCREEN_W || h > SCREEN_H) return 3;
    }
    colour = info.m_comps == 3;
#ifdef CROP
    x0 = (int16_t)(((int16_t)SCREEN_W - (int16_t)w) / 2 & ~7);
    y0 = (int16_t)(((int16_t)SCREEN_H - (int16_t)h) / 2);
#else
    x0 = (uint16_t)(((SCREEN_W - w) / 2) & ~7u);
    y0 = (uint16_t)((SCREEN_H - h) / 2);
#endif
    uint8_t mw = (uint8_t)info.m_MCUWidth, mh = (uint8_t)info.m_MCUHeight;

    for (uint16_t my = 0; my < (uint16_t)info.m_MCUSPerCol; my++) {
        for (uint16_t mx = 0; mx < (uint16_t)info.m_MCUSPerRow; mx++) {
            if (pjpeg_decode_mcu()) return 2;
            if (reduce) {
                line_r[mx] = info.m_pMCUBufR[0];
                line_g[mx] = info.m_pMCUBufG[0];
                line_b[mx] = info.m_pMCUBufB[0];
                continue;
            }
            uint16_t px = (uint16_t)(mx * mw), py = (uint16_t)(my * mh);
            for (uint8_t y = 0; y < mh && py + y < h; y++)
                for (uint8_t x = 0; x < mw && px + x < w; x += 8) {
                    /* A block's row of eight: block (y / 8, x / 8) of the unit, 64 bytes each. */
                    uint8_t at = (uint8_t)(((y >> 3) * 2 + (x >> 3)) * 64 + (y & 7) * 8);
                    uint8_t n = (uint8_t)(w - (px + x) < 8 ? w - (px + x) : 8);
                    put8((uint16_t)(px + x), (uint16_t)(py + y), info.m_pMCUBufR + at,
                         colour ? info.m_pMCUBufG + at : info.m_pMCUBufR + at,
                         colour ? info.m_pMCUBufB + at : info.m_pMCUBufR + at, n);
                }
        }
        if (reduce)
            for (uint16_t x = 0; x < w; x += 8)
                put8(x, my, line_r + x, colour ? line_g + x : line_r + x,
                     colour ? line_b + x : line_r + x, (uint8_t)(w - x < 8 ? w - x : 8));
    }
    for (;;) {
    }
}
