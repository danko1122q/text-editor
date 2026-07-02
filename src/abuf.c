#include "abuf.h"

#include <stdlib.h>
#include <string.h>

void abAppend(struct abuf *ab, const char *s, int len)
{
    char *n = realloc(ab->b, ab->len + len);
    if (!n)
        return;
    memcpy(&n[ab->len], s, len);
    ab->b = n;
    ab->len += len;
}

void abFree(struct abuf *ab)
{
    free(ab->b);
}
