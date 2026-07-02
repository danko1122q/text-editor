#include "editorops.h"

#include "config.h"
#include "row.h"
#include "utf8.h"

#include <stdlib.h>
#include <string.h>

void editorInsertChar(int c)
{
    char ch = (char)c;
    editorInsertBytes(&ch, 1);
}

void editorInsertBytes(const char *buf, int len)
{
    if (E.cy == E.numrows)
        editorInsertRow(E.numrows, "", 0);
    erow *row = &E.row[E.cy];
    row->chars = realloc(row->chars, row->size + len + 1);
    memmove(&row->chars[E.cx + len], &row->chars[E.cx], row->size - E.cx + 1);
    memcpy(&row->chars[E.cx], buf, len);
    row->size += len;
    E.cx += len;
    E.dirty++;
}

void editorInsertTab(void)
{
    for (int i = 0; i < TAB_SPACES; i++)
        editorInsertChar(' ');
}

void editorInsertNewline(void)
{
    if (E.cx == 0) {
        editorInsertRow(E.cy, "", 0);
    } else {
        erow *row = &E.row[E.cy];
        editorInsertRow(E.cy + 1, &row->chars[E.cx], row->size - E.cx);
        row = &E.row[E.cy];
        row->size = E.cx;
        row->chars[row->size] = '\0';
        row->chars = realloc(row->chars, row->size + 1);
    }
    E.cy++;
    E.cx = 0;
}

void editorDelChar(void)
{
    if (E.cy == E.numrows)
        return;
    if (E.cx == 0 && E.cy == 0)
        return;
    erow *row = &E.row[E.cy];
    if (E.cx > 0) {
        int len = utf8PrevLen(row, E.cx);
        editorRowDelRange(row, E.cx - len, E.cx);
        E.cx -= len;
    } else {
        E.cx = E.row[E.cy - 1].size;
        editorRowAppendString(&E.row[E.cy - 1], row->chars, row->size);
        editorDelRow(E.cy);
        E.cy--;
    }
}
