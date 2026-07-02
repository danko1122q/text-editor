#include "fileio.h"
#include "input.h"
#include "screen.h"
#include "state.h"
#include "terminal.h"

int main(int argc, char *argv[])
{
    enableRawMode();
    initEditor();
    if (argc >= 2)
        editorOpen(argv[1]);

    while (1) {
        editorRefreshScreen();
        editorProcessKeypress();
    }
    return 0;
}
