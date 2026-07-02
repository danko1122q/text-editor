#ifndef ROW_H
#define ROW_H

#include "config.h"

#include <stddef.h>

void editorInsertRow(int at, const char *s, size_t len);
void editorFreeRow(erow *row);
void editorDelRow(int at);

void editorRowAppendString(erow *row, const char *s, size_t len);
void editorRowDelRange(erow *row, int from, int to);

#endif
