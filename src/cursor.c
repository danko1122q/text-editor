#include "cursor.h"

#include "config.h"
#include "utf8.h"

#include <ctype.h>
#include <stddef.h>

static erow *curRow(void)
{
    return (E.cy >= E.numrows) ? NULL : &E.row[E.cy];
}

int isWordChar(int c)
{
    return !isspace((unsigned char)c);
}

void moveWordRight(void)
{
    erow *row = curRow();
    if (!row)
        return;
    if (E.cx == row->size) {
        if (E.cy < E.numrows - 1) {
            E.cy++;
            E.cx = 0;
        }
        return;
    }
    int c = E.cx;
    while (c < row->size && !isWordChar(row->chars[c]))
        c++;
    while (c < row->size && isWordChar(row->chars[c]))
        c++;
    E.cx = c;
}

void moveWordLeft(void)
{
    if (E.cx == 0) {
        if (E.cy > 0) {
            E.cy--;
            E.cx = E.row[E.cy].size;
        }
        return;
    }
    erow *row = curRow();
    int c = E.cx;
    while (c > 0 && !isWordChar(row->chars[c - 1]))
        c--;
    while (c > 0 && isWordChar(row->chars[c - 1]))
        c--;
    E.cx = c;
}

void moveCursor(int key)
{
    erow *row = curRow();
    switch (key) {
    case ARROW_LEFT:
        if (E.cx != 0)
            E.cx -= utf8PrevLen(row, E.cx);
        else if (E.cy > 0) {
            E.cy--;
            E.cx = E.row[E.cy].size;
        }
        break;
    case ARROW_RIGHT:
        if (row && E.cx < row->size) {
            int len = utf8SeqLen((unsigned char)row->chars[E.cx]);
            if (E.cx + len > row->size)
                len = 1;
            E.cx += len;
        } else if (row && E.cx == row->size && E.cy < E.numrows - 1) {
            E.cy++;
            E.cx = 0;
        }
        break;
    case ARROW_UP:
        if (E.cy > 0)
            E.cy--;
        break;
    case ARROW_DOWN:
        if (E.cy < E.numrows - 1)
            E.cy++;
        break;
    }
    row = curRow();
    int len = row ? row->size : 0;
    if (E.cx > len)
        E.cx = len;
}
