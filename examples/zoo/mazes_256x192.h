/* mazes_256x192.h -- лабиринты ZOO 256x192 (см. mazes_256x192.c). */
#ifndef MAZES_256X192_H
#define MAZES_256X192_H

#define MAZE_COLS 16       /* клеток по горизонтали, с кирпичными краями */
#define MAZE_ROWS 12       /* клеток по вертикали; последняя -- пол и строка состояния */
#define MAZE_BYTES 96
#define MAZE_TOTAL 10      /* 0 -- заставка демо, 1.. -- этажи игры */
#define PLAYER_START_COL 1
#define PLAYER_START_ROW 10
#define POLICE_START_COL 1
#define POLICE_START_ROW 0

extern const unsigned char mazes_256x192[MAZE_TOTAL][MAZE_BYTES];
extern const unsigned char demo_script_256x192[];   /* сценарий демо */

#endif
