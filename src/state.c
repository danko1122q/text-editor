#include "state.h"

#include "config.h"
#include "terminal.h"

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

struct editorConfig E;

void initEditor(void)
{
    E.cx = 0;
    E.cy = 0;
    E.rowoff = 0;
    E.coloff = 0;
    E.numrows = 0;
    E.row = NULL;
    E.dirty = 0;
    E.filename = NULL;
    E.sel_active = 0;
    E.say = 0;
    E.sax = 0;
    E.quit_confirm = 0;
    E.crlf = 0;
    E.trailing_newline = 1;
    E.statusmsg[0] = '\0';
    if (getWindowSize(&E.screenrows, &E.screencols) == -1)
        die("getWindowSize");
}

void editorSetStatusMessage(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(E.statusmsg, sizeof(E.statusmsg), fmt, ap);
    va_end(ap);
}
