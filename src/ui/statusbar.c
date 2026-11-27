#include <stdio.h>
#include <string.h>

#include "statusbar.h"
#include "buffer.h"
#include "cursor.h"
#include "editor.h"
#include "viewport.h"
#include "highlight.h"
#include "git.h"
#include "workspace.h"
#include "bookmark.h"
#include "theme.h"
#include "config.h"
#include "buffer_manager.h"
#include "split.h"
#include "teamwork.h"
#include "boost.h"
#include "plan.h"

extern Buffer buffer;
extern Cursor cursor;
extern char *currentFile;
extern GitViewState gitView;

void drawStatusBar(void)
{
    char left[512];
    char right[64];
    char branch[128];
    char gitInfo[160] = "";

    /* ---------------- Git Viewer Mode ---------------- */
    if (gitView.active)
{
    if (gitView.pluginLog)
    {
        snprintf(
            left,
            sizeof(left),
            " Claw v%s | Plugin Log | Esc to return ",
            CLAW_VERSION
        );
    }
    else
    {
        snprintf(
            left,
            sizeof(left),
            " Claw v%s | Git Blame View | Esc to return ",
            CLAW_VERSION
        );
    }

    int visCol = (cursor.y >= 0 && cursor.y < buffer.numRows && buffer.rows)
                     ? viewportVisualCol(&buffer.rows[cursor.y], cursor.x)
                     : cursor.x;

    snprintf(
        right,
        sizeof(right),
        "Ln %d, Col %d",
        cursor.y + 1,
        visCol + 1
    );

    int leftLen = (int)strlen(left);
    int rightLen = (int)strlen(right);

    int maxLeft = viewport.screenCols - rightLen;
    if (maxLeft < 0)
        maxLeft = 0;
    if (leftLen > maxLeft)
    {
        leftLen = maxLeft;
        while (leftLen > 0 && ((unsigned char)left[leftLen] & 0xC0) == 0x80)
            leftLen--;
    }

    int padding = viewport.screenCols - leftLen - rightLen;
    if (padding < 0)
        padding = 0;

    printf("\033[7m");
    printf("%.*s", leftLen, left);

    int padCount = padding;
    while (padding-- > 0)
        putchar(' ');

    int maxRight = viewport.screenCols - leftLen - padCount;
    if (maxRight > 0)
        printf("%.*s", maxRight, right);

    printf("\033[K");
    printf("\033[m");

    return;
}

    /* ---------------- Normal Status Bar ---------------- */

    char *separator = "";
    size_t used = 0;

    left[0] = '\0';

     /*
     * Append optional fields safely. Each field is added only when
     * its corresponding configuration option is enabled.
     */
    #define APPEND_FIELD(...)                                                   \
    do                                                                      \
    {                                                                       \
        char fieldBuf[256];                                                 \
        int fieldLen = snprintf(fieldBuf, sizeof(fieldBuf), __VA_ARGS__);   \
        if (fieldLen < 0)                                                   \
            goto statusbar_done;                                            \
        size_t sepLen = strlen(separator);                                  \
        size_t copyLen = (size_t)fieldLen < sizeof(fieldBuf)                \
                             ? (size_t)fieldLen                             \
                             : sizeof(fieldBuf) - 1;                        \
        if (used + sepLen + copyLen >= sizeof(left))                        \
            goto statusbar_done;                                            \
        memcpy(left + used, separator, sepLen);                             \
        used += sepLen;                                                     \
        memcpy(left + used, fieldBuf, copyLen);                             \
        used += copyLen;                                                    \
        left[used] = '\0';                                                  \
        separator = " | ";                                                  \
    } while (0)

    if (configStatusbarShowVersion())
        APPEND_FIELD("Claw v%s", CLAW_VERSION);

    if (configStatusbarShowWorkspace() && workspaceIsActive())
        APPEND_FIELD("%s", workspaceGetName());

    if (configStatusbarShowFilename())
    {
        APPEND_FIELD("%s%s",
                     currentFile ? currentFile : "[No Name]",
                     buffer.modified ? " [Modified]" : "");
    }
    else if (buffer.modified)
    {
        APPEND_FIELD("[Modified]");
    }

    if (bufferManagerCount() > 1)
        APPEND_FIELD("Buf %d/%d", bufferManagerActiveIndex() + 1, bufferManagerCount());

    if (splitIsActive())
        APPEND_FIELD("Split:%s (Pane %d)", splitGetMode() == SPLIT_HORIZONTAL ? "H" : "V", splitLayout.activePane + 1);

    if (configStatusbarShowLanguage())
        APPEND_FIELD("%s", highlightLanguageName());

    if (configStatusbarShowGit() &&
        gitCurrentBranch(branch, sizeof(branch)))
    {
        if (!currentFile)
        {
            snprintf(gitInfo, sizeof(gitInfo), "Git:%s", branch);
        }
        else if (!gitFileTracked(currentFile))
        {
            snprintf(gitInfo, sizeof(gitInfo), "Git:%s?", branch);
        }
        else if (buffer.modified)
        {
            snprintf(gitInfo, sizeof(gitInfo), "Git:%s*", branch);
        }
        else
        {
            snprintf(gitInfo, sizeof(gitInfo), "Git:%s", branch);
        }

        APPEND_FIELD("%s", gitInfo);
    }

    if (configStatusbarShowBookmarks())
    {
        int bmCount = bookmarkCount();
        if (bmCount > 0)
            APPEND_FIELD("Bm:%d", bmCount);
    }

    if (configStatusbarShowTheme())
        APPEND_FIELD("Theme: %s", themeCurrentName());

    if (configStatusbarShowLineCount())
        APPEND_FIELD("%d Lines", buffer.numRows);

    if (teamworkIsConnected())
        APPEND_FIELD("Team:%s (%d peers)", teamworkGetSessionName(), teamworkPeerCount());

    if (boostIsEnabled())
        APPEND_FIELD("Boost:ON");

    if (planGetGoalCount() > 0)
    {
        char planSummary[32];
        planGetSummaryString(planSummary, sizeof(planSummary));
        APPEND_FIELD("%s", planSummary);
    }

    statusbar_done:
    #undef APPEND_FIELD

    int visCol = (cursor.y >= 0 && cursor.y < buffer.numRows && buffer.rows)
                     ? viewportVisualCol(&buffer.rows[cursor.y], cursor.x)
                     : cursor.x;

    snprintf(
        right,
        sizeof(right),
        "Ln %d, Col %d",
        cursor.y + 1,
        visCol + 1
    );

    int leftLen = (int)strlen(left);
    int rightLen = (int)strlen(right);

    int maxLeft = viewport.screenCols - rightLen;
    if (maxLeft < 0)
        maxLeft = 0;
    if (leftLen > maxLeft)
    {
        leftLen = maxLeft;
        while (leftLen > 0 && ((unsigned char)left[leftLen] & 0xC0) == 0x80)
            leftLen--;
    }

    int padding = viewport.screenCols - leftLen - rightLen;
    if (padding < 0)
        padding = 0;

    printf("\033[7m");
    printf("%.*s", leftLen, left);

    int padCount = padding;
    while (padding-- > 0)
        putchar(' ');

    int maxRight = viewport.screenCols - leftLen - padCount;
    if (maxRight > 0)
        printf("%.*s", maxRight, right);

    printf("\033[K");
    printf("\033[m");
}