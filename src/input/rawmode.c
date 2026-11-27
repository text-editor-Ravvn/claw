#include <termios.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include "rawmode.h"

static struct termios original;
static int rawModeEnabled = 0;
static int atexitRegistered = 0;
static volatile sig_atomic_t resizePending = 0;

static void restoreTerminalUnsafe(void)
{
    /* Disable bracketed paste, disable modifyOtherKeys, show cursor. */
    const char seq[] = "\033[?2004l\033[>4;0m\033[?25h";
    ssize_t unused = write(STDOUT_FILENO, seq, sizeof(seq) - 1);
    (void)unused;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original);
    rawModeEnabled = 0;
}

static void handleFatalSignal(int sig)
{
    if (rawModeEnabled)
        restoreTerminalUnsafe();
    signal(sig, SIG_DFL);
    raise(sig);
}

static void handleWinchSignal(int sig)
{
    (void)sig;
    resizePending = 1;
}

int rawModeResizePending(void)
{
    if (resizePending)
    {
        resizePending = 0;
        return 1;
    }
    return 0;
}

static void installSignalHandlers(void)
{
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sa.sa_handler = handleFatalSignal;
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGHUP, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);

    /* Do not set SA_RESTART so read()/select() wakes up on resize. */
    sa.sa_handler = handleWinchSignal;
    sigaction(SIGWINCH, &sa, NULL);
}

static void restoreSignalHandlers(void)
{
    signal(SIGTERM, SIG_DFL);
    signal(SIGHUP, SIG_DFL);
    signal(SIGINT, SIG_DFL);
    signal(SIGSEGV, SIG_DFL);
    signal(SIGABRT, SIG_DFL);
    signal(SIGWINCH, SIG_DFL);
}

void disableRawMode(void)
{
    /* Restore cooked terminal behavior before the process leaves. */
    if (rawModeEnabled)
    {
        restoreTerminalUnsafe();
        restoreSignalHandlers();
    }
}

void enableRawMode(void)
{
    if (rawModeEnabled)
        return;

    /* Configure stdin for immediate, non-echoed character input. */
    if (tcgetattr(STDIN_FILENO, &original) == -1)
        return;

    if (!atexitRegistered)
    {
        atexit(disableRawMode);
        atexitRegistered = 1;
    }

    struct termios raw = original;

    raw.c_iflag &= ~(IXON | ICRNL | BRKINT | INPCK | ISTRIP);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == 0)
    {
        rawModeEnabled = 1;
        installSignalHandlers();
        /* Enable bracketed paste mode and xterm modifyOtherKeys level 2. */
        const char seq[] = "\033[?2004h\033[>4;2m";
        ssize_t unused = write(STDOUT_FILENO, seq, sizeof(seq) - 1);
        (void)unused;
    }
}
