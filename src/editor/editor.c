#include <stdlib.h>
#include <stdio.h>
#include "editor.h"
#include "input.h"
#include "render.h"
#include "cursor.h"
#include "rawmode.h"
#include "buffer.h"
#include "fileio.h"
#include "statusbar.h"
#include "viewport.h"
#include "search.h"
#include <string.h>
#include "history.h"
#include "config.h"
#include "keymap.h"
#include "command.h"
#include "highlight.h"
#include "git.h"
#include "plugin.h"
#include "plugin_api.h"
#include "plugin_commands.h"
#include "brackets.h"
#include "indent.h"
#include "workspace.h"
#include "recent.h"
#include "session.h"
#include "bookmark.h"
#include "explorer.h"
#include "file_switcher.h"
#include "theme.h"
#include "layout.h"
#include "project.h"
#include "buffer_manager.h"
#include "split.h"
#include "terminal.h"
#include "symbols.h"
#include "lsp.h"
#include "dap.h"
#include "remote.h"
#include "templates.h"
#include "marketplace.h"
#include "package.h"
#include "swarm.h"
#include "teamwork.h"
#include "plan.h"
#include "boost.h"
#include "os.h"

char *currentFile = NULL;
static char statusMessage[128] = "";
static int quitRequested = 0;

SavePrompt savePrompt = {0};
GotoLinePrompt gotoPrompt = {0};
GitViewState gitView = {0};
PluginManagerState pluginManager = {0};

void openSavePrompt(void)
{
    savePrompt.active = 1;
    savePrompt.length = 0;
    savePrompt.filename[0] = '\0';
    editorSetStatusMessage("");
}

void closeSavePrompt(void)
{
    savePrompt.active = 0;
}

void openGotoPrompt(void)
{
    gotoPrompt.active = 1;
    gotoPrompt.length = 0;
    gotoPrompt.input[0] = '\0';
    editorSetStatusMessage("");
}

void closeGotoPrompt(void)
{
    gotoPrompt.active = 0;
}

void performGotoLine(void)
{
    if (gotoPrompt.length == 0 || buffer.numRows <= 0)
        return;

    const char *str = gotoPrompt.input;
    if (*str == ':')
        str++;

    int line = 1;
    int col = 1;
    if (sscanf(str, "%d:%d", &line, &col) < 1)
        return;

    if (line < 1)
        line = 1;
    if (line > buffer.numRows)
        line = buffer.numRows;

    cursor.y = line - 1;

    int rowLen = (cursor.y < buffer.numRows) ? buffer.rows[cursor.y].size : 0;
    if (col < 1)
        col = 1;
    if (col - 1 > rowLen)
        col = rowLen + 1;

    cursor.x = col - 1;

    int viewRows = (splitIsActive() && splitGetActivePane())
                       ? splitGetActivePane()->height
                       : viewport.screenRows;
    viewport.rowOffset = cursor.y - (viewRows / 2);
    if (viewport.rowOffset < 0)
        viewport.rowOffset = 0;

    char statusBuf[64];
    snprintf(statusBuf, sizeof(statusBuf), "Jumped to line %d, col %d", cursor.y + 1, cursor.x + 1);
    editorSetStatusMessage(statusBuf);
}

void editorInit(void)
{
    /* Raw mode must be active before the first screen refresh or key read. */
    enableRawMode();
    printf("\033[2 q");

    pluginInit();

    pluginLoadAll();

    pluginTriggerEvent(
    PLUGIN_EVENT_STARTUP
    );

    /* Load configuration before anything that reads settings.
       Order: compiled-in defaults → bundled defaults → user config.
       User config is searched at XDG_CONFIG_HOME/claw/claw.conf first
       (typically ~/.config/claw/claw.conf), then falls back to the
       relative config/ directory for development convenience. */
    configInit();
    themeInit();
    themeSet(THEME_DEFAULT);
    configLoad("config/default.conf");


    {
        char candidatePath[512] = "";
        char savePath[512] = "";
        int loaded = 0;

        const char *xdg = getenv("XDG_CONFIG_HOME");
        const char *home = getenv("HOME");

        /* Prefer the XDG configuration directory. */
        if (xdg && xdg[0] != '\0')
        {
            snprintf(candidatePath, sizeof(candidatePath),
                     "%s/claw/claw.conf", xdg);
            loaded = configLoad(candidatePath);

            if (loaded)
                snprintf(savePath, sizeof(savePath), "%s", candidatePath);
        }

        /* Fall back to the standard home configuration directory. */
        if (!loaded && home && home[0] != '\0')
        {
            snprintf(candidatePath, sizeof(candidatePath),
                     "%s/.config/claw/claw.conf", home);
            loaded = configLoad(candidatePath);

            if (loaded)
                snprintf(savePath, sizeof(savePath), "%s", candidatePath);
        }

        /*
         * If no user config exists, choose a destination for future
         * saves without modifying the bundled configuration files.
         */
        if (!loaded)
        {
            if (xdg && xdg[0] != '\0')
                snprintf(savePath, sizeof(savePath),
                         "%s/claw/claw.conf", xdg);
            else if (home && home[0] != '\0')
                snprintf(savePath, sizeof(savePath),
                         "%s/.config/claw/claw.conf", home);
        }

        configSetUserPath(savePath);

        /* Keep the development fallback for loading. */
        if (!loaded)
            configLoad("config/claw.conf");
    }

    workspaceInit();
    workspaceLoadConfig();

    layoutInit();
    /* Set up key bindings from defaults, then overlay the chosen keymap. */
    keymapInit();

    const char *mapName = configKeymapName();

    if (mapName && strlen(mapName) > 0)
    {
        char keymapPath[256];

        snprintf(keymapPath, sizeof(keymapPath),
                 "keymaps/%s.conf", mapName);

        keymapLoad(keymapPath);
    }

    if (workspaceIsActive())
    {
        char wsKeymap[1024];
        snprintf(wsKeymap, sizeof(wsKeymap), "%s/.claw/keymap.conf", workspaceGetRoot());
        keymapLoad(wsKeymap);
    }

    bufferInit();
    bufferManagerInit();
    historyInit();
    highlightInit();
    viewportInit();
    projectInit();
    recentInit();
    bookmarkInit();
    sessionInit();
    splitInit();
    terminalInit();
    symbolsInit();
    lspInit();
    dapInit();
    remoteInit();
    templatesInit();
    marketplaceInit();
    swarmInit();
    teamworkInit();
    planInit();
    planLoad(".claw/goals.conf");
    boostInit();
    osInit();

    if (workspaceIsActive())
    {
        recentAddWorkspace(workspaceGetRoot());
    }

    if (currentFile)
    {
        recentAddFile(currentFile);
        bufferManagerOpen(currentFile);
    }

    gitRefreshStatus(currentFile);
}


StatusBarSettingsMenu statusBarSettingsMenu = {0};
LayoutSettingsMenu layoutSettingsMenu = {0};
ThemeMakerMenu themeMakerMenu = {0};
ThemeManagerMenu themeManagerMenu = {0};

static const char *statusBarOptionNames[STATUSBAR_OPTION_COUNT] = {
    "CLAW version",
    "Workspace name",
    "File name",
    "Programming language",
    "Git branch/status",
    "Bookmark count",
    "Theme name",
    "Total line count"
};

static void loadStatusBarValues(int values[])
{
    values[0] = !!configStatusbarShowVersion();
    values[1] = !!configStatusbarShowWorkspace();
    values[2] = !!configStatusbarShowFilename();
    values[3] = !!configStatusbarShowLanguage();
    values[4] = !!configStatusbarShowGit();
    values[5] = !!configStatusbarShowBookmarks();
    values[6] = !!configStatusbarShowTheme();
    values[7] = !!configStatusbarShowLineCount();
}

void openStatusBarSettings(void)
{
    loadStatusBarValues(statusBarSettingsMenu.values);

    for (int i = 0; i < STATUSBAR_OPTION_COUNT; i++)
        statusBarSettingsMenu.original[i] =
            statusBarSettingsMenu.values[i];

    statusBarSettingsMenu.selected = 0;
    statusBarSettingsMenu.active = 1;

    editorSetStatusMessage("");
}

void closeStatusBarSettings(void)
{
    statusBarSettingsMenu.active = 0;
    renderForceClear();
}

int saveStatusBarSettings(void)
{
    return configSaveStatusBarSettings(
        statusBarSettingsMenu.values,
        STATUSBAR_OPTION_COUNT
    );
}

void drawStatusBarSettings(void)
{
    int rows = viewport.screenRows;
    int cols = viewport.screenCols;

    int panelWidth = cols - 4;
    if (panelWidth > 64)
        panelWidth = 64;
    if (panelWidth < 36)
        panelWidth = cols;

    if (panelWidth > cols)
        panelWidth = cols;

    int left = (cols - panelWidth) / 2;
    if (left < 0)
        left = 0;

    /* Absolute cursor positioning: ESC[row;columnH */
    printf("\033[2J");

    int row = 1;

    /* Top border */
    printf("\033[%d;%dH+", row++, left + 1);
    for (int i = 0; i < panelWidth - 2; i++)
        putchar('-');
    putchar('+');

    /* Title */
    printf("\033[%d;%dH|", row, left + 1);
    const char *title = "STATUS BAR SETTINGS";
    int titleCol = left + (panelWidth - (int)strlen(title)) / 2 + 1;
    printf("\033[%d;%dH%s", row++, titleCol, title);
    printf("\033[%d;%dH|", row - 1, left + panelWidth);

    /* Divider */
    printf("\033[%d;%dH+", row, left + 1);
    for (int i = 0; i < panelWidth - 2; i++)
        putchar('-');
    putchar('+');
    row += 2;

    printf("\033[%d;%dHChoose which fields to display:", row++, left + 2);
    row++;

    for (int i = 0; i < STATUSBAR_OPTION_COUNT; i++)
    {
        char line[128];

        snprintf(line, sizeof(line), "[%c] %-25s %s",
                 statusBarSettingsMenu.values[i] ? 'x' : ' ',
                 statusBarOptionNames[i],
                 statusBarSettingsMenu.values[i] ? "ON" : "OFF");

        printf("\033[%d;%dH|", row, left + 1);

        if (i == statusBarSettingsMenu.selected)
            printf("\033[7m");

        printf("\033[%d;%dH%-*.*s",
               row, left + 3,
               panelWidth - 4, panelWidth - 4, line);

        printf("\033[0m\033[%d;%dH|", row++, left + panelWidth);
    }

    /* Bottom border */
    printf("\033[%d;%dH+", row, left + 1);
    for (int i = 0; i < panelWidth - 2; i++)
        putchar('-');
    putchar('+');
    row += 2;

    /* Help text is placed inside the panel and clipped to its width. */
    printf("\033[%d;%dH%-*.*s",
           row, left + 2,
           panelWidth - 4, panelWidth - 4,
           "Up/Down: Navigate  Space: Toggle  Enter: Save  Esc: Cancel");
    row++;

    const char *statusMsg = editorStatusMessage();
    if (statusMsg && statusMsg[0] != '\0')
    {
        printf("\033[%d;%dH\033[1;33m%-*.*s\033[0m",
               row, left + 2,
               panelWidth - 4, panelWidth - 4,
               statusMsg);
    }

    /* Don't draw beyond a short terminal. */
    if (rows > 0 && row > rows)
        printf("\033[%d;1H", rows);

    printf("\033[0m\033[?25l");
    fflush(stdout);
}

static const char *layoutOptionNames[LAYOUT_OPTION_COUNT] = {
    "Line numbers",
    "Status bar",
    "Welcome screen",
    "Centered mode",
    "Wide mode"
};

void openLayoutSettings(void)
{
    layoutSettingsMenu.values[0] = !!layoutState.showLineNumbers;
    layoutSettingsMenu.values[1] = !!layoutState.showStatusBar;
    layoutSettingsMenu.values[2] = !!layoutState.showWelcome;
    layoutSettingsMenu.values[3] = !!layoutState.centeredMode;
    layoutSettingsMenu.values[4] = !!layoutState.wideMode;

    for (int i = 0; i < LAYOUT_OPTION_COUNT; i++)
        layoutSettingsMenu.original[i] = layoutSettingsMenu.values[i];

    layoutSettingsMenu.selected = 0;
    layoutSettingsMenu.active = 1;
    editorSetStatusMessage("");
}

void closeLayoutSettings(void)
{
    layoutSettingsMenu.active = 0;
    renderForceClear();
}

void applyLayoutSettings(void)
{
    layoutState.showLineNumbers = layoutSettingsMenu.values[0];
    layoutState.showStatusBar = layoutSettingsMenu.values[1];
    layoutState.showWelcome = layoutSettingsMenu.values[2];
    layoutState.centeredMode = layoutSettingsMenu.values[3];
    layoutState.wideMode = layoutSettingsMenu.values[4];
}

void drawLayoutSettings(void)
{
    int rows = viewport.screenRows;
    int cols = viewport.screenCols;

    int panelWidth = cols - 4;
    if (panelWidth > 56)
        panelWidth = 56;
    if (panelWidth < 36)
        panelWidth = cols;
    if (panelWidth > cols)
        panelWidth = cols;

    int left = (cols - panelWidth) / 2;
    if (left < 0)
        left = 0;

    printf("\033[2J");

    int row = 1;

    printf("\033[%d;%dH+", row++, left + 1);
    for (int i = 0; i < panelWidth - 2; i++)
        putchar('-');
    putchar('+');

    const char *title = "LAYOUT SETTINGS";
    printf("\033[%d;%dH|", row, left + 1);
    printf("\033[%d;%dH%s", row, left + (panelWidth - (int)strlen(title)) / 2 + 1, title);
    printf("\033[%d;%dH|", row++, left + panelWidth);

    printf("\033[%d;%dH+", row++, left + 1);
    for (int i = 0; i < panelWidth - 2; i++)
        putchar('-');
    putchar('+');

    row++;

    for (int i = 0; i < LAYOUT_OPTION_COUNT; i++)
    {
        printf("\033[%d;%dH|", row, left + 1);

        if (i == layoutSettingsMenu.selected)
            printf("\033[7m");

        printf("\033[%d;%dH[%c] %-24s %s",
               row,
               left + 3,
               layoutSettingsMenu.values[i] ? 'x' : ' ',
               layoutOptionNames[i],
               layoutSettingsMenu.values[i] ? "ON" : "OFF");

        if (i == layoutSettingsMenu.selected)
            printf("\033[0m");

        printf("\033[%d;%dH|", row++, left + panelWidth);
    }

    row++;
    printf("\033[%d;%dH|", row, left + 1);
    printf("\033[%d;%dHUp/Down: Navigate  Space: Toggle",
           row++, left + 3);
    printf("\033[%d;%dH|", row - 1, left + panelWidth);

    printf("\033[%d;%dH|", row, left + 1);
    printf("\033[%d;%dHEnter: Apply  Esc: Cancel",
           row++, left + 3);
    printf("\033[%d;%dH|", row - 1, left + panelWidth);

    printf("\033[%d;%dH+", row++, left + 1);
    for (int i = 0; i < panelWidth - 2; i++)
        putchar('-');
    putchar('+');

    (void)rows;
    printf("\033[?25l");
    fflush(stdout);
}

static int isPrintableInput(int key, int modifiers)
{
    return ((key >= 32 && key <= 126) || (key >= 0x80 && key <= 0xFF)) &&
           !(modifiers & (MOD_CTRL | MOD_ALT));
}

void editorRun(void)
{
    /* Redraw current state, wait for one command, then apply it. */
    while (1)
{
    if (rawModeResizePending())
    {
        viewportUpdateSize();
        if (splitIsActive())
            splitUpdateDimensions(viewport.screenRows, viewport.screenCols);
        scrollEditor();
        renderForceClear();
    }

    viewportUpdateSize();
    updateBracketMatch();
    refreshScreen();

    KeyEvent event =
    readKey();

    int key =
        event.key;

    if (key == -1)
        return;

    if (key == 0 && event.modifiers == 0)
        continue;

    if (welcomeSplashIsActive())
    {
        dismissWelcomeSplash();
        if ((event.key == ' ' || event.key == '\r' || event.key == '\n' || event.key == 27 || event.key == 'q') &&
            event.modifiers == 0)
            continue;
    }

    /* Phase 9 — Source Control Interactive Modals */
    if (gitDashboardIsActive())
    {
        gitDashboardHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (gitDiffViewerIsActive())
    {
        gitDiffViewerHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (gitLogViewerIsActive())
    {
        gitLogViewerHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (gitCommitDialogIsActive())
    {
        gitCommitDialogHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (gitBranchModalIsActive())
    {
        gitBranchModalHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (gitStashModalIsActive())
    {
        gitStashModalHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    /* Phase 11 — Intelligent IDE Services Modals */
    if (lspCompletionIsActive())
    {
        lspCompletionHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (lspHoverIsActive())
    {
        lspHoverHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (lspReferencesIsActive())
    {
        lspReferencesHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (lspCodeActionsIsActive())
    {
        lspCodeActionsHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    /* Phase 12 — Advanced Platform Services Modals */
    if (dapDashboardIsActive())
    {
        dapDashboardHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (remotePromptIsActive())
    {
        remotePromptHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (templateWizardIsActive())
    {
        templateWizardHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    /* Phase 13 — Claw Ecosystem Modals */
    if (marketplaceIsActive())
    {
        marketplaceHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    /* Phase 14 — Swarm Intelligence Modal */
    if (swarmDashboardIsActive())
    {
        swarmDashboardHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    /* Phase 15 — Teamwork Modal */
    if (teamworkModalIsActive())
    {
        teamworkModalHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    /* Phase 16 — Project Planning & Goals Modal */
    if (planDashboardIsActive())
    {
        planDashboardHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    /* Phase 17 — Turbo Boost HUD Modal */
    if (boostDashboardIsActive())
    {
        boostDashboardHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    /* Phase 18 — ClawOS System Diagnostics Modal */
    if (osDashboardIsActive())
    {
        osDashboardHandleKey(event.key, event.modifiers);
        renderForceClear();
        continue;
    }

    if (symbolsIsActive())
    {
        if (key == 27)
        {
            symbolsClose();
            renderForceClear();
            continue;
        }

        if (key == ARROW_UP)
        {
            symbolsSelectPrev();
            continue;
        }

        if (key == ARROW_DOWN)
        {
            symbolsSelectNext();
            continue;
        }

        if (key == 127 || key == 8)
        {
            symbolsBackspace();
            continue;
        }

        if (key == '\r' || key == '\n')
        {
            symbolsJumpToSelected();
            renderForceClear();
            continue;
        }

        if (isPrintableInput(key, event.modifiers))
        {
            symbolsAddChar((char)key);
            continue;
        }

        continue;
    }

    if (terminalIsActive())
    {
        terminalHandleKey(event);
        renderForceClear();
        continue;
    }

    if (projectOutputIsActive())
    {
        if (key == 27)
            projectOutputClose();

        continue;
    }

    if (projectDiagnosticsIsActive())
    {
        if (key == 27)
        {
            projectDiagnosticsClose();
        }
        else if (key == ARROW_DOWN || key == 'j')
        {
            projectDiagnosticsNext();
        }
        else if (key == ARROW_UP || key == 'k')
        {
            projectDiagnosticsPrevious();
        }
        else if (key == '\r' || key == '\n')
        {
            const ProjectDiagnostic *diag = projectGetSelectedDiagnostic();
            if (diag && diag->file[0])
            {
                char targetPath[PROJECT_DIAGNOSTIC_PATH_MAX + PROJECT_PATH_MAX + 2];
                int isAbsolute = (diag->file[0] == '/' || diag->file[0] == '\\' ||
                                 (diag->file[0] != '\0' && diag->file[1] == ':'));
                if (isAbsolute || !projectGetRoot())
                {
                    snprintf(targetPath, sizeof(targetPath), "%s", diag->file);
                }
                else
                {
                    snprintf(targetPath, sizeof(targetPath), "%s/%s", projectGetRoot(), diag->file);
                }

                int openedIdx = bufferManagerOpen(targetPath);
                if (openedIdx < 0)
                {
                    openedIdx = bufferManagerOpen(diag->file);
                }

                if (openedIdx >= 0)
                {
                    recentAddFile(currentFile);
                    bookmarkClearAll();
                    if (buffer.rows && diag->line > 0 && diag->line <= buffer.numRows)
                    {
                        cursor.y = diag->line - 1;
                        int rowLen = buffer.rows[cursor.y].size;
                        cursor.x = diag->column > 0 ? diag->column - 1 : 0;
                        if (cursor.x > rowLen)
                            cursor.x = rowLen;
                        viewport.rowOffset = cursor.y - (viewport.screenRows / 2);
                        if (viewport.rowOffset < 0)
                            viewport.rowOffset = 0;
                    }
                    scrollEditor();
                    highlightInit();
                    gitRefreshStatus(currentFile);
                    renderForceClear();
                }
            }
            projectDiagnosticsClose();
        }

        continue;
    }

    if (projectDashboardIsActive())
    {
        if (key == 27)
            projectDashboardClose();

        continue;
    }

    /* ---------- Custom Theme Manager Menu ---------- */
    if (themeManagerMenu.active)
    {
        if (themeManagerMenu.pathPromptActive)
        {
            if (key == 27)
            {
                themeManagerMenu.pathPromptActive = 0;
                themeManagerMenu.path[0] = '\0';
                themeManagerMenu.pathLength = 0;
                editorSetStatusMessage("Theme operation cancelled");
                continue;
            }

            if (key == '\r' || key == '\n')
            {
                int success = 0;

                if (themeManagerMenu.pathLength > 0)
                {
                    if (themeManagerMenu.exportMode)
                    {
                        size_t cIdx = themeManagerMenu.selected >= 10 ? (size_t)(themeManagerMenu.selected - 10) : 0;
                        success = themeExportCustom(
                            cIdx,
                            themeManagerMenu.path);
                    }
                    else
                    {
                        success = themeImportCustom(
                            themeManagerMenu.path);
                    }
                }

                themeManagerMenu.pathPromptActive = 0;
                themeManagerMenu.path[0] = '\0';
                themeManagerMenu.pathLength = 0;

                if (success)
                {
                    snprintf(themeManagerMenu.message,
                        sizeof(themeManagerMenu.message),
                        "%s successful",
                        themeManagerMenu.exportMode ? "Export" : "Import");
                }
                else
                {
                    snprintf(themeManagerMenu.message,
                        sizeof(themeManagerMenu.message),
                        "%s failed: check path, file, or duplicate",
                        themeManagerMenu.exportMode ? "Export" : "Import");
                }

                editorSetStatusMessage(themeManagerMenu.message);

                continue;
            }

            if (key == 127 || key == 8)
            {
                if (themeManagerMenu.pathLength > 0)
                {
                    themeManagerMenu.pathLength--;
                    themeManagerMenu.path[
                        themeManagerMenu.pathLength] = '\0';
                }
                continue;
            }

            if (isPrintableInput(key, event.modifiers) &&
                themeManagerMenu.pathLength <
                    (int)sizeof(themeManagerMenu.path) - 1)
            {
                themeManagerMenu.path[
                    themeManagerMenu.pathLength++] = (char)key;

                themeManagerMenu.path[
                    themeManagerMenu.pathLength] = '\0';
            }

            continue;
        }

        size_t customCount = themeCustomCount();
        int totalThemes = 10 + (int)customCount;

        if (themeManagerMenu.confirmDelete)
        {
            if (key == 'y' || key == 'Y')
            {
                if (themeManagerMenu.selected >= 10)
                {
                    size_t cIdx = (size_t)(themeManagerMenu.selected - 10);
                    if (themeDeleteCustom(cIdx))
                    {
                        customCount = themeCustomCount();
                        totalThemes = 10 + (int)customCount;

                        if (themeManagerMenu.selected >= totalThemes)
                            themeManagerMenu.selected = totalThemes > 0 ? totalThemes - 1 : 0;

                        themeManagerMenu.confirmDelete = 0;
                        snprintf(themeManagerMenu.message, sizeof(themeManagerMenu.message), "Custom theme deleted");
                        editorSetStatusMessage(themeManagerMenu.message);
                    }
                    else
                    {
                        themeManagerMenu.confirmDelete = 0;
                        snprintf(themeManagerMenu.message, sizeof(themeManagerMenu.message), "Could not delete custom theme");
                        editorSetStatusMessage(themeManagerMenu.message);
                    }
                }
                else
                {
                    themeManagerMenu.confirmDelete = 0;
                }
            }
            else if (key == 'n' || key == 'N' || key == 27)
            {
                themeManagerMenu.confirmDelete = 0;
            }

            continue;
        }

        if (key == 27)
        {
            closeThemeManager();
            continue;
        }

        if (key == ARROW_UP)
        {
            if (themeManagerMenu.selected > 0)
                themeManagerMenu.selected--;
            else if (totalThemes > 0)
                themeManagerMenu.selected = totalThemes - 1;
            continue;
        }

        if (key == ARROW_DOWN)
        {
            if (themeManagerMenu.selected < totalThemes - 1)
                themeManagerMenu.selected++;
            else if (totalThemes > 0)
                themeManagerMenu.selected = 0;
            continue;
        }

        if (key == '\r' || key == '\n')
        {
            if (themeManagerMenu.selected < 10)
            {
                themeSet((ThemeType)themeManagerMenu.selected);
                snprintf(themeManagerMenu.message, sizeof(themeManagerMenu.message), "Theme activated: %s", themeCurrentName());
                editorSetStatusMessage(themeManagerMenu.message);
            }
            else
            {
                size_t cIdx = (size_t)(themeManagerMenu.selected - 10);
                if (themeActivateCustom(cIdx))
                {
                    snprintf(themeManagerMenu.message, sizeof(themeManagerMenu.message), "Custom theme activated: %s", themeCurrentName());
                    editorSetStatusMessage(themeManagerMenu.message);
                }
            }
            continue;
        }

        if (key == 'd' || key == 'D')
        {
            if (themeManagerMenu.selected >= 10)
            {
                themeManagerMenu.confirmDelete = 1;
            }
            else
            {
                snprintf(themeManagerMenu.message, sizeof(themeManagerMenu.message), "Cannot delete built-in theme");
                editorSetStatusMessage(themeManagerMenu.message);
            }
            continue;
        }

        if (key == 'i' || key == 'I')
        {
            themeManagerMenu.pathPromptActive = 1;
            themeManagerMenu.exportMode = 0;
            themeManagerMenu.pathLength = 0;
            themeManagerMenu.path[0] = '\0';
            continue;
        }

        if (key == 'e' || key == 'E')
        {
            if (themeManagerMenu.selected >= 10)
            {
                themeManagerMenu.pathPromptActive = 1;
                themeManagerMenu.exportMode = 1;
                themeManagerMenu.pathLength = 0;
                themeManagerMenu.path[0] = '\0';
            }
            else
            {
                snprintf(themeManagerMenu.message, sizeof(themeManagerMenu.message), "Can only export custom themes");
                editorSetStatusMessage(themeManagerMenu.message);
            }
            continue;
        }

        if ((key == 'm' || key == 'M') && themeManagerMenu.selected >= 10)
        {
            size_t index = (size_t)(themeManagerMenu.selected - 10);
            const char *name = themeCustomName(index);

            if (name &&
                themeGetCustomColors(index, themeMakerMenu.codes))
            {
                snprintf(
                    themeMakerMenu.name,
                    sizeof(themeMakerMenu.name),
                    "%s",
                    name
                );

                themeMakerMenu.nameLength =
                    (int)strlen(themeMakerMenu.name);

                themeMakerMenu.editingIndex = (int)index;
                themeMakerMenu.active = 1;
                themeMakerMenu.selected = 0;

                themeManagerMenu.active = 0;

                if (!themePreviewCustom(
                        themeMakerMenu.name,
                        themeMakerMenu.codes))
                {
                    themeMakerMenu.active = 0;
                    themeManagerMenu.active = 1;
                    themeMakerMenu.editingIndex = -1;

                    editorSetStatusMessage(
                        "Could not preview selected theme"
                    );
                }
                else
                {
                    editorSetStatusMessage(
                        "Editing custom theme: Ctrl+S saves, Esc cancels"
                    );
                }
            }
            else
            {
                editorSetStatusMessage(
                    "Could not load selected theme colours"
                );
            }

            continue;
        }

        /* Consume all other keys while the manager is open. */
        continue;
    }

    /* ---------- Custom Theme Maker Menu ---------- */
    if (themeMakerMenu.active)
    {
        if (key == 27)
        {
            closeThemeMaker();
            editorSetStatusMessage("Theme Maker cancelled");
            continue;
        }

        if (event.key == 's' && (event.modifiers & MOD_CTRL))
        {
            saveThemeMaker();
            continue;
        }

        if (event.key == 'r' && (event.modifiers & MOD_CTRL))
        {
            resetThemeMaker();
            editorSetStatusMessage("Theme Maker reset");
            continue;
        }

        if (key == ARROW_UP)
        {
            if (themeMakerMenu.selected > 0)
                themeMakerMenu.selected--;
            continue;
        }

        if (key == ARROW_DOWN)
        {
            if (themeMakerMenu.selected < THEME_MAKER_COLOR_COUNT)
                themeMakerMenu.selected++;
            continue;
        }

        if (key == ARROW_LEFT || key == ARROW_RIGHT)
        {
            if (themeMakerMenu.selected > 0)
            {
                int index = themeMakerMenu.selected - 1;

                if (key == ARROW_LEFT &&
                    themeMakerMenu.codes[index] > 0)
                    themeMakerMenu.codes[index]--;

                if (key == ARROW_RIGHT &&
                    themeMakerMenu.codes[index] < 107)
                    themeMakerMenu.codes[index]++;

                themePreviewCustom(
                    themeMakerMenu.name,
                    themeMakerMenu.codes
                );
            }

            continue;
        }

        if (themeMakerMenu.selected == 0)
        {
            if (key == 127 || key == 8)
            {
                if (themeMakerMenu.nameLength > 0)
                {
                    themeMakerMenu.nameLength--;
                    themeMakerMenu.name[themeMakerMenu.nameLength] = '\0';

                    if (themeMakerMenu.nameLength > 0)
                    {
                        themePreviewCustom(
                            themeMakerMenu.name,
                            themeMakerMenu.codes
                        );
                    }
                }

                continue;
            }

            if (isPrintableInput(key, event.modifiers) &&
                themeMakerMenu.nameLength <
                    THEME_MAKER_NAME_SIZE - 1)
            {
                int valid =
                    (key >= 'a' && key <= 'z') ||
                    (key >= 'A' && key <= 'Z') ||
                    (key >= '0' && key <= '9') ||
                    key == ' ' || key == '-' || key == '_';

                if (valid)
                {
                    themeMakerMenu.name[
                        themeMakerMenu.nameLength++
                    ] = (char)key;

                    themeMakerMenu.name[
                        themeMakerMenu.nameLength
                    ] = '\0';

                    themePreviewCustom(
                        themeMakerMenu.name,
                        themeMakerMenu.codes
                    );
                }
            }

            continue;
        }

        /* Consume every key while the Theme Maker is active. */
        continue;
    }

    /* ---------- Status Bar Settings Menu ---------- */
    if (statusBarSettingsMenu.active)
    {
        if (key == 27)
        {
            closeStatusBarSettings();
            editorSetStatusMessage("Status bar settings cancelled");
            continue;
        }

        if (key == ARROW_UP)
        {
            if (statusBarSettingsMenu.selected > 0)
                statusBarSettingsMenu.selected--;
            continue;
        }

        if (key == ARROW_DOWN)
        {
            if (statusBarSettingsMenu.selected <
                STATUSBAR_OPTION_COUNT - 1)
                statusBarSettingsMenu.selected++;
            continue;
        }

        if (key == ' ')
        {
            int selected = statusBarSettingsMenu.selected;
            statusBarSettingsMenu.values[selected] =
                !statusBarSettingsMenu.values[selected];
            continue;
        }

        if (key == '\r' || key == '\n')
        {
            if (saveStatusBarSettings())
            {
                closeStatusBarSettings();
                editorSetStatusMessage(
                    "Status bar settings saved"
                );
            }
            else
            {
                editorSetStatusMessage(
                    "Could not save status bar settings"
                );
            }

            continue;
        }

        continue;
    }

    /* ---------- Layout Settings Menu ---------- */
        if (layoutSettingsMenu.active)
        {
            if (key == 27)
            {
                closeLayoutSettings();
                editorSetStatusMessage("Layout settings cancelled");
                continue;
            }

            if (key == ARROW_UP)
            {
                if (layoutSettingsMenu.selected > 0)
                    layoutSettingsMenu.selected--;
                continue;
            }

            if (key == ARROW_DOWN)
            {
                if (layoutSettingsMenu.selected < LAYOUT_OPTION_COUNT - 1)
                    layoutSettingsMenu.selected++;
                continue;
            }

            if (key == ' ')
            {
                int selected = layoutSettingsMenu.selected;
                layoutSettingsMenu.values[selected] =
                    !layoutSettingsMenu.values[selected];
                continue;
            }

            if (key == '\r' || key == '\n')
            {
                applyLayoutSettings();
                closeLayoutSettings();
                editorSetStatusMessage("Layout settings applied");
                continue;
            }

            continue;
        }

    /* ---------- Git View (read-only) ---------- */
if (gitView.active)
{
    if (key == 27 || key == 'q')
    {
        closeGitView();

        editorSetStatusMessage(
            "Returned to file"
        );

        continue;
    }

    /* Allow navigation only — block all editing in Git/Plugin views. */
    if (key == ARROW_UP)
        moveCursorUp();
    else if (key == ARROW_DOWN)
        moveCursorDown();
    else if (key == ARROW_LEFT)
        moveCursorLeft();
    else if (key == ARROW_RIGHT)
        moveCursorRight();

    scrollEditor();
    continue;
}

   /* ---------- Plugin Manager ---------- */
if (pluginManager.active)
{
    /* Esc / q */
    if (key == 27 || key == 'q')
    {
        if (pluginManager.detailsView)
        {
            pluginManager.detailsView = 0;

            editorSetStatusMessage(
                "Plugin Dashboard"
            );
        }
        else
        {
            closePluginManager();
        }

        continue;
    }

    /* Dashboard Navigation */
    if (!pluginManager.detailsView)
    {
        if (key == ARROW_UP || key == 'k')
        {
            if (pluginManager.selected > 0)
            {
                pluginManager.selected--;
            }

            continue;
        }

        if (key == ARROW_DOWN || key == 'j')
        {
            if (
                pluginManager.selected <
                pluginCount() - 1
            )
            {
                pluginManager.selected++;
            }

            continue;
        }
    }

    /* Open Details View */
    if (
        key == '\r' ||
        key == '\n' ||
        key == 10 ||
        key == 13
    )
    {
        pluginManager.detailsView = 1;

        editorSetStatusMessage(
            "Plugin Details"
        );

        continue;
    }

        /* Toggle Plugin */
    if (
        key == ' ' ||
        key == 't' ||
        (
            event.key == 'v' &&
            (event.modifiers & MOD_CTRL)
        )
    )
    {
        pluginToggle();

        Plugin *p =
            pluginGet(
                pluginManager.selected
            );

        if (p)
        {
            char msg[128];

            snprintf(
                msg,
                sizeof(msg),
                "%s %s",
                p->name,
                p->enabled
                    ? "Enabled"
                    : "Disabled"
            );

            editorSetStatusMessage(msg);
        }

        continue;
    }

    /* Toggle Autoload */
    if (key == 'a')
    {
        Plugin *p =
            pluginGet(
                pluginManager.selected
            );

        if (p)
        {
            p->autoLoad =
                !p->autoLoad;

            char msg[128];

            snprintf(
                msg,
                sizeof(msg),
                "Autoload %s",
                p->autoLoad
                    ? "Enabled"
                    : "Disabled"
            );

            editorSetStatusMessage(msg);
        }

        continue;
    }

    /* Toggle Events */
    if (key == 'e')
    {
        Plugin *p =
            pluginGet(
                pluginManager.selected
            );

        if (p)
        {
            p->allowEvents =
                !p->allowEvents;

            char msg[128];

            snprintf(
                msg,
                sizeof(msg),
                "Events %s",
                p->allowEvents
                    ? "Enabled"
                    : "Disabled"
            );

            editorSetStatusMessage(msg);
        }

        continue;
    }

    /* Health Check */
    if (
        key == 'h' ||
        (
            event.key == 'h' &&
            (event.modifiers & MOD_ALT)
        )
    )
    {
        pluginHealthCheck();

        editorSetStatusMessage(
            "Plugin health checked"
        );

        continue;
    }

    /* Reload Plugins */
    if (
        key == 'r' ||
        (
            event.key == 'k' &&
            (event.modifiers & MOD_CTRL)
        )
    )
    {
        pluginReloadAll();

        editorSetStatusMessage(
            "Plugins reloaded successfully"
        );

        continue;
    }

    /* Ignore all other keys */
    continue;
}

    /* ---------- File Explorer modal input ---------- */
    if (explorerState.active)
    {
        if (key == 27)
        {
            explorerClose();
            renderForceClear();
            continue;
        }

        if (key == ARROW_UP)
        {
            explorerSelectPrev();
            continue;
        }

        if (key == ARROW_DOWN)
        {
            explorerSelectNext();
            continue;
        }

        if (key == 127 || key == 8 || key == ARROW_LEFT)
        {
            explorerGoUp();
            continue;
        }

        if (key == ARROW_RIGHT)
        {
            if (explorerIsSelectedDir())
            {
                explorerEnter();
            }
            continue;
        }

        if (key == '\r' || key == '\n')
        {
            if (explorerIsSelectedDir())
            {
                explorerEnter();
            }
            else
            {
                const char *path = explorerGetSelectedPath();
                if (path)
                {
                    char chosen[512];
                    snprintf(chosen, sizeof(chosen), "%s", path);
                    int alreadyOpen = (bufferManagerFind(chosen) >= 0);
                    explorerClose();
                    if (bufferManagerOpen(chosen) >= 0)
                    {
                        recentAddFile(chosen);
                        if (!alreadyOpen)
                        {
                            viewport.rowOffset = 0;
                            viewport.colOffset = 0;
                        }
                        highlightInit();
                        gitRefreshStatus(currentFile);
                        renderForceClear();
                    }
                }
            }
            continue;
        }

        continue;
    }

    /* ---------- Quick File Switcher modal input ---------- */
    if (fileSwitcherState.active)
    {
        if (key == 27)
        {
            fileSwitcherClose();
            renderForceClear();
            continue;
        }

        if (key == ARROW_UP)
        {
            fileSwitcherSelectPrev();
            continue;
        }

        if (key == ARROW_DOWN)
        {
            fileSwitcherSelectNext();
            continue;
        }

        if (key == 127 || key == 8)
        {
            fileSwitcherBackspace();
            continue;
        }

        if (key == '\r' || key == '\n')
        {
            const char *sel = fileSwitcherGetSelected();
            if (sel)
            {
                char chosen[512];
                snprintf(chosen, sizeof(chosen), "%s", sel);
                int alreadyOpen = (bufferManagerFind(chosen) >= 0);
                if (bufferManagerOpen(chosen) >= 0)
                {
                    recentAddFile(chosen);
                    if (!alreadyOpen)
                    {
                        viewport.rowOffset = 0;
                        viewport.colOffset = 0;
                    }
                    highlightInit();
                    gitRefreshStatus(currentFile);
                }
            }
            fileSwitcherClose();
            renderForceClear();
            continue;
        }

        if (isPrintableInput(key, event.modifiers))
        {
            fileSwitcherAddChar((char)key);
            continue;
        }

        continue;
    }

    /* ---------- Go-to-line prompt modal input ---------- */
    if (gotoPrompt.active)
    {
        if (key == 27)
        {
            closeGotoPrompt();
            editorSetStatusMessage("Go-to-line cancelled");
            continue;
        }

        if (key == '\r' || key == '\n')
        {
            performGotoLine();
            closeGotoPrompt();
            scrollEditor();
            continue;
        }

        if (key == 127 || key == 8)
        {
            if (gotoPrompt.length > 0)
            {
                gotoPrompt.input[--gotoPrompt.length] = '\0';
            }
            continue;
        }

        if (((key >= '0' && key <= '9') || key == ':') &&
            !(event.modifiers & (MOD_CTRL | MOD_ALT)))
        {
            if (gotoPrompt.length < (int)sizeof(gotoPrompt.input) - 1)
            {
                gotoPrompt.input[gotoPrompt.length++] = (char)key;
                gotoPrompt.input[gotoPrompt.length] = '\0';
            }
            continue;
        }

        continue;
    }

    /* ---------- Save-as prompt modal input ---------- */
    if (savePrompt.active)
    {
        if (key == 27)
        {
            closeSavePrompt();
            editorSetStatusMessage("Save cancelled");
            continue;
        }

        if (key == '\r' || key == '\n')
        {
            if (savePrompt.length == 0)
            {
                editorSetStatusMessage(
                    "Filename cannot be empty");
                continue;
            }

           if (saveFile(savePrompt.filename))
{
    if (currentFile)
        free(currentFile);
    currentFile =
        strdup(savePrompt.filename);

    bufferManagerSyncFromGlobal();

    highlightInit();

    gitRefreshStatus(currentFile);

    static char saveBuf[320];

    snprintf(
        saveBuf,
        sizeof(saveBuf),
        "Saved %s",
        currentFile
    );

    editorSetStatusMessage(saveBuf);
}
            else
            {
                static char errBuf[320];

                snprintf(
                    errBuf,
                    sizeof(errBuf),
                    "Could not save %s",
                    savePrompt.filename
                );

                editorSetStatusMessage(errBuf);
            }

            closeSavePrompt();
            continue;
        }

        if (key == 127 || key == 8)
        {
            if (savePrompt.length > 0)
            {
                savePrompt.length--;
                savePrompt.filename[
                    savePrompt.length
                ] = '\0';
            }

            continue;
        }

        if (isPrintableInput(key, event.modifiers) &&
            savePrompt.length < 255)
        {
            savePrompt.filename[
                savePrompt.length++
            ] = key;

            savePrompt.filename[
                savePrompt.length
            ] = '\0';
        }

        continue;
    }

    if (searchState.active)
    {
        if (key == 27)
        {
            int wasReplace = searchState.replaceMode;
            clearSearchResults();
            closeSearchPrompt();

            editorSetStatusMessage(
                wasReplace
                    ? "Replace cancelled"
                    : "Search cancelled"
            );

            continue;
        }

        if (!searchState.replaceMode &&
            event.key == 'r' && event.modifiers == MOD_CTRL)
        {
            searchState.replaceMode = 1;
            performSearch();
            continue;
        }

        if (searchState.replaceMode &&
            (event.key == 'a' && (event.modifiers & MOD_CTRL)))
        {
            replaceAllMatches();
            closeSearchPrompt();
            continue;
        }

        if (key == ARROW_DOWN || (event.key == 'n' && (event.modifiers & MOD_CTRL)))
        {
            nextMatch();
            continue;
        }

        if (key == ARROW_UP || (event.key == 'p' && (event.modifiers & MOD_CTRL)))
        {
            previousMatch();
            continue;
        }

        if (key == '\r' || key == '\n')
        {
            if (searchState.replaceMode)
            {
                replaceCurrentMatch();

                if (searchState.matchCount == 0)
                {
                    closeSearchPrompt();
                }

                continue;
            }
            else
            {
                performSearch();
                closeSearchPrompt();
                continue;
            }
        }

        if (key == 127 || key == 8)
        {
            if (searchState.replaceMode)
            {
                if (searchState.replacementLength > 0)
                {
                    searchState.replacementLength--;

                    searchState.replacement[
                        searchState.replacementLength
                    ] = '\0';
                }
            }
            else
            {
                if (searchState.length > 0)
                {
                    searchState.length--;

                    searchState.query[
                        searchState.length
                    ] = '\0';
                    refreshSearchMatches();
                }
            }

            continue;
        }

        if (searchState.replaceMode)
        {
            if (isPrintableInput(key, event.modifiers) &&
                searchState.replacementLength < 127)
            {
                searchState.replacement[
                    searchState.replacementLength++
                ] = (char)key;

                searchState.replacement[
                    searchState.replacementLength
                ] = '\0';
            }
        }
        else
        {
            if (isPrintableInput(key, event.modifiers) &&
                searchState.length < 127)
            {
                searchState.query[
                    searchState.length++
                ] = (char)key;

                searchState.query[
                    searchState.length
                ] = '\0';
                refreshSearchMatches();
            }
        }

        continue;
    }

    if (pasteIsActive())
    {
        if (key == '\r' || key == '\n')
        {
            if (selectionIsActive())
                selectionDelete();
            insertNewLine();
        }
        else if (key == '\t')
        {
            if (selectionIsActive())
                selectionDelete();
            insertChar('\t');
        }
        else if (isPrintableInput(key, event.modifiers))
        {
            if (selectionIsActive())
                selectionDelete();
            insertChar((char)key);
        }
        scrollEditor();
        continue;
    }

    /* Select All (Ctrl+A) in standard editor */
    if (event.key == 'a' && event.modifiers == MOD_CTRL)
    {
        selection.active = 1;
        selection.startY = 0;
        selection.startX = 0;
        selection.endY = (buffer.numRows > 0) ? buffer.numRows - 1 : 0;
        selection.endX = (buffer.numRows > 0 && buffer.rows) ? buffer.rows[selection.endY].size : 0;
        cursor.y = selection.endY;
        cursor.x = selection.endX;
        editorSetStatusMessage("All text selected");
        scrollEditor();
        continue;
    }

    /* Escape clears selection or search match highlights */
    if (key == 27)
    {
        if (selectionIsActive())
        {
            selectionClear();
            editorSetStatusMessage("Selection cleared");
        }
        else if (searchState.matchCount > 0)
        {
            clearSearchResults();
            editorSetStatusMessage("Search cleared");
        }
        continue;
    }

    /* Check if this key has a command binding. */
   int action =
    keymapLookup(
        event.key,
        event.modifiers
    );

    /* Reset quit confirmation on any key except quit. */
    if (action != CMD_QUIT)
        quitRequested = 0;

    /* Handle quit specially because of the confirmation flow. */
    if (action == CMD_QUIT)
{
    bufferManagerSyncFromGlobal();
    int anyModified = buffer.modified;
    for (int b = 0; b < bufferManager.count; b++)
    {
        if (bufferManager.buffers[b].doc.modified)
        {
            anyModified = 1;
            break;
        }
    }

    if (anyModified && !quitRequested)
    {
        quitRequested = 1;

        snprintf(
            statusMessage,
            sizeof(statusMessage),
            "Unsaved changes. Press Ctrl-X again to quit."
        );

        scrollEditor();
        continue;
    }

    sessionAutoSave();
    recentSaveDefault();

    pluginTriggerEvent(
        PLUGIN_EVENT_EXIT
    );

    return;
}

    /* Dispatch bound commands. */
    if (action != CMD_NONE)
    {
        commandExecute(action);
        scrollEditor();
        continue;
    }

    /* Keys that are not bound to commands — editing and navigation. */
    switch (key)
    {
        case ARROW_UP:
            if (event.modifiers & MOD_SHIFT)
            {
                selectionStart();
                moveCursorUp();
                selectionUpdate();
            }
            else
            {
                selectionClear();
                moveCursorUp();
            }
            break;

        case ARROW_DOWN:
            if (event.modifiers & MOD_SHIFT)
            {
                selectionStart();
                moveCursorDown();
                selectionUpdate();
            }
            else
            {
                selectionClear();
                moveCursorDown();
            }
            break;

        case ARROW_LEFT:
            if (event.modifiers & MOD_SHIFT)
            {
                selectionStart();
                moveCursorLeft();
                selectionUpdate();
            }
            else
            {
                selectionClear();
                moveCursorLeft();
            }
            break;

        case ARROW_RIGHT:
            if (event.modifiers & MOD_SHIFT)
            {
                selectionStart();
                moveCursorRight();
                selectionUpdate();
            }
            else
            {
                selectionClear();
                moveCursorRight();
            }
            break;

        case '\r':
        case '\n':
            if (selectionIsActive())
                selectionDelete();
            insertNewLine();
            break;

        case '\t':
            if (event.modifiers & MOD_SHIFT)
                unindentLine();
            else
                indentLine();
            break;

        case BACKTAB:
            unindentLine();
            break;

        case PAGE_UP:
        {
            int pageRows = viewport.screenRows - (layoutState.showStatusBar ? 2 : 1);
            if (pageRows < 1) pageRows = 1;
            if (event.modifiers & MOD_SHIFT)
            {
                selectionStart();
                moveCursorPageUp(pageRows);
                selectionUpdate();
            }
            else
            {
                selectionClear();
                moveCursorPageUp(pageRows);
            }
            break;
        }

        case PAGE_DOWN:
        {
            int pageRows = viewport.screenRows - (layoutState.showStatusBar ? 2 : 1);
            if (pageRows < 1) pageRows = 1;
            if (event.modifiers & MOD_SHIFT)
            {
                selectionStart();
                moveCursorPageDown(pageRows);
                selectionUpdate();
            }
            else
            {
                selectionClear();
                moveCursorPageDown(pageRows);
            }
            break;
        }

        case HOME_KEY:
            if (event.modifiers & MOD_SHIFT)
            {
                selectionStart();
                if (event.modifiers & MOD_CTRL)
                    moveCursorToFileStart();
                else
                    moveCursorToStart();
                selectionUpdate();
            }
            else
            {
                selectionClear();
                if (event.modifiers & MOD_CTRL)
                    moveCursorToFileStart();
                else
                    moveCursorToStart();
            }
            break;

        case END_KEY:
            if (event.modifiers & MOD_SHIFT)
            {
                selectionStart();
                if (event.modifiers & MOD_CTRL)
                    moveCursorToFileEnd();
                else
                    moveCursorToEnd();
                selectionUpdate();
            }
            else
            {
                selectionClear();
                if (event.modifiers & MOD_CTRL)
                    moveCursorToFileEnd();
                else
                    moveCursorToEnd();
            }
            break;

        case 127:
        case 8:
            if (selectionIsActive())
                selectionDelete();
            else
                deleteChar();
            break;

        case DELETE_KEY:
            if (selectionIsActive())
                selectionDelete();
            else
                deleteForward();
            break;

        default:
            if (isPrintableInput(key, event.modifiers))
            {
                if (selectionIsActive())
                    selectionDelete();
                if (!handleSmartCharacter((char)key))
                    insertChar((char)key);
            }
            break;
    }
    /* Update viewport after cursor movement */
    scrollEditor();

    /* Update teamwork presence if collaborative session is active */
    if (teamworkIsConnected())
    {
        teamworkUpdateLocalCursor(currentFile ? currentFile : "untitled", cursor.x, cursor.y);
        teamworkUpdateLocalSelection(selection.active, selection.startX, selection.startY, selection.endX, selection.endY);
    }

}
}

void editorShutdown(void)
{
    disableRawMode();

    printf("\033[?25h");   // show cursor
    printf("\033[2J");     // clear screen
    printf("\033[H");      // move to top-left
    fflush(stdout);

    if (gitView.active)
        closeGitView();

    bufferManagerSyncFromGlobal();
    bufferManagerFreeAll();
    bufferFree();

    gitDiffViewerClose();
    gitDashboardClose();
    gitLogViewerClose();
    gitCommitDialogClose();
    gitBranchModalClose();
    gitStashModalClose();

    lspShutdown();
    dapShutdown();
    remoteShutdown();
    marketplaceShutdown();
    swarmShutdown();
    teamworkShutdown();
    planShutdown();
    boostShutdown();
    osShutdown();

    if (currentFile)
    {
        free(currentFile);
        currentFile = NULL;
    }
}

const char *editorStatusMessage(void)
{
    return statusMessage;
}

void editorSetStatusMessage(const char *message)
{
    if (!message)
    {
        statusMessage[0] = '\0';
        return;
    }
    snprintf(statusMessage, sizeof(statusMessage), "%s", message);
}
void openGitView(
    const char *tempFile
)
{
    gitView.active = 1;

    gitView.pluginLog = 0;

    if (currentFile)
    {
        snprintf(
            gitView.originalFile,
            sizeof(gitView.originalFile),
            "%s",
            currentFile
        );
    }
    else
    {
        gitView.originalFile[0] = '\0';
    }

    bufferManagerSyncFromGlobal();
    gitView.savedBuffer = buffer;
    gitView.savedCursor = cursor;
    gitView.savedRowOffset = viewport.rowOffset;
    gitView.savedColOffset = viewport.colOffset;
    memset(&buffer, 0, sizeof(buffer));
    if (currentFile)
    {
        free(currentFile);
        currentFile = NULL;
    }
    openFile(tempFile);
    if (currentFile)
    {
        free(currentFile);
        currentFile = NULL;
    }
    if (!buffer.rows)
        bufferInit();
}

void closeGitView(void)
{
    if (!gitView.active)
        return;

    bufferFree();
    if (currentFile)
    {
        free(currentFile);
        currentFile = NULL;
    }
    if (gitView.originalFile[0] != '\0')
        currentFile = strdup(gitView.originalFile);

    if (gitView.savedBuffer.rows)
    {
        buffer = gitView.savedBuffer;
        cursor = gitView.savedCursor;
        viewport.rowOffset = gitView.savedRowOffset;
        viewport.colOffset = gitView.savedColOffset;
        memset(&gitView.savedBuffer, 0, sizeof(Buffer));
        if (bufferManager.activeIndex >= 0 && bufferManager.activeIndex < bufferManager.count)
        {
            bufferManager.buffers[bufferManager.activeIndex].doc = buffer;
        }
    }
    else
    {
        bufferManagerSyncToGlobal();
        if (!buffer.rows)
            bufferInit();
    }
    highlightInit();
    gitRefreshStatus(currentFile);

    gitView.active = 0;
    gitView.pluginLog = 0;

    remove(".claw_blame.tmp");
    renderForceClear();
}

void openPluginManager(void)
{
    pluginManager.active = 1;
    pluginManager.selected = 0;

    pluginManager.detailsView = 0;

    editorSetStatusMessage(
        "Plugin Manager"
    );
}

void closePluginManager(void)
{
    pluginManager.active = 0;

    pluginManager.detailsView = 0;

    renderForceClear();

    editorSetStatusMessage(
        "Returned to editor"
    );
}

/* ---------- Custom Theme Maker ---------- */

static const int themeMakerDefaultCodes[THEME_MAKER_COLOR_COUNT] = {
    36, /* keyword */
    34, /* type */
    32, /* string */
    35, /* number */
    90, /* comment */
    33, /* preprocessor */
    37, /* operator */
    96, /* match */
    37  /* normal */
};

void resetThemeMaker(void)
{
    snprintf(
        themeMakerMenu.name,
        sizeof(themeMakerMenu.name),
        "%s",
        "MyTheme"
    );

    themeMakerMenu.nameLength =
        (int)strlen(themeMakerMenu.name);

    for (int i = 0; i < THEME_MAKER_COLOR_COUNT; i++)
    {
        themeMakerMenu.codes[i] =
            themeMakerDefaultCodes[i];
    }

    themePreviewCustom(
        themeMakerMenu.name,
        themeMakerMenu.codes
    );
}

void openThemeMaker(void)
{
    themeMakerMenu.active = 1;
    themeMakerMenu.selected = 0;
    themeMakerMenu.editingIndex = -1;

    resetThemeMaker();

    editorSetStatusMessage("");
}

void closeThemeMaker(void)
{
    themeCancelPreview();
    themeMakerMenu.active = 0;
    themeMakerMenu.editingIndex = -1;

    renderForceClear();
}

int saveThemeMaker(void)
{
    int success;

    if (themeMakerMenu.editingIndex >= 0)
    {
        success = themeUpdateCustom(
            (size_t)themeMakerMenu.editingIndex,
            themeMakerMenu.name,
            themeMakerMenu.codes
        );
    }
    else
    {
        success = themeSaveCustom(
            themeMakerMenu.name,
            themeMakerMenu.codes
        );
    }

    if (!success)
    {
        editorSetStatusMessage(
            "Could not save theme; check its name, uniqueness, and file"
        );

        return 0;
    }

    themeMakerMenu.active = 0;
    themeMakerMenu.editingIndex = -1;
    renderForceClear();

    editorSetStatusMessage("Custom theme saved and activated");

    return 1;
}



void drawThemeMaker(void)
{
    static const char *labels[THEME_MAKER_COLOR_COUNT] = {
        "Keyword",
        "Type",
        "String",
        "Number",
        "Comment",
        "Preprocessor",
        "Operator",
        "Match",
        "Normal text"
    };

    /* Display name + nine color parameters. */
    int rows = viewport.screenRows;
    int cols = viewport.screenCols;
    int panelWidth = cols - 4;

    if (panelWidth > 64)
        panelWidth = 64;
    if (panelWidth < 36)
        panelWidth = cols;
    if (panelWidth > cols)
        panelWidth = cols;

    int left = (cols - panelWidth) / 2;
    if (left < 0)
        left = 0;

    printf("\033[2J");

    int row = 1;
    printf("\033[%d;%dH+", row++, left + 1);
    for (int i = 0; i < panelWidth - 2; i++)
        putchar('-');
    putchar('+');

    const char *title = "CUSTOM THEME MAKER";
    printf("\033[%d;%dH|", row, left + 1);
    printf("\033[%d;%dH%s",
           row, left + (panelWidth - (int)strlen(title)) / 2 + 1,
           title);
    printf("\033[%d;%dH|", row++, left + panelWidth);

    printf("\033[%d;%dH+", row++, left + 1);
    for (int i = 0; i < panelWidth - 2; i++)
        putchar('-');
    putchar('+');

    row++;
    int nameWidth = panelWidth - 16;
    if (nameWidth < 1)
        nameWidth = 1;
    printf("\033[%d;%dH|", row, left + 1);
    if (themeMakerMenu.selected == 0)
        printf("\033[7m");
    printf("\033[%d;%dHTheme name: %-*.*s",
           row, left + 3,
           nameWidth, nameWidth,
           themeMakerMenu.name);
    printf("\033[0m\033[%d;%dH|", row++, left + panelWidth);

    for (int i = 0; i < THEME_MAKER_COLOR_COUNT; i++)
    {
        int codeIndex = i;
        int selected = themeMakerMenu.selected == i + 1;

        printf("\033[%d;%dH", row, left + 1);
        putchar('|');

        if (selected)
            printf("\033[7m");

        printf("\033[%d;%dH%-16s ANSI: %3d",
               row, left + 3,
               labels[i], themeMakerMenu.codes[codeIndex]);

        printf("\033[0m\033[%d;%dH|", row++, left + panelWidth);
    }

    row++;
    printf("\033[%d;%dHLive preview:", row++, left + 3);
    printf("\033[%d;%dH", row++, left + 3);

    printf("%sint ", themeColor(HL_KEYWORD));
    printf("%smain", themeColor(HL_TYPE));
    printf("%s(void) {", themeColor(HL_NORMAL));
    printf("\033[0m");

    printf("\033[%d;%dH", row++, left + 5);
    printf("%schar *s = ", themeColor(HL_TYPE));
    printf("%s\"Hello, CLAW!\"", themeColor(HL_STRING));
    printf("\033[0m;");

    printf("\033[%d;%dH", row++, left + 5);
    printf("%s// Sample comment", themeColor(HL_COMMENT));
    printf("\033[0m");

    printf("\033[%d;%dH", row++, left + 5);
    printf("%sreturn ", themeColor(HL_KEYWORD));
    printf("%s0", themeColor(HL_NUMBER));
    printf("%s;", themeColor(HL_NORMAL));
    printf("\033[0m");

    printf("\033[%d;%dH", row++, left + 3);
    printf("%s}", themeColor(HL_NORMAL));
    printf("\033[0m");

    int helpWidth = panelWidth - 6;
    if (helpWidth < 1)
        helpWidth = 1;

    row++;
    printf("\033[%d;%dH%-*.*s",
           row++, left + 3,
           helpWidth, helpWidth,
           "Up/Down: Select  Left/Right: Adjust color");

    printf("\033[%d;%dH%-*.*s",
           row++, left + 3,
           helpWidth, helpWidth,
           "Ctrl+S: Save  Ctrl+R: Reset  Esc: Cancel");

    const char *statusMsg = editorStatusMessage();
    if (statusMsg && statusMsg[0] != '\0')
    {
        printf("\033[%d;%dH\033[1;33m%-*.*s\033[0m",
               row++, left + 3,
               helpWidth, helpWidth,
               statusMsg);
    }

    if (rows > 0 && row > rows)
        printf("\033[%d;1H", rows);

    printf("\033[0m\033[?25l");
    fflush(stdout);
}


/* ---------- Custom Theme Manager ---------- */

void openThemeManager(void)
{
    themeManagerMenu.active = 1;
    themeManagerMenu.selected = themeCurrentIndex();
    if (themeManagerMenu.selected < 0)
        themeManagerMenu.selected = 0;
    themeManagerMenu.confirmDelete = 0;
    themeManagerMenu.pathPromptActive = 0;
    themeManagerMenu.exportMode = 0;
    themeManagerMenu.pathLength = 0;
    themeManagerMenu.path[0] = '\0';
    editorSetStatusMessage("");
    themeManagerMenu.message[0] = '\0';
}

void closeThemeManager(void)
{
    themeManagerMenu.active = 0;
    themeManagerMenu.confirmDelete = 0;
    renderForceClear();
}

void drawThemeManager(void)
{
    int width = 64;
    if (viewport.screenCols > 0 && width > viewport.screenCols)
        width = viewport.screenCols;
    if (width < 20)
        width = 20;
    int innerWidth = width - 4;

    int height = 16;
    if (viewport.screenRows > 0 && height > viewport.screenRows)
        height = viewport.screenRows;

    int startX = (viewport.screenCols - width) / 2 + 1;
    int startY = (viewport.screenRows - height) / 2 + 1;
    if (startX < 1) startX = 1;
    if (startY < 1) startY = 1;

    size_t customCount = themeCustomCount();
    int totalThemes = 10 + (int)customCount;

    printf("\033[2J\033[H");
    printf("\033[%d;%dH\033[1;36m+", startY, startX);
    for (int i = 0; i < width - 2; i++) putchar('-');
    printf("+\033[0m");

    const char *title = "THEME MANAGER";
    int titlePad = (width - 2 - (int)strlen(title)) / 2;
    if (titlePad < 0) titlePad = 0;
    printf("\033[%d;%dH\033[1;36m|%*s%.*s%*s|\033[0m",
           startY + 1, startX,
           titlePad, "",
           width - 2, title,
           (width - 2 - titlePad - (int)strlen(title)) > 0 ? (width - 2 - titlePad - (int)strlen(title)) : 0, "");

    printf("\033[%d;%dH\033[1;36m+", startY + 2, startX);
    for (int i = 0; i < width - 2; i++) putchar('-');
    printf("+\033[0m");

    char curBuf[128];
    snprintf(curBuf, sizeof(curBuf), "Current theme: %s", themeCurrentName());
    printf("\033[%d;%dH| %-*.*s |", startY + 3, startX, innerWidth, innerWidth, curBuf);

    printf("\033[%d;%dH|%*s|", startY + 4, startX, width - 2, "");

    /* Show window of 7 themes centered around selected */
    int maxVisible = 7;
    int scrollOffset = 0;
    if (themeManagerMenu.selected >= maxVisible)
    {
        scrollOffset = themeManagerMenu.selected - maxVisible + 1;
    }
    if (scrollOffset + maxVisible > totalThemes)
        scrollOffset = (totalThemes > maxVisible) ? totalThemes - maxVisible : 0;

    int displayCount = (totalThemes - scrollOffset < maxVisible) ? totalThemes - scrollOffset : maxVisible;

    for (int i = 0; i < displayCount; i++)
    {
        int themeIdx = scrollOffset + i;
        const char *name = NULL;
        int isCustom = 0;
        if (themeIdx < 10)
        {
            name = themeBuiltinName((size_t)themeIdx);
        }
        else
        {
            name = themeCustomName((size_t)(themeIdx - 10));
            isCustom = 1;
        }

        int active = (name && strcmp(name, themeCurrentName()) == 0);
        int isSelected = (themeIdx == themeManagerMenu.selected);

        printf("\033[%d;%dH| ", startY + 5 + i, startX);
        if (isSelected)
            printf("\033[7m");

        char displayBuf[64];
        snprintf(displayBuf, sizeof(displayBuf), "%c %-28.28s %-10.10s %s",
                 isSelected ? '>' : ' ',
                 name ? name : "unknown",
                 isCustom ? "[Custom]" : "[Built-in]",
                 active ? "[ACTIVE]" : "");

        printf("%-*.*s\033[0m |", innerWidth, innerWidth, displayBuf);
    }

    for (int i = displayCount; i < maxVisible; i++)
    {
        printf("\033[%d;%dH| %-*s |", startY + 5 + i, startX, innerWidth, "");
    }

    printf("\033[%d;%dH\033[1;36m+", startY + 12, startX);
    for (int i = 0; i < width - 2; i++) putchar('-');
    printf("+\033[0m");

    if (themeManagerMenu.pathPromptActive)
    {
        char promptBuf[600];
        snprintf(promptBuf, sizeof(promptBuf), "%s: %s",
                 themeManagerMenu.exportMode ? "Export path" : "Import path",
                 themeManagerMenu.path);
        printf("\033[%d;%dH| %-*.*s |", startY + 13, startX, innerWidth, innerWidth, promptBuf);
    }
    else if (themeManagerMenu.message[0] != '\0')
    {
        printf("\033[%d;%dH| \033[1;33m%-*.*s\033[0m |",
               startY + 13, startX, innerWidth, innerWidth, themeManagerMenu.message);
    }
    else if (themeManagerMenu.confirmDelete)
    {
        printf("\033[%d;%dH| \033[1;31m%-*.*s\033[0m |",
               startY + 13, startX, innerWidth, innerWidth,
               "Delete theme? Y: confirm  N/Esc: cancel");
    }
    else
    {
        printf("\033[%d;%dH| %-*.*s |",
               startY + 13, startX, innerWidth, innerWidth,
               "Up/Down: nav  Enter: use  D: del  I: imp  E: exp");
    }

    printf("\033[%d;%dH\033[1;36m+", startY + 14, startX);
    for (int i = 0; i < width - 2; i++) putchar('-');
    printf("+\033[0m");

    if (themeManagerMenu.pathPromptActive)
    {
        int prefixLen = (int)strlen(themeManagerMenu.exportMode ? "Export path: " : "Import path: ");
        int cursorCol = startX + 2 + prefixLen + themeManagerMenu.pathLength;
        if (cursorCol > startX + width - 2)
            cursorCol = startX + width - 2;
        printf("\033[%d;%dH\033[?25h", startY + 13, cursorCol);
    }
    else
    {
        printf("\033[?25l");
    }
}
