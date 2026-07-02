#include "undo.h"

#include "config.h"
#include "row.h"

#include <stdlib.h>
#include <string.h>

#define UNDO_LIMIT 500

typedef struct {
    int startRow;
    int oldCount;
    char **oldRows;
    int newCount;
    int cy, cx;
} Snap;

static Snap *uStk = NULL, *rStk = NULL;
static int uN = 0, rN = 0, uCap = 0, rCap = 0;

static Snap pending;
static int pending_active = 0;
static int pending_numrows_before = 0;

static char **captureRows(int startRow, int count)
{
    if (count <= 0)
        return NULL;
    char **rows = malloc(sizeof(char *) * (size_t)count);
    for (int i = 0; i < count; i++) {
        erow *r = &E.row[startRow + i];
        rows[i] = malloc((size_t)r->size + 1);
        memcpy(rows[i], r->chars, (size_t)r->size);
        rows[i][r->size] = '\0';
    }
    return rows;
}

static void freeRows(char **rows, int count)
{
    if (!rows)
        return;
    for (int i = 0; i < count; i++)
        free(rows[i]);
    free(rows);
}

static void evictOldestIfNeeded(Snap **stk, int *n)
{
    if (*n > UNDO_LIMIT) {
        freeRows((*stk)[0].oldRows, (*stk)[0].oldCount);
        memmove(&(*stk)[0], &(*stk)[1], sizeof(Snap) * (size_t)(*n - 1));
        (*n)--;
    }
}

static void pushSnap(Snap **stk, int *n, int *cap, Snap s)
{
    if (*n == *cap) {
        *cap = *cap ? *cap * 2 : 16;
        *stk = realloc(*stk, sizeof(Snap) * (size_t)*cap);
    }
    (*stk)[*n] = s;
    (*n)++;
    evictOldestIfNeeded(stk, n);
}

static void clearRedo(void)
{
    for (int i = 0; i < rN; i++)
        freeRows(rStk[i].oldRows, rStk[i].oldCount);
    rN = 0;
}

void editorSnapshotPush(int startRow, int oldCount)
{
    if (pending_active)
        return;
    pending.startRow = startRow;
    pending.oldCount = oldCount;
    pending.oldRows = captureRows(startRow, oldCount);
    pending.cy = E.cy;
    pending.cx = E.cx;
    pending_numrows_before = E.numrows;
    pending_active = 1;
}

void editorSnapshotFinish(void)
{
    if (!pending_active)
        return;
    pending.newCount = E.numrows - pending_numrows_before + pending.oldCount;
    pushSnap(&uStk, &uN, &uCap, pending);
    pending_active = 0;
    clearRedo();
}

static void replaceRows(int startRow, int removeCount, char **insertRows, int insertCount)
{
    for (int i = 0; i < removeCount; i++)
        editorDelRow(startRow);
    for (int i = 0; i < insertCount; i++) {
        const char *text = insertRows ? insertRows[i] : "";
        editorInsertRow(startRow + i, text, strlen(text));
    }
}

void editorUndo(void)
{
    if (uN == 0)
        return;
    Snap s = uStk[--uN];

    Snap r;
    r.startRow = s.startRow;
    r.oldCount = s.newCount;
    r.oldRows = captureRows(s.startRow, s.newCount);
    r.cy = E.cy;
    r.cx = E.cx;
    r.newCount = s.oldCount;
    pushSnap(&rStk, &rN, &rCap, r);

    replaceRows(s.startRow, s.newCount, s.oldRows, s.oldCount);
    E.cy = s.cy;
    E.cx = s.cx;
    E.sel_active = 0;
    E.dirty++;

    freeRows(s.oldRows, s.oldCount);
}

void editorRedo(void)
{
    if (rN == 0)
        return;
    Snap s = rStk[--rN];

    Snap u;
    u.startRow = s.startRow;
    u.oldCount = s.newCount;
    u.oldRows = captureRows(s.startRow, s.newCount);
    u.cy = E.cy;
    u.cx = E.cx;
    u.newCount = s.oldCount;
    pushSnap(&uStk, &uN, &uCap, u);

    replaceRows(s.startRow, s.newCount, s.oldRows, s.oldCount);
    E.cy = s.cy;
    E.cx = s.cx;
    E.sel_active = 0;
    E.dirty++;

    freeRows(s.oldRows, s.oldCount);
}
