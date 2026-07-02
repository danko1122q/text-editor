#include "selection.h"

#include "config.h"
#include "row.h"

#include <stdlib.h>

int posCmp(int y1, int x1, int y2, int x2)
{
    if (y1 != y2)
        return y1 < y2 ? -1 : 1;
    if (x1 != x2)
        return x1 < x2 ? -1 : 1;
    return 0;
}

void selRange(int *sy, int *sx, int *ey, int *ex)
{
    if (posCmp(E.say, E.sax, E.cy, E.cx) <= 0) {
        *sy = E.say;
        *sx = E.sax;
        *ey = E.cy;
        *ex = E.cx;
    } else {
        *sy = E.cy;
        *sx = E.cx;
        *ey = E.say;
        *ex = E.sax;
    }
}

void editorDeleteSelection(void)
{
    if (!E.sel_active)
        return;
    int sy, sx, ey, ex;
    selRange(&sy, &sx, &ey, &ex);
    if (sy == ey) {
        editorRowDelRange(&E.row[sy], sx, ex);
    } else {
        E.row[sy].size = sx;
        E.row[sy].chars[sx] = '\0';
        E.row[sy].chars = realloc(E.row[sy].chars, sx + 1);
        editorRowAppendString(&E.row[sy], &E.row[ey].chars[ex], E.row[ey].size - ex);
        for (int i = ey; i > sy; i--)
            editorDelRow(i);
    }
    E.cy = sy;
    E.cx = sx;
    E.sel_active = 0;
    E.dirty++;
}
