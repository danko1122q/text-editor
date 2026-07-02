#define _POSIX_C_SOURCE 200809L
#include "terminal.h"

#include "config.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

static volatile sig_atomic_t winch_flag = 0;

static void handleWinch(int sig)
{
    (void)sig;
    winch_flag = 1;
}

void die(const char *s)
{
    ssize_t r = write(STDOUT_FILENO, "\x1b[2J\x1b[H", 7);
    (void)r;
    perror(s);
    exit(1);
}

void disableRawMode(void)
{
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &E.orig_termios);
}

void enableRawMode(void)
{
    if (tcgetattr(STDIN_FILENO, &E.orig_termios) == -1)
        die("tcgetattr");
    atexit(disableRawMode);
    struct termios raw = E.orig_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 1;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
        die("tcsetattr");

    struct sigaction sa;
    sa.sa_handler = handleWinch;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGWINCH, &sa, NULL);
}

static const int ARROW_MAP[4] = {ARROW_UP, ARROW_DOWN, ARROW_RIGHT, ARROW_LEFT};
static const int CTRL_ARROW_MAP[4] = {CTRL_ARROW_UP, CTRL_ARROW_DOWN, CTRL_ARROW_RIGHT,
                                      CTRL_ARROW_LEFT};
static const int SHIFT_ARROW_MAP[4] = {SHIFT_ARROW_UP, SHIFT_ARROW_DOWN, SHIFT_ARROW_RIGHT,
                                       SHIFT_ARROW_LEFT};

int editorReadKey(void)
{
    int nread;
    char c;
    while ((nread = read(STDIN_FILENO, &c, 1)) != 1) {
        if (nread == -1 && errno != EAGAIN && errno != EINTR)
            die("read");
        if (winch_flag) {
            winch_flag = 0;
            return WINDOW_RESIZE;
        }
    }

    if (c != '\x1b')
        return (unsigned char)c;

    char seq[16];
    if (read(STDIN_FILENO, &seq[0], 1) != 1)
        return '\x1b';

    if (seq[0] == 'O') {
        if (read(STDIN_FILENO, &seq[1], 1) != 1)
            return '\x1b';
        if (seq[1] == 'H')
            return HOME_KEY;
        if (seq[1] == 'F')
            return END_KEY;
        return '\x1b';
    }
    if (seq[0] != '[')
        return '\x1b';
    if (read(STDIN_FILENO, &seq[1], 1) != 1)
        return '\x1b';

    if (seq[1] == 'H')
        return HOME_KEY;
    if (seq[1] == 'F')
        return END_KEY;
    if (seq[1] >= 'A' && seq[1] <= 'D')
        return ARROW_MAP[seq[1] - 'A'];
    if (seq[1] < '0' || seq[1] > '9')
        return '\x1b';

    int n = 0, i = 1;
    while (i < 15 && seq[i] >= '0' && seq[i] <= '9') {
        n = n * 10 + (seq[i] - '0');
        if (read(STDIN_FILENO, &seq[++i], 1) != 1)
            return '\x1b';
    }

    if (seq[i] == '~') {
        switch (n) {
        case 1:
        case 7:
            return HOME_KEY;
        case 4:
        case 8:
            return END_KEY;
        case 5:
            return PAGE_UP;
        case 6:
            return PAGE_DOWN;
        }
        return '\x1b';
    }

    if (seq[i] == ';') {
        if (read(STDIN_FILENO, &seq[++i], 1) != 1)
            return '\x1b';
        int mod = seq[i] - '0';
        if (read(STDIN_FILENO, &seq[++i], 1) != 1)
            return '\x1b';
        char dir = seq[i];
        if (dir < 'A' || dir > 'D')
            return '\x1b';
        int idx = dir - 'A';
        if (mod == 5)
            return CTRL_ARROW_MAP[idx];
        if (mod == 2)
            return SHIFT_ARROW_MAP[idx];
        return ARROW_MAP[idx];
    }

    return '\x1b';
}

int getWindowSize(int *rows, int *cols)
{
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0)
        return -1;
    *cols = ws.ws_col;
    *rows = ws.ws_row;
    return 0;
}
