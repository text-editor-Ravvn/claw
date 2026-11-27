#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include "editor.h"
#include "config.h"
#include "fileio.h"
#include "highlight.h"
#include "recent.h"
#include "buffer_manager.h"
#include "viewport.h"

static void maybeShowGraphicalSplash(const char *argv0)
{
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
        return;
    if (getenv("CLAW_GRAPHICAL_SPLASH_SHOWN") != NULL || getenv("CLAW_NO_GUI_SPLASH") != NULL)
        return;

    /* Respect user showWelcome=false setting before launching GUI window. */
    configInit();
    configLoad("config/default.conf");
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    char confPath[512];
    int confLoaded = 0;
    if (xdg && xdg[0] != '\0')
    {
        snprintf(confPath, sizeof(confPath), "%s/claw/claw.conf", xdg);
        confLoaded = configLoad(confPath);
    }
    if (!confLoaded && home && home[0] != '\0')
    {
        snprintf(confPath, sizeof(confPath), "%s/.config/claw/claw.conf", home);
        confLoaded = configLoad(confPath);
    }
    if (!confLoaded)
        configLoad("config/claw.conf");
    if (!configShowWelcome())
        return;

    char scriptPath[1024] = "";
    if (access("tools/launch_splash.sh", X_OK) == 0 || access("tools/launch_splash.sh", R_OK) == 0)
    {
        snprintf(scriptPath, sizeof(scriptPath), "%s", "tools/launch_splash.sh");
    }
    else if (access("../tools/launch_splash.sh", R_OK) == 0)
    {
        snprintf(scriptPath, sizeof(scriptPath), "%s", "../tools/launch_splash.sh");
    }
    else if (argv0)
    {
        const char *slash = strrchr(argv0, '/');
        if (slash)
        {
            size_t dirLen = (size_t)(slash - argv0);
            if (dirLen > 0 && dirLen + 32 < sizeof(scriptPath))
            {
                snprintf(scriptPath, sizeof(scriptPath), "%.*s/tools/launch_splash.sh", (int)dirLen, argv0);
                if (access(scriptPath, R_OK) != 0)
                    scriptPath[0] = '\0';
            }
        }
    }

    if (scriptPath[0] == '\0')
        return;

    pid_t pid = fork();
    if (pid == 0)
    {
        execlp("bash", "bash", scriptPath, (char *)NULL);
        _exit(127);
    }
    if (pid > 0)
    {
        int status = 0;
        if (waitpid(pid, &status, 0) > 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0)
            setenv("CLAW_GRAPHICAL_SPLASH_SHOWN", "1", 1);
    }
}

static void printUsage(const char *prog)
{
    printf("Claw Terminal Editor & IDE v%s\n", CLAW_VERSION);
    printf("Usage: %s [options] [+line] [file ...]\n\n", prog ? prog : "claw");
    printf("Options:\n");
    printf("  -h, --help       Show this help message and exit\n");
    printf("  -v, --version    Show version information and exit\n");
    printf("  +N               Jump to line N in the first opened file\n");
}

int main(int argc, char *argv[])
{
    int targetLine = 0;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            printUsage(argv[0]);
            return 0;
        }
        if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-v") == 0)
        {
            printf("claw %s\n", CLAW_VERSION);
            return 0;
        }
    }

    if (argc == 1)
        maybeShowGraphicalSplash(argv[0]);

    /* Initialize the terminal and begin with an empty editable buffer. */
    editorInit();

    if (argc > 1)
    {
        int firstOpened = -1;
        int failedCount = 0;
        int limitHit = 0;

        for (int i = 1; i < argc; i++)
        {
            if (argv[i][0] == '+' && argv[i][1] >= '0' && argv[i][1] <= '9')
            {
                targetLine = atoi(argv[i] + 1);
                continue;
            }

            if (bufferManagerCount() >= BUFFER_MAX_COUNT)
            {
                limitHit = 1;
                failedCount++;
                continue;
            }

            int idx = bufferManagerOpen(argv[i]);
            if (idx < 0)
            {
                failedCount++;
            }
            else
            {
                if (firstOpened < 0)
                    firstOpened = idx;
                recentAddFile(argv[i]);
            }
        }

        if (firstOpened >= 0)
        {
            bufferManagerSwitchTo(firstOpened);
            highlightInit();
            if (targetLine > 0 && buffer.numRows > 0)
            {
                int lineIdx = targetLine - 1;
                if (lineIdx >= buffer.numRows)
                    lineIdx = buffer.numRows - 1;
                cursor.y = lineIdx;
                cursor.x = 0;
                scrollEditor();
            }
        }

        if (limitHit)
        {
            editorSetStatusMessage("Opened max 32 files; remaining arguments skipped");
        }
        else if (failedCount > 0)
        {
            editorSetStatusMessage("Could not open one or more requested files");
        }
    }

    /* The editor owns terminal input until the command loop returns. */
    editorRun();
    editorShutdown();

    return 0;
}