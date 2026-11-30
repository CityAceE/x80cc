/* zoo_data.h -- данные игры ZOO (zoo_data.c генерируется tools/gen_zoo_data.py). */
#ifndef ZOO_DATA_H
#define ZOO_DATA_H

#define GFX_SIZE 0x800
#define GFX_TILES 0x000   /* тайлы клеток: смещение = код клетки */
#define GFX_PLAYER 0x200  /* спрайты игрока */
#define GFX_POLICE 0x400  /* спрайты полицейских */
#define GFX_MISC 0x600    /* знак (C) и прожигание */

#define MAZE_COUNT 10
#define MAZE_SIZE 0xC0

extern alignas(256) const unsigned char gfx[GFX_SIZE];   /* по странице: gfx.asm */
extern const unsigned char mazes[MAZE_COUNT][MAZE_SIZE];
extern const unsigned char demo_script[43];
extern const unsigned char keys[10];
extern const char str_score[];
extern const char str_floor[];
extern const char str_tries[];
extern const char str_level[];
extern const char str_demo_score[];
extern const char str_demo_menu[];
extern const char str_help_title[];
extern const char str_help_move[];
extern const char str_help_fire1[];
extern const char str_help_fire2[];
extern const char str_help_fire3[];
extern const char str_help_fire4[];
extern const char str_help_fire5[];
extern const char str_help_level1[];
extern const char str_help_level2[];
extern const char str_help_level3[];
extern const char str_help_level4[];
extern const char str_authors[];

#endif
