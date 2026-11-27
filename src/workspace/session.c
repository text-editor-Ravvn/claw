#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "session.h"
#include "workspace.h"
#include "editor.h"
#include "cursor.h"
#include "viewport.h"
#include "fileio.h"
#include "buffer.h"
#include "recent.h"
#include "utils.h"

EditorSession currentSession = {0};
extern char *currentFile;

__attribute__((weak)) void bufferManagerSyncFromGlobal(void)
{
}

static void getDefaultSessionPath(char *outPath, size_t outSize)
{
    if (workspaceIsActive())
    {
        const char *root = workspaceGetRoot();
        if (root)
        {
            char clawDir[SESSION_PATH_MAX];
            snprintf(clawDir, sizeof(clawDir), "%s/.claw", root);
#ifdef _WIN32
            mkdir(clawDir);
#else
            mkdir(clawDir, 0755);
#endif
            snprintf(outPath, outSize, "%s/.claw/session.claw", root);
            return;
        }
    }

    const char *xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && strlen(xdg) > 0)
    {
        char clawDir[SESSION_PATH_MAX];
        snprintf(clawDir, sizeof(clawDir), "%s/claw", xdg);
#ifdef _WIN32
        mkdir(clawDir);
#else
        mkdir(clawDir, 0755);
#endif
        snprintf(outPath, outSize, "%s/claw/session.claw", xdg);
        return;
    }

    const char *home = getenv("HOME");
    if (home && strlen(home) > 0)
    {
        char clawDir[SESSION_PATH_MAX];
        snprintf(clawDir, sizeof(clawDir), "%s/.config", home);
#ifdef _WIN32
        mkdir(clawDir);
#else
        mkdir(clawDir, 0755);
#endif
        snprintf(clawDir, sizeof(clawDir), "%s/.config/claw", home);
#ifdef _WIN32
        mkdir(clawDir);
#else
        mkdir(clawDir, 0755);
#endif
        snprintf(outPath, outSize, "%s/.config/claw/session.claw", home);
        return;
    }

    snprintf(outPath, outSize, "config/session.claw");
}

int sessionSave(const char *path)
{
    if (!path || !*path)
        return 0;

    bufferManagerSyncFromGlobal();

    FILE *fp = fopen(path, "w");
    if (!fp)
        return 0;

    const char *root = workspaceGetRoot();
    fprintf(fp, "# Claw Editor Session\n");
    fprintf(fp, "workspace=%s\n", root ? root : "");
    fprintf(fp, "file=%s\n", currentFile ? currentFile : "");
    fprintf(fp, "cursor_x=%d\n", cursor.x);
    fprintf(fp, "cursor_y=%d\n", cursor.y);
    fprintf(fp, "row_offset=%d\n", viewport.rowOffset);
    fprintf(fp, "col_offset=%d\n", viewport.colOffset);

    fclose(fp);

    /* Synchronize in-memory session object */
    snprintf(currentSession.workspaceRoot, sizeof(currentSession.workspaceRoot), "%s", root ? root : "");
    snprintf(currentSession.activeFile, sizeof(currentSession.activeFile), "%s", currentFile ? currentFile : "");
    currentSession.cursorX = cursor.x;
    currentSession.cursorY = cursor.y;
    currentSession.rowOffset = viewport.rowOffset;
    currentSession.colOffset = viewport.colOffset;
    currentSession.valid = 1;

    return 1;
}

int sessionRestore(const char *path)
{
    if (!path || !*path)
        return 0;

    FILE *fp = fopen(path, "r");
    if (!fp)
        return 0;

    char line[SESSION_PATH_MAX];
    char wsPath[SESSION_PATH_MAX] = "";
    char filePath[SESSION_PATH_MAX] = "";
    int curX = 0, curY = 0, rowOff = 0, colOff = 0;

    while (fgets(line, sizeof(line), fp))
    {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0' || line[0] == '#')
            continue;

        char *equals = strchr(line, '=');
        if (!equals)
            continue;

        *equals = '\0';
        char *key = trimWhitespace(line);
        char *val = equals + 1;

        if (strcmp(key, "workspace") == 0)
        {
            snprintf(wsPath, sizeof(wsPath), "%s", val);
        }
        else if (strcmp(key, "file") == 0)
        {
            snprintf(filePath, sizeof(filePath), "%s", val);
        }
        else if (strcmp(key, "cursor_x") == 0)
        {
            curX = atoi(val);
        }
        else if (strcmp(key, "cursor_y") == 0)
        {
            curY = atoi(val);
        }
        else if (strcmp(key, "row_offset") == 0)
        {
            rowOff = atoi(val);
        }
        else if (strcmp(key, "col_offset") == 0)
        {
            colOff = atoi(val);
        }
    }

    fclose(fp);

    if (rowOff < 0)
        rowOff = 0;
    if (colOff < 0)
        colOff = 0;

    if (strlen(wsPath) > 0)
    {
        workspaceOpen(wsPath);
    }

    if (strlen(filePath) == 0)
    {
        viewport.rowOffset = rowOff;
        viewport.colOffset = colOff;
        snprintf(currentSession.workspaceRoot, sizeof(currentSession.workspaceRoot), "%s", wsPath);
        currentSession.activeFile[0] = '\0';
        currentSession.cursorX = 0;
        currentSession.cursorY = 0;
        currentSession.rowOffset = viewport.rowOffset;
        currentSession.colOffset = viewport.colOffset;
        currentSession.valid = 1;
        return 1;
    }

    if (openFile(filePath))
        {
            if (currentFile)
                free(currentFile);
            currentFile = strdup(filePath);

            if (curY >= buffer.numRows)
                curY = buffer.numRows - 1;
            if (curY < 0)
                curY = 0;
            cursor.y = curY;

            int rowLen = (curY < buffer.numRows) ? buffer.rows[curY].size : 0;
            if (curX > rowLen)
                curX = rowLen;
            if (curX < 0)
                curX = 0;
            cursor.x = curX;

            viewport.rowOffset = rowOff;
            viewport.colOffset = colOff;

            bufferManagerSyncFromGlobal();
            recentAddFile(filePath);

            /* Synchronize in-memory session object */
            snprintf(currentSession.workspaceRoot, sizeof(currentSession.workspaceRoot), "%s", wsPath);
            snprintf(currentSession.activeFile, sizeof(currentSession.activeFile), "%s", filePath);
            currentSession.cursorX = cursor.x;
            currentSession.cursorY = cursor.y;
            currentSession.rowOffset = viewport.rowOffset;
            currentSession.colOffset = viewport.colOffset;
            currentSession.valid = 1;

            return 1;
    }

    return 0;
}

int sessionAutoSave(void)
{
    char defPath[SESSION_PATH_MAX];
    getDefaultSessionPath(defPath, sizeof(defPath));
    if (sessionSave(defPath))
        return 1;
    return sessionSave("config/session.claw");
}

int sessionAutoRestore(void)
{
    char defPath[SESSION_PATH_MAX];
    getDefaultSessionPath(defPath, sizeof(defPath));
    if (sessionRestore(defPath))
        return 1;
    return sessionRestore("config/session.claw");
}

void sessionInit(void)
{
    memset(&currentSession, 0, sizeof(currentSession));
}
