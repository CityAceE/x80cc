/* x80-port.c -- the files, the log and error() of x80-port.h, for x80cc's machines. */
#include "x80-port.h"
#include "log.h"

#include <stdlib.h>
#include <string.h>

/* levels.txt, its comments left out and the rest a code of a few bits a character (pack_levels.py):
 * LEVELS_CHARS characters in levels_bits. */
#include "levels.inc"

/* The two streams: the levels, unpacked a line at a time from where the last line ended; and the
 * log's, which nothing reads. A FILE is only their address. */
static char levels_stream, log_stream;
static const unsigned char *bits_at;
static unsigned char bits_now, bits_mask;
static unsigned chars_left;

FILE *x80_fopen(const char *name, const char *mode) {
    (void)mode;
    if (strcmp(name, "levels.txt") == 0) {
        bits_at = levels_bits;
        bits_mask = 0;
        chars_left = LEVELS_CHARS;
        return (FILE *)&levels_stream;
    }
    return (FILE *)&log_stream;
}

static bool next_bit(void) {
    if (!bits_mask) {
        bits_now = *bits_at++;
        bits_mask = 0x80;
    }
    bool b = (bits_now & bits_mask) != 0;
    bits_mask >>= 1;
    return b;
}

/* The codes of pack_levels.py. */
static char next_char(void) {
    if (!next_bit()) return next_bit() ? ' ' : '#';
    if (!next_bit()) return next_bit() ? '$' : '\n';
    if (!next_bit()) return '.';
    if (!next_bit()) return next_bit() ? '@' : '*';
    return '+';
}

/* A line, its '\n' kept, at most n - 1 characters, as fgets reads one; NULL at the end. */
char *x80_fgets(char *s, int n, FILE *stream) {
    if (stream != (FILE *)&levels_stream || !chars_left) return NULL;
    char *d = s;
    while (n > 1 && chars_left) {
        char c = next_char();
        chars_left--;
        *d++ = c;
        n--;
        if (c == '\n') break;
    }
    *d = 0;
    return s;
}

/* The log: nowhere to write it, and the screen is the game's. */
void log_set_udata(void *udata) { (void)udata; }
void log_set_lock(log_LockFn fn) { (void)fn; }
void log_set_fp(FILE *fp) { (void)fp; }
void log_set_level(int level) { (void)level; }
void log_set_quiet(int enable) { (void)enable; }
void log_log(int level, const char *file, int line, const char *fmt, ...) {
    (void)level;
    (void)file;
    (void)line;
    (void)fmt;
}

/* glibc's error(): the message -- its format as it is, which is all the game's need, and no
 * printf with them, which is several K -- and the end of the program unless the status is 0. */
void error(int status, int errnum, const char *format, ...) {
    (void)errnum;
    fputs("sokoban: ", stdout);
    puts(format);
    if (status) exit(status);
}
