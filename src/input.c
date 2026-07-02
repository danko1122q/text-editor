#include "input.h"

#include "config.h"
#include "cursor.h"
#include "editorops.h"
#include "fileio.h"
#include "screen.h"
#include "selection.h"
#include "terminal.h"
#include "undo.h"
#include "utf8.h"

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void deleteSelIfActive(void)
{
    if (E.sel_active)
        editorDeleteSelection();
}

static void editRange(int *startRow, int *oldCount)
{
    if (E.sel_active) {
        int sy, sx, ey, ex;
        selRange(&sy, &sx, &ey, &ex);
        (void)sx;
        (void)ex;
        *startRow = sy;
        *oldCount = ey - sy + 1;
    } else {
        *startRow = E.cy;
        *oldCount = (E.cy < E.numrows) ? 1 : 0;
    }
}

static char *promptInput(const char *label, const char *initial)
{
    size_t cap = 64, len = 0;
    char *buf = malloc(cap);
    buf[0] = '\0';
    if (initial && initial[0]) {
        size_t ilen = strlen(initial);
        if (ilen + 1 > cap) {
            while (ilen + 1 > cap)
                cap *= 2;
            buf = realloc(buf, cap);
        }
        memcpy(buf, initial, ilen + 1);
        len = ilen;
    }
    while (1) {
        editorRefreshScreen();
        char line[512];
        int n = snprintf(line, sizeof(line), "\x1b[%d;1H\x1b[7m\x1b[K %s%s\x1b[0m",
                         E.screenrows + 1, label, buf);
        if (n > (int)sizeof(line))
            n = (int)sizeof(line);
        ssize_t r = write(STDOUT_FILENO, line, n);
        (void)r;
        int c = editorReadKey();
        if (c >= 1000)
            continue;
        if (c == '\r' && len > 0)
            break;
        if (c == '\x1b') {
            free(buf);
            return NULL;
        }
        if ((c == 127 || c == CTRL_KEY('h')) && len > 0) {
            size_t p = len - 1;
            while (p > 0 && ((unsigned char)buf[p] & 0xC0) == 0x80)
                p--;
            len = p;
            buf[len] = '\0';
        } else if (c >= 0x80) {
            char mb[4];
            mb[0] = (char)c;
            int mlen = utf8SeqLen((unsigned char)c);
            for (int i = 1; i < mlen; i++) {
                if (read(STDIN_FILENO, &mb[i], 1) != 1) {
                    mlen = i;
                    break;
                }
            }
            if (len + (size_t)mlen + 1 > cap) {
                while (len + (size_t)mlen + 1 > cap)
                    cap *= 2;
                buf = realloc(buf, cap);
            }
            memcpy(&buf[len], mb, (size_t)mlen);
            len += (size_t)mlen;
            buf[len] = '\0';
        } else if (!iscntrl(c)) {
            if (len + 2 > cap) {
                cap *= 2;
                buf = realloc(buf, cap);
            }
            buf[len++] = (char)c;
            buf[len] = '\0';
        }
    }
    return buf;
}

static void gotoLine(void)
{
    char *s = promptInput("Go to line: ", NULL);
    if (!s)
        return;
    int line = atoi(s);
    free(s);
    if (line < 1)
        line = 1;
    if (line > E.numrows)
        line = E.numrows > 0 ? E.numrows : 1;
    E.cy = line - 1;
    E.cx = 0;
    E.sel_active = 0;
}

static void saveFile(void)
{
    if (!E.filename) {
        char *fn = promptInput("Save as: ", NULL);
        if (!fn)
            return;
        free(E.filename);
        E.filename = fn;
    }
    editorSave();
}

static char *last_search = NULL;

static void doSearch(void)
{
    char *q = promptInput("Find: ", last_search);
    if (!q)
        return;
    free(last_search);
    last_search = q;

    if (!last_search[0] || E.numrows == 0)
        return;
    int qlen = (int)strlen(last_search);

    for (int i = 0; i <= E.numrows; i++) {
        int row = (E.cy + i) % E.numrows;
        int fromCol = (i == 0) ? E.cx + 1 : 0;
        erow *r = &E.row[row];
        if (fromCol > r->size)
            continue;
        char *hit = strstr(r->chars + fromCol, last_search);
        if (hit) {
            int col = (int)(hit - r->chars);
            E.say = row;
            E.sax = col;
            E.cy = row;
            E.cx = col + qlen;
            E.sel_active = 1;
            return;
        }
    }
    editorSetStatusMessage("\"%s\" not found", last_search);
}

void editorProcessKeypress(void)
{
    int c = editorReadKey();
    if (c != CTRL_KEY('q'))
        E.quit_confirm = 0;
    if (c != WINDOW_RESIZE)
        E.statusmsg[0] = '\0';

    switch (c) {
    case CTRL_KEY('q'):
        if (E.dirty && !E.quit_confirm) {
            E.quit_confirm = 1;
            break;
        }
        {
            ssize_t r = write(STDOUT_FILENO, "\x1b[2J\x1b[H", 7);
            (void)r;
        }
        exit(0);

    case CTRL_KEY('s'):
        saveFile();
        break;

    case CTRL_KEY('g'):
        gotoLine();
        break;

    case CTRL_KEY('f'):
        doSearch();
        break;

    case CTRL_KEY('z'):
        editorUndo();
        break;

    case CTRL_KEY('y'):
        editorRedo();
        break;

    case CTRL_KEY('a'):
        E.say = 0;
        E.sax = 0;
        E.cy = E.numrows > 0 ? E.numrows - 1 : 0;
        E.cx = E.numrows > 0 ? E.row[E.numrows - 1].size : 0;
        E.sel_active = 1;
        break;

    case '\r': {
        int sr, oc;
        editRange(&sr, &oc);
        editorSnapshotPush(sr, oc);
        deleteSelIfActive();
        editorInsertNewline();
        editorSnapshotFinish();
        break;
    }

    case 127:
    case CTRL_KEY('h'): {
        if (E.sel_active) {
            int sr, oc;
            editRange(&sr, &oc);
            editorSnapshotPush(sr, oc);
            editorDeleteSelection();
            editorSnapshotFinish();
        } else if (E.cx > 0) {
            editorSnapshotPush(E.cy, 1);
            editorDelChar();
            editorSnapshotFinish();
        } else if (E.cy > 0) {
            editorSnapshotPush(E.cy - 1, 2);
            editorDelChar();
            editorSnapshotFinish();
        }
        break;
    }

    case '\t': {
        int sr, oc;
        editRange(&sr, &oc);
        editorSnapshotPush(sr, oc);
        deleteSelIfActive();
        editorInsertTab();
        editorSnapshotFinish();
        break;
    }

    case HOME_KEY:
        E.cx = 0;
        E.sel_active = 0;
        break;

    case END_KEY:
        E.cx = (E.cy < E.numrows) ? E.row[E.cy].size : 0;
        E.sel_active = 0;
        break;

    case PAGE_UP:
    case PAGE_DOWN: {
        E.sel_active = 0;
        if (c == PAGE_UP)
            E.cy = E.rowoff;
        else if (E.rowoff + E.screenrows - 1 < E.numrows)
            E.cy = E.rowoff + E.screenrows - 1;
        for (int t = E.screenrows; t > 0; t--)
            moveCursor(c == PAGE_UP ? ARROW_UP : ARROW_DOWN);
        break;
    }

    case CTRL_ARROW_LEFT:
    case CTRL_ARROW_RIGHT:
    case CTRL_ARROW_UP:
    case CTRL_ARROW_DOWN:
        if (!E.sel_active) {
            E.say = E.cy;
            E.sax = E.cx;
            E.sel_active = 1;
        }
        if (c == CTRL_ARROW_LEFT)
            moveWordLeft();
        else if (c == CTRL_ARROW_RIGHT)
            moveWordRight();
        else if (c == CTRL_ARROW_UP)
            moveCursor(ARROW_UP);
        else
            moveCursor(ARROW_DOWN);
        break;

    case SHIFT_ARROW_LEFT:
    case SHIFT_ARROW_RIGHT:
    case SHIFT_ARROW_UP:
    case SHIFT_ARROW_DOWN:
        if (!E.sel_active) {
            E.say = E.cy;
            E.sax = E.cx;
            E.sel_active = 1;
        }
        if (c == SHIFT_ARROW_LEFT)
            moveCursor(ARROW_LEFT);
        else if (c == SHIFT_ARROW_RIGHT)
            moveCursor(ARROW_RIGHT);
        else if (c == SHIFT_ARROW_UP)
            moveCursor(ARROW_UP);
        else
            moveCursor(ARROW_DOWN);
        break;

    case ARROW_UP:
    case ARROW_DOWN:
    case ARROW_LEFT:
    case ARROW_RIGHT:
        E.sel_active = 0;
        moveCursor(c);
        break;

    case WINDOW_RESIZE:
        break;

    case '\x1b':
        E.sel_active = 0;
        break;

    default:
        if (c >= 0x80) {
            char buf[4];
            buf[0] = (char)c;
            int len = utf8SeqLen((unsigned char)c);
            for (int i = 1; i < len; i++)
                if (read(STDIN_FILENO, &buf[i], 1) != 1) {
                    len = i;
                    break;
                }
            int sr, oc;
            editRange(&sr, &oc);
            editorSnapshotPush(sr, oc);
            deleteSelIfActive();
            editorInsertBytes(buf, len);
            editorSnapshotFinish();
        } else if (!iscntrl(c)) {
            int sr, oc;
            editRange(&sr, &oc);
            editorSnapshotPush(sr, oc);
            deleteSelIfActive();
            editorInsertChar(c);
            editorSnapshotFinish();
        }
        break;
    }
}
