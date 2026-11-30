/* x80-port.h -- what the game's files need from a system that x80cc's machines do not have, in
 * place of <unistd.h> and <error.h> (src/main.c, src/level-parser.c).
 *
 * There are no files: the levels are in the program, levels.txt as it is (x80-port.c, #embed), and
 * fopen of "levels.txt" gives a stream of its lines, which fgets reads; fopen of anything else -- the
 * game's log -- a stream that takes nothing, and the log itself says nothing (x80-port.c stands in
 * for log.c). error() shows its message and ends the program; sleep() waits on the machine's clock
 * (x80-view.c). */
#ifndef X80_PORT_H
#define X80_PORT_H

#include <stdio.h>

FILE *x80_fopen(const char *name, const char *mode);
char *x80_fgets(char *s, int n, FILE *stream);
#define fopen(name, mode) x80_fopen(name, mode)
#define fgets(s, n, stream) x80_fgets(s, n, stream)
#define ferror(stream) ((void)(stream), 0)
#define fclose(stream) ((void)(stream), 0)

void error(int status, int errnum, const char *format, ...);
unsigned sleep(unsigned seconds);

/* The log says nothing here (x80-port.c), so its calls go, and with them what they would pass:
 * log.h gives each __FILE__, the whole path of the source as the build named it, and
 * level-parser.c's five calls put it in the image five times -- hundreds of bytes, and a path of the
 * machine that built it. log.h first, so that it is not included again after this. */
#include "log.h"
#undef log_trace
#undef log_debug
#undef log_info
#undef log_warn
#undef log_error
#undef log_fatal
#define log_trace(...) ((void)0)
#define log_debug(...) ((void)0)
#define log_info(...) ((void)0)
#define log_warn(...) ((void)0)
#define log_error(...) ((void)0)
#define log_fatal(...) ((void)0)

#endif
