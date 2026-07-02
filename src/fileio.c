#define _POSIX_C_SOURCE 200809L
#include "fileio.h"

#include "config.h"
#include "row.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void editorOpen(const char *filename)
{
    free(E.filename);
    E.filename = strdup(filename);
    E.crlf = 0;
    E.trailing_newline = 1;
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        E.dirty = 0;
        return;
    }
    char *line = NULL;
    size_t cap = 0;
    ssize_t len;
    int first = 1;
    while ((len = getline(&line, &cap, fp)) != -1) {
        int had_nl = (len > 0 && line[len - 1] == '\n');
        ssize_t striplen = len;
        if (had_nl)
            striplen--;
        int had_cr = (striplen > 0 && line[striplen - 1] == '\r');
        if (had_cr)
            striplen--;
        if (first) {
            E.crlf = had_cr;
            first = 0;
        }
        E.trailing_newline = had_nl;
        editorInsertRow(E.numrows, line, (size_t)striplen);
    }
    free(line);
    fclose(fp);
    E.dirty = 0;
}

int editorSave(void)
{
    if (!E.filename)
        return 0;
    FILE *fp = fopen(E.filename, "w");
    if (!fp) {
        editorSetStatusMessage("Error: could not save \"%s\" (%s)", E.filename, strerror(errno));
        return 0;
    }
    for (int i = 0; i < E.numrows; i++) {
        fwrite(E.row[i].chars, 1, (size_t)E.row[i].size, fp);
        int isLast = (i == E.numrows - 1);
        if (!isLast || E.trailing_newline) {
            if (E.crlf)
                fputc('\r', fp);
            fputc('\n', fp);
        }
    }
    int failed = ferror(fp);
    if (fclose(fp) != 0)
        failed = 1;
    if (failed) {
        editorSetStatusMessage("Error: failed writing \"%s\" (%s)", E.filename, strerror(errno));
        return 0;
    }
    E.dirty = 0;
    editorSetStatusMessage("Saved \"%s\"", E.filename);
    return 1;
}
