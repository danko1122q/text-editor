#ifndef UTF8_H
#define UTF8_H

#include "config.h"

int utf8SeqLen(unsigned char c);
int utf8PrevLen(erow *row, int cx);
int rowCxToCol(erow *row, int cx);
int rowColToCx(erow *row, int col);

#endif
