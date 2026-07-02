#include "screen.h"

#include "abuf.h"
#include "config.h"
#include "selection.h"
#include "terminal.h"
#include "utf8.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

int lineNumWidth(void)
{
    int n = E.numrows < 1 ? 1 : E.numrows;
    int w = 1;
    while (n >= 10) {
        n /= 10;
        w++;
    }
    return w < 3 ? 3 : w;
}

void editorScroll(void)
{
    if (E.cy < E.rowoff)
        E.rowoff = E.cy;
    if (E.cy >= E.rowoff + E.screenrows)
        E.rowoff = E.cy - E.screenrows + 1;
    int lw = lineNumWidth() + 1;
    int textcols = E.screencols - lw;
    if (textcols < 1)
        textcols = 1;
    int col = (E.cy < E.numrows) ? rowCxToCol(&E.row[E.cy], E.cx) : 0;
    if (col < E.coloff)
        E.coloff = col;
    if (col >= E.coloff + textcols)
        E.coloff = col - textcols + 1;
}

static void editorDrawRows(struct abuf *ab)
{
    int lw = lineNumWidth();
    int textcols = E.screencols - lw - 1;
    if (textcols < 0)
        textcols = 0;
    char numbuf[32];

    int sy = -1, sx = -1, ey = -1, ex = -1;
    if (E.sel_active)
        selRange(&sy, &sx, &ey, &ex);

    for (int y = 0; y < E.screenrows; y++) {
        int filerow = y + E.rowoff;
        if (filerow < E.numrows) {
            int nlen = snprintf(numbuf, sizeof(numbuf), "%d", filerow + 1);
            abAppend(ab, "\x1b[2m", 4);
            for (int p = 0; p < lw - nlen; p++)
                abAppend(ab, " ", 1);
            abAppend(ab, numbuf, nlen);
            abAppend(ab, "\x1b[0m ", 5);

            erow *row = &E.row[filerow];
            int i = rowColToCx(row, E.coloff);
            int drawn = 0;

            while (i < row->size && drawn < textcols) {
                int glen = utf8SeqLen((unsigned char)row->chars[i]);
                if (i + glen > row->size)
                    glen = 1;
                int selected = 0;
                if (E.sel_active) {
                    int c1 = posCmp(filerow, i, sy, sx);
                    int c2 = posCmp(filerow, i, ey, ex);
                    if (c1 >= 0 && c2 < 0)
                        selected = 1;
                }
                if (selected)
                    abAppend(ab, "\x1b[7m", 4);
                abAppend(ab, &row->chars[i], glen);
                if (selected)
                    abAppend(ab, "\x1b[0m", 4);
                i += glen;
                drawn++;
            }
        } else {
            snprintf(numbuf, sizeof(numbuf), "\x1b[2m%*s\x1b[0m", lw, "~");
            abAppend(ab, numbuf, (int)strlen(numbuf));
        }
        abAppend(ab, "\x1b[K\r\n", 5);
    }
}

static void editorDrawStatusBar(struct abuf *ab)
{
    abAppend(ab, "\x1b[7m", 4);
    char status[256];
    char right[80];
    int rlen = 0;
    int len;

    if (E.quit_confirm) {
        len = snprintf(status, sizeof(status), " Unsaved changes! Press Ctrl+Q again to quit ");
    } else if (E.statusmsg[0] != '\0') {
        len = snprintf(status, sizeof(status), " %s ", E.statusmsg);
    } else {
        int col = (E.cy < E.numrows) ? rowCxToCol(&E.row[E.cy], E.cx) : 0;
        len = snprintf(status, sizeof(status), " %.20s%s  Ln %d, Col %d ",
                       E.filename ? E.filename : "[new]", E.dirty ? " *" : "", E.cy + 1, col + 1);
        rlen = snprintf(right, sizeof(right), "^S save  ^F find  ^Z undo  ^Y redo  ^Q quit ");
    }

    if (len > E.screencols)
        len = E.screencols;
    abAppend(ab, status, len);
    int pad = E.screencols - len - rlen;
    for (int i = 0; i < pad; i++)
        abAppend(ab, " ", 1);
    if (pad >= 0 && rlen > 0)
        abAppend(ab, right, rlen);
    abAppend(ab, "\x1b[0m", 4);
}

void editorRefreshScreen(void)
{
    getWindowSize(&E.screenrows, &E.screencols);
    E.screenrows -= 1;
    if (E.screenrows < 1)
        E.screenrows = 1;
    editorScroll();

    struct abuf ab = ABUF_INIT;
    abAppend(&ab, "\x1b[?25l", 6);
    abAppend(&ab, "\x1b[H", 3);

    editorDrawRows(&ab);
    editorDrawStatusBar(&ab);

    int lw = lineNumWidth() + 1;
    int cursorcol = (E.cy < E.numrows) ? rowCxToCol(&E.row[E.cy], E.cx) : 0;
    char buf[32];
    snprintf(buf, sizeof(buf), "\x1b[%d;%dH", (E.cy - E.rowoff) + 1,
             (cursorcol - E.coloff) + lw + 1);
    abAppend(&ab, buf, (int)strlen(buf));

    abAppend(&ab, "\x1b[?25h", 6);
    ssize_t r = write(STDOUT_FILENO, ab.b, ab.len);
    (void)r;
    abFree(&ab);
}
