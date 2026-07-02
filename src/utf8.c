#include "utf8.h"

static int isCont(unsigned char c)
{
    return (c & 0xC0) == 0x80;
}

int utf8SeqLen(unsigned char c)
{
    if ((c & 0x80) == 0x00)
        return 1;
    if ((c & 0xE0) == 0xC0)
        return 2;
    if ((c & 0xF0) == 0xE0)
        return 3;
    if ((c & 0xF8) == 0xF0)
        return 4;
    return 1;
}

int utf8PrevLen(erow *row, int cx)
{
    if (cx <= 0)
        return 0;
    int i = cx - 1;
    while (i > 0 && isCont((unsigned char)row->chars[i]))
        i--;
    return cx - i;
}

int rowCxToCol(erow *row, int cx)
{
    int col = 0, i = 0;
    while (i < cx && i < row->size) {
        i += utf8SeqLen((unsigned char)row->chars[i]);
        col++;
    }
    return col;
}

int rowColToCx(erow *row, int col)
{
    int c = 0, i = 0;
    while (c < col && i < row->size) {
        i += utf8SeqLen((unsigned char)row->chars[i]);
        c++;
    }
    return i;
}
