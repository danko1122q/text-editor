#ifndef CONFIG_H
#define CONFIG_H

#include <termios.h>

#define CTRL_KEY(k) ((k)&0x1f)
#define TAB_SPACES 4

enum editorKey {
    ARROW_LEFT = 1000,
    ARROW_RIGHT,
    ARROW_UP,
    ARROW_DOWN,
    CTRL_ARROW_LEFT,
    CTRL_ARROW_RIGHT,
    CTRL_ARROW_UP,
    CTRL_ARROW_DOWN,
    SHIFT_ARROW_LEFT,
    SHIFT_ARROW_RIGHT,
    SHIFT_ARROW_UP,
    SHIFT_ARROW_DOWN,
    HOME_KEY,
    END_KEY,
    PAGE_UP,
    PAGE_DOWN,
    WINDOW_RESIZE
};

typedef struct erow {
    int size;
    char *chars;
} erow;

struct editorConfig {
    int cx, cy;
    int rowoff, coloff;
    int screenrows, screencols;
    int numrows;
    erow *row;
    int dirty;
    char *filename;
    int sel_active;
    int say, sax;
    int quit_confirm;
    int crlf;
    int trailing_newline;
    char statusmsg[128];
    struct termios orig_termios;
};

void editorSetStatusMessage(const char *fmt, ...);

extern struct editorConfig E;

#endif
