/* lviv.c -- «Алмазы» on the ПК-01 «Львов»: the palettes.
 *
 * The Lviv shows four colours at once, black and three of the eight, in seven sets (lviv.h), and
 * each cave has its own set, as the original's caves had their colours: the pictures, drawn in the
 * eight, show each colour as the nearest of the three (lv_palette), and are made again for it
 * (tiles_colour). Everything else of the Lviv's is the Specialist's way: the budget of T-states in
 * main.c and sound.c, and the beeper in beeper_lviv.asm.
 */
#include "boulder.h"

static const uint8_t cave_palette[6] = {
    LV_PAL_RCW, /* ПЕРВАЯ ШАХТА: red earth, cyan and white stones */
    LV_PAL_RWB, /* СВЕТЛЯЧКИ: red fireflies, blue walls */
    LV_PAL_RCM, /* БАБОЧКИ: magenta and cyan butterflies */
    LV_PAL_MGY, /* АМЁБА: the amoeba green, the stones yellow */
    LV_PAL_BGY, /* МАГИЯ */
    LV_PAL_MGR, /* ЛАБИРИНТ */
};

void platform_init(void) { lv_init(LV_PAL_RCW); }

void cave_colours(uint8_t n) {
    lv_palette(n == PAL_TITLE ? LV_PAL_RCW : cave_palette[n % 6]);
    tiles_colour();
}
