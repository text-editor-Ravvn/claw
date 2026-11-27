#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "render.h"
#include "buffer.h"
#include "editor.h"
#include "cursor.h"
#include "statusbar.h"
#include "viewport.h"
#include "search.h"
#include "config.h"
#include "highlight.h"
#include <string.h>
#include "plugin.h"
#include "brackets.h"
#include "bookmark.h"
#include "explorer.h"
#include "file_switcher.h"
#include "layout.h"
#include "project.h"
#include "buffer_manager.h"
#include "split.h"
#include "terminal.h"
#include "symbols.h"
#include "git.h"
#include "utils.h"
#include "lsp.h"
#include "dap.h"
#include "remote.h"
#include "templates.h"
#include "marketplace.h"
#include "swarm.h"
#include "teamwork.h"
#include "plan.h"
#include "boost.h"
#include "os.h"

extern Buffer buffer;
extern Cursor cursor;
extern char *currentFile;

static int welcomeSplashDismissed = 0;

int welcomeSplashIsActive(void)
{
    return getenv("CLAW_GRAPHICAL_SPLASH_SHOWN") == NULL &&
           !splitIsActive() &&
           !welcomeSplashDismissed &&
           layoutState.showWelcome &&
           currentFile == NULL &&
           buffer.numRows == 1 &&
           buffer.rows &&
           buffer.rows[0].size == 0;
}

void dismissWelcomeSplash(void)
{
    welcomeSplashDismissed = 1;
    renderForceClear();
}

static int visibleLength(const char *s)
{
    int len = 0;
    int inEscape = 0;
    while (*s)
    {
        if (*s == '\033')
        {
            inEscape = 1;
            s++;
            continue;
        }
        if (inEscape)
        {
            if ((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z') || *s == '~')
                inEscape = 0;
            s++;
            continue;
        }
        /* Skip UTF-8 continuation bytes (0x80 to 0xBF) */
        if (((unsigned char)*s & 0xC0) != 0x80)
            len++;
        s++;
    }
    return len;
}

static void drawWelcomeSplash(void)
{
    static const char *fallbackLines[] = {
        "                                   \033[38;2;225;225;228m.c\033[38;2;224;225;228mlcc\033[38;2;225;225;228mclc.\033[0m                    ",
        "                                \033[38;2;224;225;228mcll\033[38;2;225;225;228mlc\033[38;2;224;225;228mcll\033[38;2;225;225;228ml\033[38;2;224;225;228ml\033[38;2;225;225;228mla\033[38;2;224;225;228m.\033[0m                   ",
        "                             \033[38;2;225;225;228m.la.ac\033[38;2;223;225;228mc\033[38;2;224;225;228ma\033[38;2;225;225;228mca\033[38;2;224;225;228ml\033[0m      \033[38;2;224;225;228m.\033[38;2;225;225;228mcccc\033[38;2;224;225;228mcl\033[38;2;225;225;228ml\033[38;2;224;225;228ml\033[38;2;225;225;228mcll\033[38;2;224;225;228mc\033[0m     ",
        "                           \033[38;2;224;225;228m.ll\033[38;2;225;225;228mcc\033[0m \033[38;2;223;225;228m.\033[38;2;224;225;228m...l\033[38;2;225;225;228maclc\033[38;2;224;225;228mcl\033[38;2;225;225;228mllla\033[38;2;224;225;228mal\033[38;2;225;225;228mccc\033[38;2;224;225;228mc\033[38;2;225;225;228mlll\033[38;2;224;225;228m.\033[38;2;225;225;228mc\033[38;2;224;225;228ma\033[38;2;225;225;228mc\033[0m   ",
        "                       \033[38;2;225;225;228m.\033[38;2;224;225;228mclal\033[38;2;225;225;228ml\033[38;2;224;225;228mc\033[38;2;225;225;228m.cc\033[38;2;224;225;228maaa\033[38;2;225;225;228mla\033[38;2;224;225;228ml\033[38;2;225;225;228mcca..\033[38;2;224;225;228mac\033[38;2;225;225;228mcl\033[38;2;224;225;228maaalc.\033[0m \033[38;2;224;225;228m.\033[38;2;225;225;228mc\033[38;2;224;225;228maal\033[38;2;225;225;228ml\033[0m   ",
        "         \033[38;2;225;225;228m.c\033[38;2;224;225;228mc\033[38;2;225;225;228mll\033[38;2;224;225;228ml\033[38;2;225;225;228ml\033[38;2;224;225;228mllllaalcc..c\033[38;2;225;225;228mc\033[38;2;224;225;228ml\033[38;2;225;225;228ma\033[38;2;224;225;228ma\033[38;2;225;225;228m.\033[38;2;224;225;228mcc\033[0m \033[38;2;225;225;228m.ca\033[38;2;224;225;228ml\033[38;2;225;225;228mlaa\033[38;2;224;225;228maaa\033[38;2;225;225;228maac.\033[0m        \033[38;2;225;225;228mlc\033[0m    ",
        "           \033[38;2;225;225;228m.cl\033[38;2;224;225;228mcc.\033[0m  \033[38;2;224;225;228mc\033[38;2;225;225;228mc...\033[0m  \033[38;2;225;225;228mc\033[38;2;224;225;228mal\033[0m  \033[38;2;225;225;228m.\033[0m \033[38;2;225;225;228mcl\033[38;2;224;225;228mal\033[38;2;225;225;228mlal\033[38;2;224;225;228mc\033[38;2;225;225;228mcca\033[38;2;224;225;228maa\033[38;2;225;225;228ma\033[38;2;224;225;228ma\033[38;2;225;225;228ma\033[38;2;224;225;228mal\033[38;2;225;225;228m.\033[0m            ",
        "   \033[38;2;225;225;228m...\033[38;2;224;225;228mc.cll\033[38;2;225;225;228mlll\033[38;2;224;225;228mlaaaalaa\033[38;2;225;225;228mal\033[38;2;224;225;228m.\033[0m \033[38;2;225;225;228mc\033[38;2;224;225;228ma\033[38;2;225;225;228m.\033[0m \033[38;2;224;225;228m.\033[38;2;225;225;228mal\033[38;2;224;225;228macaall\033[38;2;225;225;228mla\033[38;2;224;225;228mll\033[38;2;225;225;228ma\033[38;2;223;225;228ma\033[38;2;224;225;228mlaa\033[38;2;225;225;228mc\033[0m \033[38;2;225;225;228mca\033[38;2;224;225;228ml\033[0m           ",
        "                    \033[38;2;225;225;228mc\033[38;2;224;225;228ma\033[38;2;225;225;228ml.\033[0m  \033[38;2;225;225;228ma\033[38;2;224;225;228maa\033[38;2;225;225;228ma\033[38;2;224;225;228ma\033[38;2;225;225;228mc\033[38;2;224;225;228mc\033[38;2;225;225;228mcc\033[0m        \033[38;2;224;225;228m.la\033[38;2;225;225;228ma\033[38;2;224;225;228ma\033[38;2;225;225;228m..la\033[38;2;224;225;228mc\033[0m           ",
        "                   \033[38;2;224;225;228mc\033[38;2;225;225;228macccl\033[38;2;224;225;228mc\033[38;2;223;225;228m.\033[38;2;224;225;228mcaa\033[38;2;225;225;228mc\033[0m           \033[38;2;225;225;228m.\033[38;2;224;225;228mcll\033[38;2;225;225;228mllc\033[38;2;224;225;228ml\033[38;2;223;225;228m.\033[0m             ",
        "                   \033[38;2;225;225;228mla\033[38;2;224;225;228ma\033[38;2;225;225;228mac.calc\033[38;2;224;225;228mal\033[0m \033[38;2;225;225;228mlaa\033[0m                             ",
        "                    \033[38;2;225;225;228m.\033[38;2;224;225;228mc\033[38;2;225;225;228mla\033[38;2;224;225;228mal\033[38;2;225;225;228mcll\033[38;2;224;225;228ma\033[38;2;225;225;228mll\033[38;2;224;225;228mlac\033[0m                             ",
        "               \033[1;38;2;133;193;241m.\033[1;38;2;145;197;239m.\033[1;38;2;141;195;240m.\033[1;38;2;135;193;241m.\033[1;38;2;137;194;240m.\033[0m   \033[1;38;2;141;195;240m.\033[1;38;2;151;199;238m.\033[38;2;219;223;229m.\033[38;2;225;225;228m.......\033[0m \033[1;38;2;131;192;241m.\033[1;38;2;130;192;241m.\033[1;38;2;134;193;241m.\033[0m     \033[1;38;2;131;192;241m.\033[1;38;2;140;195;240m.\033[0m  \033[1;38;2;145;197;239m.\033[1;38;2;141;196;240m.\033[0m \033[1;38;2;145;197;239m.\033[1;38;2;124;189;242m.\033[0m             ",
        "             \033[1;38;2;122;189;243mC\033[1;38;2;119;188;243mC\033[1;38;2;135;193;241mC\033[1;38;2;138;194;240mC\033[1;38;2;126;190;242mC\033[1;38;2;125;190;242mC\033[1;38;2;129;191;242m.\033[0m   \033[1;38;2;133;193;241mL\033[1;38;2;130;192;241mL\033[38;2;155;200;238m.\033[0m      \033[1;38;2;135;193;241m.\033[1;38;2;115;186;244mAA\033[1;38;2;114;186;244mA\033[1;38;2;115;186;243mA\033[1;38;2;118;187;243mA\033[1;38;2;112;185;244mA\033[0m   \033[1;38;2;120;188;243mW\033[1;38;2;122;189;243mW.\033[1;38;2;120;188;243mW\033[1;38;2;116;187;243mW\033[1;38;2;126;190;242mW\033[1;38;2;142;196;240m.\033[1;38;2;118;187;243mW\033[1;38;2;117;187;243mW\033[0m             ",
        "             \033[1;38;2;124;189;242mC\033[1;38;2;118;187;243mC\033[1;38;2;125;190;242mC\033[1;38;2;135;194;241m.\033[1;38;2;122;189;243m.\033[1;38;2;129;191;242m.\033[1;38;2;124;189;242m.\033[0m   \033[1;38;2;122;189;243mL\033[1;38;2;123;189;242mL\033[1;38;2;144;197;239mL\033[1;38;2;141;196;240m.\033[1;38;2;130;192;241m.\033[38;2;151;199;238m.\033[0m   \033[1;38;2;108;184;245mA\033[1;38;2;111;185;244mA\033[1;38;2;122;189;242mA\033[1;38;2;116;187;243mA\033[1;38;2;117;187;243mA\033[1;38;2;115;186;244mA\033[1;38;2;114;186;244mA\033[1;38;2;119;188;243mA\033[0m  \033[1;38;2;137;194;240m.\033[1;38;2;119;188;243mW\033[1;38;2;117;187;243mWW\033[1;38;2;123;189;242mW\033[1;38;2;113;185;244mW\033[1;38;2;118;187;243mWW\033[1;38;2;138;195;240m.\033[0m             ",
        "              \033[1;38;2;135;193;241m.\033[1;38;2;123;189;242mC\033[1;38;2;132;192;241mC\033[1;38;2;126;190;242mC\033[1;38;2;129;191;242mC\033[1;38;2;131;192;241m.\033[0m   \033[1;38;2;131;192;241m.\033[1;38;2;130;192;241mL\033[1;38;2;137;194;240mL\033[1;38;2;141;195;240mL\033[1;38;2;134;193;241mL\033[1;38;2;136;194;240mL\033[0m  \033[1;38;2;134;193;241m.\033[1;38;2;111;185;244mA\033[1;38;2;108;184;244mA\033[0m    \033[1;38;2;116;187;243mA\033[1;38;2;124;189;242mA\033[0m   \033[1;38;2;132;192;241m.\033[1;38;2;120;188;243mW\033[0m   \033[1;38;2;121;188;243mW\033[1;38;2;128;191;242m.\033[0m              ",
        "",
        "\033[1;38;2;0;225;255m        Terminal-First Lightweight IDE & Text Editor        \033[0m"
    };

    char *fileLines[128];
    int lineCount = 0;
    FILE *image = fopen("assets/claw-splash.ansi", "r");
    if (image == NULL)
        image = fopen("../assets/claw-splash.ansi", "r");

    if (image)
    {
        char *line = NULL;
        size_t capacity = 0;
        ssize_t length;
        while ((length = getline(&line, &capacity, image)) != -1 && lineCount < 128)
        {
            while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r'))
                line[--length] = '\0';
            fileLines[lineCount++] = strdup(line);
        }
        free(line);
        fclose(image);
    }

    const char **linesToDraw = (lineCount > 0) ? (const char **)fileLines : fallbackLines;
    int totalLines = (lineCount > 0) ? lineCount : (int)(sizeof(fallbackLines) / sizeof(fallbackLines[0]));

    int maxWidth = 0;
    for (int i = 0; i < totalLines; i++)
    {
        int w = visibleLength(linesToDraw[i]);
        if (w > maxWidth)
            maxWidth = w;
    }
    if (maxWidth < 1) maxWidth = 64;

    int maxImageRows = viewport.screenRows > 3 ? viewport.screenRows - 3 : 1;
    int linesToDisplay = totalLines;
    if (linesToDisplay > maxImageRows)
        linesToDisplay = maxImageRows;

    int startRow = 1;
    if (viewport.screenRows > linesToDisplay + 2)
        startRow = (viewport.screenRows - (linesToDisplay + 2)) / 2 + 1;

    /* Disable auto-wrap during splash render and clear screen cleanly */
    printf("\033[?7l\033[2J\033[H");

    int row = startRow;
    for (int i = 0; i < linesToDisplay; i++)
    {
        int srcIdx = i;
        if (linesToDisplay < totalLines)
        {
            if (linesToDisplay == 1)
                srcIdx = totalLines - 1;
            else
                srcIdx = (i * (totalLines - 1)) / (linesToDisplay - 1);
        }
        int visLen = visibleLength(linesToDraw[srcIdx]);
        int col = (viewport.screenCols - visLen) / 2 + 1;
        if (col < 1) col = 1;
        printf("\033[%d;%dH%s\033[0m", row++, col, linesToDraw[srcIdx]);
    }

    /* Restore terminal auto-wrap mode */
    printf("\033[?7h");

    if (lineCount > 0)
    {
        for (int i = 0; i < lineCount; i++)
            free(fileLines[i]);
    }

    const char *prompt = "PRESS SPACE OR ENTER TO CONTINUE";
    int promptRow = row + 1;
    if (promptRow >= viewport.screenRows)
        promptRow = viewport.screenRows;
    int promptCol = (viewport.screenCols - (int)strlen(prompt)) / 2 + 1;

    if (promptCol < 1)
        promptCol = 1;

    printf("\033[%d;%dH\033[1;96m%s\033[0m",
           promptRow, promptCol, prompt);
}

static int lastRows = 0;
static int lastCols = 0;
extern PluginManagerState pluginManager;
void drawPluginManager(void);
void drawPluginDetails(void);
void drawFileExplorer(void);
void drawFileSwitcher(void);

static void drawSymbolNavigator(void)
{
    printf("\033[2J\033[H");
    int rows = viewport.screenRows;

    printf("\033[1;36m=== Symbol Navigator (Claw IDE) ===\033[0m\r\n");
    printf("\033[1;33mQuery: %s_\033[0m\r\n", symbolState.query);
    printf("\033[90m------------------------------------------------------------\033[0m\r\n");

    int maxDisplay = rows - 6;
    if (maxDisplay < 1) maxDisplay = 1;
    int maxCols = viewport.screenCols > 0 ? viewport.screenCols : 80;

    int start = 0;
    if (symbolState.selectedIndex >= maxDisplay)
        start = symbolState.selectedIndex - maxDisplay + 1;

    for (int i = 0; i < maxDisplay; i++)
    {
        int idx = start + i;
        if (idx >= symbolState.filteredCount)
        {
            printf("\033[K\r\n");
            continue;
        }

        const Symbol *sym = &symbolState.symbols[symbolState.filteredIndices[idx]];
        int isSelected = (idx == symbolState.selectedIndex);

        if (isSelected)
            printf("\033[7m");

        char lineBuf[1200];
        snprintf(lineBuf, sizeof(lineBuf), " [%-6s] %-24.24s %s:%d",
                 symbolKindToString(sym->kind),
                 sym->name,
                 sym->file,
                 sym->line);
        printf("%.*s\033[0m\r\n", maxCols, lineBuf);
    }

    printf("\033[%d;1H\033[90m[Enter] Jump  [Up/Down] Select  [Esc] Cancel  (%d matches)\033[0m",
           rows, symbolState.filteredCount);
    printf("\033[2;%dH", (int)strlen("Query: ") + (int)strlen(symbolState.query) + 1);
}

static void drawTerminalPanel(int startRow, int numRows)
{
    int maxRow = viewport.screenRows - (layoutState.showStatusBar ? 2 : 1);
    if (startRow > maxRow)
        return;
    if (startRow + numRows - 1 > maxRow)
        numRows = maxRow - startRow + 1;
    if (numRows < 2)
        numRows = 2;

    int maxCols = viewport.screenCols > 0 ? viewport.screenCols : 80;
    char hdr[1152];
    snprintf(hdr, sizeof(hdr), "─── Terminal: %s (Ctrl+` or Esc to close) ───",
             integratedTerminal.workingDir);
    printf("\033[%d;1H\033[1;34m%.*s\033[0m\033[K\r\n",
           startRow, maxCols, hdr);

    int textRows = numRows - 2;
    if (textRows < 1) textRows = 1;

    int startLine = integratedTerminal.lineCount - textRows - integratedTerminal.scrollOffset;
    if (startLine < 0) startLine = 0;

    for (int i = 0; i < textRows; i++)
    {
        int lIdx = startLine + i;
        printf("\033[%d;1H\033[K", startRow + 1 + i);
        if (lIdx >= 0 && lIdx < integratedTerminal.lineCount)
        {
            printf("%.*s", maxCols, integratedTerminal.lines[lIdx]);
        }
    }

    int promptRow = startRow + numRows - 1;
    if (promptRow <= maxRow)
    {
        printf("\033[%d;1H\033[K\033[1;32mclaw:~$ \033[0m%.*s",
               promptRow, maxCols > 9 ? maxCols - 9 : 0, integratedTerminal.currentCommand);
    }
}

static void drawProjectOutput(void)
{
    int row = 1;
    const char *line = projectOutput.text;

    printf("\033[2J\033[H");
    printf("\033[1;96mPROJECT OUTPUT (Esc to close)\033[0m");

    while (*line != '\0' && row < viewport.screenRows - 1)
    {
        const char *end = strchr(line, '\n');
        size_t length = end ? (size_t)(end - line) : strlen(line);
        size_t available = viewport.screenCols > 0
            ? (size_t)viewport.screenCols
            : 1;

        if (length > 0 && line[length - 1] == '\r')
            length--;

        if (length > available)
            length = available;

        printf("\033[%d;1H\033[K%.*s", row + 1, (int)length, line);
        row++;
        line = end ? end + 1 : line + strlen(line);
    }

    printf("\033[%d;1H\033[KExit code: %d",
           viewport.screenRows, projectOutput.exitCode);
}

static const char *diagnosticSeverityName(ProjectDiagnosticSeverity severity)
{
    if (severity == PROJECT_DIAGNOSTIC_ERROR)
        return "error";
    if (severity == PROJECT_DIAGNOSTIC_WARNING)
        return "warning";
    return "note";
}

static void drawProjectDiagnostics(void)
{
    size_t count = projectDiagnosticCount();
    int maxDisplay = viewport.screenRows - 2;
    if (maxDisplay < 1)
        maxDisplay = 1;

    size_t start = 0;
    if (count > (size_t)maxDisplay)
    {
        if (projectDiagnosticsView.selected >= (size_t)maxDisplay)
            start = projectDiagnosticsView.selected - (size_t)maxDisplay + 1;
    }

    size_t end = start + (size_t)maxDisplay;
    if (end > count)
        end = count;

    int row = 1;

    printf("\033[2J\033[H");
    printf("\033[1;96mPROJECT DIAGNOSTICS (Esc to close, Enter to jump, Up/Down to navigate)\033[0m");

    for (size_t i = start; i < end && row < viewport.screenRows - 1; i++)
    {
        const ProjectDiagnostic *diagnostic = projectGetDiagnostic(i);

        printf("\033[%d;1H\033[K", row + 1);
        if (i == projectDiagnosticsView.selected)
            printf("\033[7m");

        printf("%c %s:%d", i == projectDiagnosticsView.selected ? '>' : ' ',
               diagnostic->file, diagnostic->line);
        if (diagnostic->column > 0)
            printf(":%d", diagnostic->column);
        printf(": %s: %s\033[0m",
               diagnosticSeverityName(diagnostic->severity),
               diagnostic->message);
        row++;
    }

    printf("\033[%d;1H\033[KDiagnostic %d of %d",
           viewport.screenRows, count > 0 ? (int)(projectDiagnosticsView.selected + 1) : 0, (int)count);
}

static void drawProjectDashboard(void)
{
    int row = 1;
    const char *name = projectGetName();
    const char *type = projectGetType();
    const char *root = projectGetRoot();
    const char *build = projectGetBuildCommand();
    const char *run = projectGetRunCommand();
    const char *test = projectGetTestCommand();

    printf("\033[2J\033[H");
    printf("\033[1;96mPROJECT DASHBOARD (Esc to close)\033[0m");
    printf("\033[%d;1H\033[KProject: %s", ++row,
           name && *name ? name : "No project configuration");
    printf("\033[%d;1H\033[KType: %s", ++row, type && *type ? type : "Unknown");
    printf("\033[%d;1H\033[KRoot: %s", ++row, root && *root ? root : "None");
    printf("\033[%d;1H\033[KBuild: %s", ++row,
           build && *build ? build : "Not configured");
    printf("\033[%d;1H\033[KRun: %s", ++row,
           run && *run ? run : "Not configured");
    printf("\033[%d;1H\033[KTest: %s", ++row,
           test && *test ? test : "Not configured");
    printf("\033[%d;1H\033[KNamed tasks: %d", ++row,
           (int)projectTaskCount());
    printf("\033[%d;1H\033[KDiagnostics: %d", ++row,
           (int)projectDiagnosticCount());
    printf("\033[%d;1H\033[KOutput: %s", ++row,
           projectOutput.length > 0 ? "Available" : "None");
}

void renderForceClear(void)
{
    lastRows = 0;
    lastCols = 0;
}

static void drawWelcomeShortcuts(void)
{
    static const char *columns[3][12] = {
        {
            "EDITOR",
            "Ctrl+S  Save",
            "Ctrl+F  Search",
            "Ctrl+R  Replace",
            "Ctrl+A  Select All",
            "Ctrl+Z  Undo",
            "Ctrl+Y  Redo",
            "Ctrl+N  Next Match",
            "Ctrl+P  Previous Match",
            "Ctrl+X  Quit",
            "Alt+Shift+B Turbo Boost",
            "Alt+Shift+W AI Swarm"
        },
        {
            "GIT & NAVIGATION",
            "Ctrl+G  Git Add",
            "Ctrl+T  Git Restore",
            "Ctrl+U  Git Unstage",
            "Ctrl+B  Git Blame",
            "Alt+E   File Explorer",
            "Alt+Q   Quick Switch",
            "Alt+G   Go to Line",
            "Alt+B   Toggle Bookmark",
            "Alt+S   Save Session",
            "Alt+R   Restore Session",
            "Alt+T   Next Theme"
        },
        {
            "MENUS & PLUGINS",
            "Alt+1   Status Bar Settings",
            "Alt+2   Layout Settings",
            "Alt+3   Theme Maker",
            "Alt+4   Theme Manager",
            "Ctrl+L  Plugin List",
            "Ctrl+K  Reload Plugins",
            "Alt+M   Plugin Manager",
            "Alt+I   Plugin Info",
            "Ctrl+E  Plugin Log",
            "Ctrl+W  Close Buffer",
            "Alt+Shift+P Plan & Goals"
        }
    };

    int columnWidth = 25;
    if (viewport.screenCols >= 110)
        columnWidth = 34;
    else if (viewport.screenCols >= 80)
        columnWidth = 25;
    else
        columnWidth = (viewport.screenCols > 6) ? (viewport.screenCols - 2) / 3 : 2;

    int totalWidth = columnWidth * 3;

    int startCol = (viewport.screenCols - totalWidth) / 2 + 1;
    int startRow = (viewport.screenRows - 13) / 2;

    if (startCol < 1)
        startCol = 1;

    if (startRow < 3)
        startRow = 3;

    /* Avoid drawing the welcome content over the status area. */
    int maxRow = viewport.screenRows - 2;

    if (maxRow < 1)
        return;

    /* Header banner */
    if (startRow >= 3)
    {
        const char *title = "=== CLAW EDITOR & IDE (v2.1) ===";
        const char *subtitle = "Terminal-First Lightweight Workspace";
        int tCol = (viewport.screenCols - (int)strlen(title)) / 2 + 1;
        int sCol = (viewport.screenCols - (int)strlen(subtitle)) / 2 + 1;
        if (tCol < 1) tCol = 1;
        if (sCol < 1) sCol = 1;
        printf("\033[%d;1H\033[K\033[%d;%dH\033[1;36m%s\033[0m", startRow - 2, startRow - 2, tCol, title);
        printf("\033[%d;1H\033[K\033[%d;%dH\033[90m%s\033[0m", startRow - 1, startRow - 1, sCol, subtitle);
    }

    for (int r = 0; r < 12; r++)
    {
        int screenRow = startRow + r;

        if (screenRow > maxRow)
            break;

        /* Clear the row once cleanly across the screen */
        printf("\033[%d;1H\033[K", screenRow);

        for (int c = 0; c < 3; c++)
        {
            const char *line = columns[c][r];

            if (line[0] == '\0')
                continue;

            int screenCol = startCol + c * columnWidth;
            printf("\033[%d;%dH", screenRow, screenCol);

            /* Keep headings highlighted and all text left-aligned. */
            if (r == 0)
                printf("\033[1;96m%s\033[0m", line);
            else
                printf("%s", line);
        }
    }

    int footerRow = startRow + 12;
    if (footerRow < maxRow)
    {
        const char *tip = "Start typing to create/edit text  |  Ctrl+S Save  |  Ctrl+X Exit";
        int tipCol = (viewport.screenCols - (int)strlen(tip)) / 2 + 1;
        if (tipCol < 1) tipCol = 1;
        printf("\033[%d;1H\033[K\033[%d;%dH\033[90m%s\033[0m", footerRow, footerRow, tipCol, tip);
    }
}

static Buffer *getPaneBuffer(int paneIdx)
{
    if (paneIdx == splitLayout.activePane)
    {
        return &buffer;
    }
    int bIdx = splitLayout.panes[paneIdx].bufferIndex;
    if (bIdx == bufferManagerActiveIndex())
    {
        return &buffer;
    }
    FileBuffer *fb = bufferManagerGet(bIdx);
    if (fb)
        return &fb->doc;
    return &buffer;
}

static int getPaneRowOffset(int paneIdx)
{
    if (paneIdx == splitLayout.activePane)
        return viewport.rowOffset;
    return splitLayout.panes[paneIdx].rowOffset;
}

static int getPaneColOffset(int paneIdx)
{
    if (paneIdx == splitLayout.activePane)
        return viewport.colOffset;
    return splitLayout.panes[paneIdx].colOffset;
}

static int gutterWidthForDoc(const Buffer *doc, int paneWidth)
{
    if (!layoutState.showLineNumbers || paneWidth < 15)
        return 0;

    int n = (doc && doc->numRows > 0) ? doc->numRows : 1;
    int digits = 1;
    while (n >= 10)
    {
        n /= 10;
        digits++;
    }
    if (digits < 2)
        digits = 2;
    return digits + 1;
}

static int utf8CharLen(const char *s, int remaining)
{
    if (remaining <= 0)
        return 1;
    unsigned char c = (unsigned char)s[0];
    int len = 1;
    if ((c & 0x80) == 0)
        len = 1;
    else if ((c & 0xE0) == 0xC0)
        len = 2;
    else if ((c & 0xF0) == 0xE0)
        len = 3;
    else if ((c & 0xF8) == 0xF0)
        len = 4;
    if (len > remaining)
        len = remaining;
    return len;
}

static void applyCharColor(const Row *row, int fileRow, int fileCol, int highlight,
                           const TeamPeer *peer, int isActivePane, int *prevColor)
{
    if (highlight == 4)
    {
        if (*prevColor != 997 && peer)
        {
            printf("%s", teamworkPeerColorAnsi(peer->colorIndex));
            *prevColor = 997;
        }
        return;
    }
    if (highlight == 3)
    {
        if (*prevColor != 999)
        {
            printf("\033[7m");
            *prevColor = 999;
        }
        return;
    }
    if (highlight == 1)
    {
        if (*prevColor != HL_MATCH)
        {
            printf("%s", highlightColor(HL_MATCH));
            *prevColor = HL_MATCH;
        }
        return;
    }
    if (highlight == 2)
    {
        if (*prevColor != 998)
        {
            printf("\033[30;46m");
            *prevColor = 998;
        }
        return;
    }

    if (*prevColor == HL_MATCH || *prevColor == 998 || *prevColor == 999 || *prevColor == 997)
    {
        printf("\033[m");
        *prevColor = HL_NORMAL;
    }

    if (isActivePane && bracketMatchY >= 0 &&
        ((fileRow == bracketMatchY && fileCol == bracketMatchX) ||
         (fileRow == cursor.y && fileCol == cursor.x)))
    {
        if (*prevColor != HL_BRACKET_MATCH)
        {
            printf("%s", highlightColor(HL_BRACKET_MATCH));
            *prevColor = HL_BRACKET_MATCH;
        }
    }
    else if (row->hl && fileCol < row->size && fileCol < row->hlSize)
    {
        int hlType = row->hl[fileCol];
        if (hlType != *prevColor)
        {
            printf("%s", highlightColor(hlType));
            *prevColor = hlType;
        }
    }
    else if (*prevColor != HL_NORMAL)
    {
        printf("\033[m");
        *prevColor = HL_NORMAL;
    }
}

static void renderPaneTextRow(Buffer *doc, const char *filename, int fileRow, int colOffset,
                              int textCols, int isActivePane, int padEnd)
{
    if (textCols <= 0)
        return;

    if (!doc || fileRow < 0 || fileRow >= doc->numRows)
    {
        putchar('~');
        if (padEnd)
        {
            for (int s = 1; s < textCols; s++)
                putchar(' ');
        }
        return;
    }

    Row *row = &doc->rows[fileRow];
    if (!row->hl)
        highlightRow(row, fileRow);

    int tabStop = configTabWidth();
    if (tabStop < 1)
        tabStop = 4;

    const char *peerFile = filename ? filename : "";
    int visCol = 0;
    int printedCols = 0;
    int prevColor = -1;

    for (int fileCol = 0; fileCol < row->size && printedCols < textCols; )
    {
        char ch = row->chars[fileCol];
        if (ch == '\r')
        {
            fileCol++;
            continue;
        }

        int seqLen = (ch == '\t') ? 1 : utf8CharLen(&row->chars[fileCol], row->size - fileCol);

        int highlight = 0;
        const TeamPeer *peer = teamworkGetPeerAt(peerFile, fileRow, fileCol);
        if (peer)
        {
            highlight = 4;
        }
        else if (isActivePane && selectionContains(fileRow, fileCol))
        {
            highlight = 3;
        }
        else if (isActivePane && searchState.matchCount > 0 && searchState.length > 0)
        {
            int curRow = searchState.matchRows[searchState.currentMatch];
            int curCol = searchState.matchCols[searchState.currentMatch];
            if (fileRow == curRow && fileCol >= curCol && fileCol < curCol + searchState.length)
            {
                highlight = 1;
            }
            else
            {
                for (int m = 0; m < searchState.matchCount; m++)
                {
                    if (searchState.matchRows[m] == fileRow &&
                        fileCol >= searchState.matchCols[m] &&
                        fileCol < searchState.matchCols[m] + searchState.length)
                    {
                        highlight = 2;
                        break;
                    }
                }
            }
        }

        if (ch == '\t')
        {
            int tabSpaces = tabStop - (visCol % tabStop);
            for (int t = 0; t < tabSpaces && printedCols < textCols; t++)
            {
                if (visCol >= colOffset)
                {
                    applyCharColor(row, fileRow, fileCol, highlight, peer, isActivePane, &prevColor);
                    putchar(' ');
                    printedCols++;
                }
                visCol++;
            }
        }
        else
        {
            if (visCol >= colOffset)
            {
                applyCharColor(row, fileRow, fileCol, highlight, peer, isActivePane, &prevColor);
                fwrite(&row->chars[fileCol], 1, (size_t)seqLen, stdout);
                printedCols++;
            }
            visCol++;
        }

        fileCol += seqLen;
    }

    if (prevColor != HL_NORMAL && prevColor != -1)
        printf("\033[m");

    if (padEnd)
    {
        while (printedCols < textCols)
        {
            putchar(' ');
            printedCols++;
        }
    }
}

void refreshScreen(void)
{
    printf("\033[?25l");
    clock_t frameStart = 0;
    if (boostIsEnabled())
    {
        frameStart = clock();
    }

    if (welcomeSplashIsActive())
    {
        drawWelcomeSplash();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    /* Phase 9 — Source Control Interactive Views */
    if (gitDashboardIsActive())
    {
        gitDashboardDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    if (gitDiffViewerIsActive())
    {
        gitDiffViewerDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    if (gitLogViewerIsActive())
    {
        gitLogViewerDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    if (gitCommitDialogIsActive())
    {
        gitCommitDialogDraw();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (gitBranchModalIsActive())
    {
        gitBranchModalDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    if (gitStashModalIsActive())
    {
        gitStashModalDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    /* Phase 13 — Claw Ecosystem Modal */
    if (marketplaceIsActive())
    {
        marketplaceDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    /* Phase 14 — Swarm Intelligence Modal */
    if (swarmDashboardIsActive())
    {
        swarmDashboardDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    /* Phase 15 — Teamwork Modal */
    if (teamworkModalIsActive())
    {
        teamworkModalDraw();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    /* Phase 16 — Project Planning & Goals Modal */
    if (planDashboardIsActive())
    {
        planDashboardDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    /* Phase 17 — Turbo Boost HUD Modal */
    if (boostDashboardIsActive())
    {
        boostDashboardDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    /* Phase 18 — ClawOS System Diagnostics Modal */
    if (osDashboardIsActive())
    {
        osDashboardDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    /* Phase 12 — Advanced Platform Services Modals */
    if (dapDashboardIsActive())
    {
        dapDashboardDraw();
        printf("\033[?25l");
        fflush(stdout);
        return;
    }

    if (templateWizardIsActive())
    {
        templateWizardDraw();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (remotePromptIsActive())
    {
        remotePromptDraw();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    /* Phase 11 — Intelligent IDE Services Modal */
    if (lspReferencesIsActive())
    {
        lspReferencesDraw();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (projectOutputIsActive())
    {
        drawProjectOutput();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (projectDiagnosticsIsActive())
    {
        drawProjectDiagnostics();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (projectDashboardIsActive())
    {
        drawProjectDashboard();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (themeManagerMenu.active)
    {
        drawThemeManager();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }


    if (themeMakerMenu.active)
    {
        drawThemeMaker();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (statusBarSettingsMenu.active)
    {
        drawStatusBarSettings();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (layoutSettingsMenu.active)
    {
        drawLayoutSettings();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (explorerState.active)
    {
        printf("\033[2J");
        printf("\033[H");
        drawFileExplorer();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    if (fileSwitcherState.active)
    {
        printf("\033[2J");
        printf("\033[H");
        drawFileSwitcher();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

   if (pluginManager.active)
{
    printf("\033[2J");
    printf("\033[H");

    if (pluginManager.detailsView)
    {
        drawPluginDetails();
    }
    else
    {
        drawPluginManager();
    }

    printf("\033[?25h");
    fflush(stdout);

    return;
}

    if (symbolsIsActive())
    {
        drawSymbolNavigator();
        printf("\033[?25h");
        fflush(stdout);
        return;
    }

/* Clear only when terminal size changes */
if (lastRows != viewport.screenRows ||
    lastCols != viewport.screenCols)
{
    printf("\033[2J");
    printf("\033[H");

    lastRows = viewport.screenRows;
    lastCols = viewport.screenCols;

    if (splitIsActive())
        splitUpdateDimensions(viewport.screenRows, viewport.screenCols);
    scrollEditor();
}
else
{
    printf("\033[H");
}

    int showWelcome =
        (!splitIsActive() &&
         layoutState.showWelcome &&
         currentFile == NULL &&
         buffer.numRows == 1 &&
         buffer.rows != NULL &&
         buffer.rows[0].size == 0);

    if (showWelcome)
    {
        printf("\033[2J\033[H");

        drawWelcomeShortcuts();

        if (layoutState.showStatusBar)
        {
            printf("\033[%d;1H", viewport.screenRows - 1);
            drawStatusBar();
        }

        printf("\033[%d;1H\033[K", viewport.screenRows);
        printf("%s", editorStatusMessage());

        printf("\033[?25h");
        fflush(stdout);
        return;
    }

    int gutter = layoutState.showLineNumbers ? viewport.gutterWidth : 0;
    int textCols = viewport.screenCols - gutter;
    int leftPadding = 0;

    if(layoutState.centeredMode && !layoutState.wideMode)
    {
        const int centeredWidth = 100;
        int availableWidth = viewport.screenCols - gutter;

        if(availableWidth > centeredWidth)
            textCols = centeredWidth;
        else
            textCols = availableWidth;

        if(textCols < 1)
        textCols = 1;

        leftPadding = (viewport.screenCols - gutter - textCols)/2;
    }

    if (textCols < 1)
        textCols = 1;

    int termRows = terminalIsActive() ? integratedTerminal.height : 0;
    int bottomRows = layoutState.showStatusBar ? 2 : 1;
    int editRows = viewport.screenRows - bottomRows - termRows;
    if (editRows < 1)
        editRows = 1;

    if (splitIsActive())
        splitUpdateDimensions(viewport.screenRows, viewport.screenCols);

    for (int i = 0; i < editRows; i++)
    {
        if (splitIsActive() && splitGetMode() == SPLIT_VERTICAL)
        {
            int w0 = splitLayout.panes[0].width;
            Buffer *doc0 = getPaneBuffer(0);
            int g0 = gutterWidthForDoc(doc0, w0);
            int textCols0 = w0 - g0;
            int fileRow0 = getPaneRowOffset(0) + i;
            FileBuffer *fb0 = bufferManagerGet(splitLayout.panes[0].bufferIndex);
            const char *file0 = (splitLayout.activePane == 0) ? currentFile
                                : (fb0 && fb0->filename[0] != '\0' ? fb0->filename : NULL);

            int w1 = splitLayout.panes[1].width;
            Buffer *doc1 = getPaneBuffer(1);
            int g1 = gutterWidthForDoc(doc1, w1);
            int textCols1 = w1 - g1;
            int fileRow1 = getPaneRowOffset(1) + i;
            FileBuffer *fb1 = bufferManagerGet(splitLayout.panes[1].bufferIndex);
            const char *file1 = (splitLayout.activePane == 1) ? currentFile
                                : (fb1 && fb1->filename[0] != '\0' ? fb1->filename : NULL);

            printf("\033[K");

            /* Pane 0 Gutter */
            if (g0 > 0)
            {
                if (fileRow0 >= 0 && fileRow0 < doc0->numRows)
                {
                    int showGit0 = (file0 && currentFile && strcmp(file0, currentFile) == 0);
                    int gitHl = showGit0 ? gitGutterGetLineStatus(fileRow0 + 1) : GIT_GUTTER_NONE;
                    if (bookmarkIsBookmarked(fileRow0))
                        printf("\033[1;33m%*d*\033[m", g0 - 1, fileRow0 + 1);
                    else if (gitHl == GIT_GUTTER_ADDED)
                        printf("\033[1;32m%*d+\033[m", g0 - 1, fileRow0 + 1);
                    else if (gitHl == GIT_GUTTER_MODIFIED)
                        printf("\033[1;33m%*d~\033[m", g0 - 1, fileRow0 + 1);
                    else if (gitHl == GIT_GUTTER_DELETED)
                        printf("\033[1;31m%*d_\033[m", g0 - 1, fileRow0 + 1);
                    else
                        printf("\033[90m%*d \033[m", g0 - 1, fileRow0 + 1);
                }
                else
                {
                    printf("%*s", g0, "");
                }
            }

            /* Pane 0 Text (padded to textCols0) */
            renderPaneTextRow(doc0, file0, fileRow0, getPaneColOffset(0), textCols0, (splitLayout.activePane == 0), 1);

            /* Vertical Divider */
            printf("\033[90m│\033[0m");

            /* Pane 1 Gutter */
            if (g1 > 0)
            {
                if (fileRow1 >= 0 && fileRow1 < doc1->numRows)
                {
                    int showGit1 = (file1 && currentFile && strcmp(file1, currentFile) == 0);
                    int gitHl = showGit1 ? gitGutterGetLineStatus(fileRow1 + 1) : GIT_GUTTER_NONE;
                    if (bookmarkIsBookmarked(fileRow1))
                        printf("\033[1;33m%*d*\033[m", g1 - 1, fileRow1 + 1);
                    else if (gitHl == GIT_GUTTER_ADDED)
                        printf("\033[1;32m%*d+\033[m", g1 - 1, fileRow1 + 1);
                    else if (gitHl == GIT_GUTTER_MODIFIED)
                        printf("\033[1;33m%*d~\033[m", g1 - 1, fileRow1 + 1);
                    else if (gitHl == GIT_GUTTER_DELETED)
                        printf("\033[1;31m%*d_\033[m", g1 - 1, fileRow1 + 1);
                    else
                        printf("\033[90m%*d \033[m", g1 - 1, fileRow1 + 1);
                }
                else
                {
                    printf("%*s", g1, "");
                }
            }

            /* Pane 1 Text */
            renderPaneTextRow(doc1, file1, fileRow1, getPaneColOffset(1), textCols1, (splitLayout.activePane == 1), 0);
            printf("\r\n");
            continue;
        }

        if (splitIsActive() && splitGetMode() == SPLIT_HORIZONTAL)
        {
            if (i == splitLayout.panes[0].height)
            {
                FileBuffer *fb0 = bufferManagerGet(splitLayout.panes[0].bufferIndex);
                FileBuffer *fb1 = bufferManagerGet(splitLayout.panes[1].bufferIndex);
                char title[512];
                int titleLen = snprintf(title, sizeof(title),
                                        "--- Pane 1: %s %s--- Pane 2: %s %s---",
                                        fb0 ? fb0->displayName : "[Untitled]",
                                        splitLayout.activePane == 0 ? "(Active) " : "",
                                        fb1 ? fb1->displayName : "[Untitled]",
                                        splitLayout.activePane == 1 ? "(Active) " : "");
                if (titleLen > viewport.screenCols)
                    titleLen = viewport.screenCols;
                printf("\033[K\033[7m%.*s", titleLen, title);
                for (int p = titleLen; p < viewport.screenCols; p++)
                    putchar('-');
                printf("\033[0m\r\n");
                continue;
            }
        }

        int paneIdx = 0;
        int fileRow = viewport.rowOffset + i;
        if (splitIsActive() && splitGetMode() == SPLIT_HORIZONTAL)
        {
            if (i < splitLayout.panes[0].height)
            {
                paneIdx = 0;
                fileRow = getPaneRowOffset(0) + i;
            }
            else
            {
                paneIdx = 1;
                fileRow = getPaneRowOffset(1) + (i - splitLayout.panes[0].height - 1);
            }
        }

        Buffer *curDoc = splitIsActive() ? getPaneBuffer(paneIdx) : &buffer;
        int colOff = splitIsActive() ? getPaneColOffset(paneIdx) : viewport.colOffset;
        int isActive = splitIsActive() ? (splitLayout.activePane == paneIdx) : 1;
        FileBuffer *fbCur = splitIsActive() ? bufferManagerGet(splitLayout.panes[paneIdx].bufferIndex) : NULL;
        const char *paneFile = (!splitIsActive() || isActive)
                                   ? currentFile
                                   : (fbCur && fbCur->filename[0] != '\0' ? fbCur->filename : NULL);
        int paneGutter = splitIsActive() ? gutterWidthForDoc(curDoc, viewport.screenCols) : gutter;
        int paneTextCols = splitIsActive() ? (viewport.screenCols - paneGutter) : textCols;
        if (paneTextCols < 1)
            paneTextCols = 1;

        printf("\033[K");

        if (!showWelcome && leftPadding > 0)
            printf("%*s", leftPadding, "");

        /* Draw line number gutter */
        if (paneGutter > 0)
        {
            if (fileRow >= 0 && fileRow < curDoc->numRows)
            {
                int showGit = !splitIsActive() || (paneFile && currentFile && strcmp(paneFile, currentFile) == 0);
                int gitHl = showGit ? gitGutterGetLineStatus(fileRow + 1) : GIT_GUTTER_NONE;
                int dapHl = paneFile ? dapGutterStatus(paneFile, fileRow + 1) : DAP_GUTTER_NONE;
                int lspHl = paneFile ? lspGutterStatus(paneFile, fileRow + 1) : 0;

                if (dapHl == DAP_GUTTER_EXEC_POINT || dapHl == DAP_GUTTER_BREAK_AND_EXEC)
                {
                    printf("\033[1;33m%*d>\033[m", paneGutter - 1, fileRow + 1);
                }
                else if (dapHl == DAP_GUTTER_BREAKPOINT)
                {
                    printf("\033[1;31m%*dB\033[m", paneGutter - 1, fileRow + 1);
                }
                else if (lspHl == LSP_SEVERITY_ERROR)
                {
                    printf("\033[1;31m%*dE\033[m", paneGutter - 1, fileRow + 1);
                }
                else if (lspHl == LSP_SEVERITY_WARNING)
                {
                    printf("\033[1;33m%*dW\033[m", paneGutter - 1, fileRow + 1);
                }
                else if (bookmarkIsBookmarked(fileRow))
                {
                    printf("\033[1;33m%*d*\033[m", paneGutter - 1, fileRow + 1);
                }
                else if (gitHl == GIT_GUTTER_ADDED)
                {
                    printf("\033[1;32m%*d+\033[m", paneGutter - 1, fileRow + 1);
                }
                else if (gitHl == GIT_GUTTER_MODIFIED)
                {
                    printf("\033[1;33m%*d~\033[m", paneGutter - 1, fileRow + 1);
                }
                else if (gitHl == GIT_GUTTER_DELETED)
                {
                    printf("\033[1;31m%*d_\033[m", paneGutter - 1, fileRow + 1);
                }
                else
                {
                    printf("\033[90m%*d \033[m", paneGutter - 1, fileRow + 1);
                }
            }
            else
            {
                printf("%*s", paneGutter, "");
            }
        }

        renderPaneTextRow(curDoc, paneFile, fileRow, colOff, paneTextCols, isActive, 0);
        printf("\r\n");
    }

    if (terminalIsActive())
    {
        drawTerminalPanel(editRows + 1, termRows);
    }

    if (layoutState.showStatusBar)
    {
        printf("\033[%d;1H\033[K", viewport.screenRows - 1);
        drawStatusBar();
    }

    printf("\033[%d;1H\033[K", viewport.screenRows);

    if (savePrompt.active)
    {
        printf(
            "Save as: %s",
            savePrompt.filename
        );
    }
    else if (gotoPrompt.active)
    {
        printf(
            "Go to line: %s",
            gotoPrompt.input
        );
    }
    else if (searchState.active)
    {
        if (searchState.replaceMode)
        {
            printf(
                "Replace: %s",
                searchState.replacement
            );
        }
        else
        {
            printf(
                "Search: %s",
                searchState.query
            );
        }
    }
    else
    {
        printf(
            "%s",
            editorStatusMessage()
        );
    }

    if (terminalIsActive())
    {
        int promptRow = editRows + termRows;
        printf(
            "\033[%d;%dH",
            promptRow,
            (int)strlen("claw:~$ ") + integratedTerminal.cursorCol + 1
        );
    }
    else if (savePrompt.active)
    {
        printf(
            "\033[%d;%dH",
            viewport.screenRows,
            (int)strlen("Save as: ") + savePrompt.length + 1
        );
    }
    else if (gotoPrompt.active)
    {
        printf(
            "\033[%d;%dH",
            viewport.screenRows,
            (int)strlen("Go to line: ") + gotoPrompt.length + 1
        );
    }
    else if (searchState.active)
    {
        if (searchState.replaceMode)
        {
            printf(
                "\033[%d;%dH",
                viewport.screenRows,
                (int)strlen("Replace: ") + searchState.replacementLength + 1
            );
        }
        else
        {
            printf(
                "\033[%d;%dH",
                viewport.screenRows,
                (int)strlen("Search: ") + searchState.length + 1
            );
        }
    }
    else
    {
        int visX = (cursor.y >= 0 && cursor.y < buffer.numRows && buffer.rows)
                       ? viewportVisualCol(&buffer.rows[cursor.y], cursor.x)
                       : cursor.x;
        int screenRow = cursor.y - viewport.rowOffset + 1;
        int screenCol = visX - viewport.colOffset + gutter + leftPadding + 1;

        if (splitIsActive())
        {
            if (splitGetMode() == SPLIT_HORIZONTAL)
            {
                int paneGutter = gutterWidthForDoc(&buffer, viewport.screenCols);
                screenCol = visX - viewport.colOffset + paneGutter + 1;
                if (splitLayout.activePane == 0)
                {
                    screenRow = cursor.y - viewport.rowOffset + 1;
                    if (screenRow > splitLayout.panes[0].height)
                        screenRow = splitLayout.panes[0].height;
                }
                else
                {
                    screenRow = cursor.y - viewport.rowOffset + splitLayout.panes[0].height + 2;
                    if (screenRow > editRows)
                        screenRow = editRows;
                    if (screenRow < splitLayout.panes[0].height + 2)
                        screenRow = splitLayout.panes[0].height + 2;
                }
            }
            else if (splitGetMode() == SPLIT_VERTICAL)
            {
                int g0 = gutterWidthForDoc(getPaneBuffer(0), splitLayout.panes[0].width);
                int g1 = gutterWidthForDoc(getPaneBuffer(1), splitLayout.panes[1].width);
                if (splitLayout.activePane == 0)
                {
                    screenRow = cursor.y - viewport.rowOffset + 1;
                    screenCol = visX - viewport.colOffset + g0 + 1;
                    if (screenCol < g0 + 1)
                        screenCol = g0 + 1;
                    if (screenCol > splitLayout.panes[0].width)
                        screenCol = splitLayout.panes[0].width;
                }
                else
                {
                    screenRow = cursor.y - viewport.rowOffset + 1;
                    int minCol1 = splitLayout.panes[0].width + 1 + g1 + 1;
                    screenCol = splitLayout.panes[0].width + 1 + g1 + (visX - viewport.colOffset) + 1;
                    if (screenCol < minCol1)
                        screenCol = minCol1;
                    if (screenCol > viewport.screenCols)
                        screenCol = viewport.screenCols;
                }
            }
        }

        if (screenRow < 1)
            screenRow = 1;
        if (screenRow > viewport.screenRows)
            screenRow = viewport.screenRows;

        if (screenCol < 1)
            screenCol = 1;
        if (screenCol > viewport.screenCols)
            screenCol = viewport.screenCols;

        printf(
            "\033[%d;%dH",
            screenRow,
            screenCol
        );
    }

    if (lspHoverIsActive())
        lspHoverDraw();
    if (lspCodeActionsIsActive())
        lspCodeActionsDraw();
    if (lspCompletionIsActive())
        lspCompletionDraw();

    if (boostIsEnabled())
    {
        clock_t frameEnd = clock();
        long long frameUs = (long long)((frameEnd - frameStart) * 1000000 / CLOCKS_PER_SEC);
        if (frameUs <= 0) frameUs = 120;
        boostRecordRender(frameUs, viewport.screenRows, 0, 0, 0);
    }

    printf("\033[?25h");
    fflush(stdout);
}
void drawPluginManager(void)
{
    printf("\033[H");

    printf("Plugin Dashboard\r\n");
    printf("======================================================================\r\n\r\n");

    printf(
        " ID  Name                Version   Status      Commands\r\n"
    );

    printf(
        " ---------------------------------------------------------------------\r\n"
    );

    int enabledCount = 0;
    int disabledCount = 0;

    for (int i = 0; i < pluginCount(); i++)
    {
        Plugin *p = pluginGet(i);

        if (!p)
            continue;

        if (p->enabled)
            enabledCount++;
        else
            disabledCount++;

        printf(
            "%c%-2d  %-18s  %-8s  %-10s  %-8d\r\n",
            (i == pluginManager.selected)
                ? '>'
                : ' ',
            i,
            p->name,
            p->version,
            p->enabled
                ? "Enabled"
                : "Disabled",
            p->commandRuns
        );
    }

    printf(
        "\r\n ---------------------------------------------------------------------\r\n"
    );

    printf(
        " Loaded : %d\r\n",
        pluginCount()
    );

    printf(
        " Enabled: %d\r\n",
        enabledCount
    );

    printf(
        " Disabled: %d\r\n",
        disabledCount
    );

    printf("\r\n");

    const char *status =
        editorStatusMessage();

    if (status && status[0])
    {
        printf(
            " Status : %s\r\n",
            status
        );
    }

    printf("\r\n");

    printf(
        " [↑↓] Navigate   [Enter] Details   [Space] Toggle\r\n"
    );

    printf(
        " [r] Reload      [h] Health        [Esc] Return\r\n"
    );
}

void drawPluginDetails(void)
{
    printf("\033[H");

    Plugin *p =
        pluginGet(
            pluginManager.selected
        );

    if (!p)
    {
        printf(
            "No plugin selected\r\n"
        );

        return;
    }

    printf(
        "Plugin Details\r\n"
    );

    printf(
        "====================================================================\r\n\r\n"
    );

    /* ================================================================ */
    /* General Information */
    /* ================================================================ */

    printf(
        "General Information\r\n"
    );

    printf(
        "--------------------------------------------------------------------\r\n"
    );

    printf(
        "%-20s %s\r\n",
        "Name",
        p->name
    );

    printf(
        "%-20s %s\r\n",
        "Version",
        p->version
    );

    printf(
        "%-20s %s\r\n",
        "Status",
        p->enabled
            ? "Enabled"
            : "Disabled"
    );

    printf(
        "%-20s %s\r\n",
        "Author",
        p->author[0]
            ? p->author
            : "Claw Team"
    );

    printf(
        "%-20s %s\r\n",
        "Command",
        p->command[0]
            ? p->command
            : "-"
    );

    printf(
        "%-20s %s\r\n",
        "File",
        p->filename
    );

    printf(
        "%-20s %s\r\n",
        "Autoload",
        p->autoLoad
            ? "Enabled"
            : "Disabled"
    );

    printf(
        "%-20s %s\r\n",
        "Events",
        p->allowEvents
            ? "Enabled"
            : "Disabled"
    );

    printf("\r\n");

    /* ================================================================ */
    /* Statistics */
    /* ================================================================ */

    printf(
        "Statistics\r\n"
    );

    printf(
        "--------------------------------------------------------------------\r\n"
    );

    printf(
        "%-20s %d\r\n",
        "Load Count",
        p->loadCount
    );

    printf(
        "%-20s %d\r\n",
        "Commands Executed",
        p->commandRuns
    );

    printf(
        "%-20s %d\r\n",
        "Event Count",
        p->eventCount
    );

    printf(
        "%-20s %d\r\n",
        "Startup Hooks",
        p->startupHooks
    );

    printf(
        "%-20s %d\r\n",
        "Save Hooks",
        p->saveHooks
    );

    printf(
        "%-20s %d\r\n",
        "Search Hooks",
        p->searchHooks
    );

    printf(
        "%-20s %d\r\n",
        "Exit Hooks",
        p->exitHooks
    );

    printf("\r\n");

    /* ================================================================ */
    /* Health */
    /* ================================================================ */

    printf(
        "Health\r\n"
    );

    printf(
        "--------------------------------------------------------------------\r\n"
    );

    printf(
        "%-20s %s\r\n",
        "State",
        p->healthy
            ? "Healthy"
            : "Warning"
    );

    printf(
        "%-20s %d%%\r\n",
        "Health Score",
        p->healthScore
    );

    printf(
        "%-20s %d\r\n",
        "Warnings",
        p->warningCount
    );

    printf(
        "%-20s %d\r\n",
        "Errors",
        p->errorCount
    );

    printf(
        "%-20s %s\r\n",
        "Last Reload",
        "Success"
    );

    printf("\r\n");

    /* ================================================================ */
    /* Controls */
    /* ================================================================ */

    printf(
        "Controls\r\n"
    );

    printf(
        "--------------------------------------------------------------------\r\n"
    );

    printf(
        "[Space] Toggle Plugin\r\n"
    );

    printf(
        "[a]     Toggle Autoload\r\n"
    );

    printf(
        "[e]     Toggle Events\r\n"
    );

    printf(
        "[r]     Reload Plugin\r\n"
    );

    printf(
        "[h]     Health Check\r\n"
    );

    printf(
        "[Esc]   Back To Dashboard\r\n"
    );
}

void drawFileExplorer(void)
{
    int maxCols = viewport.screenCols > 0 ? viewport.screenCols : 80;
    int ruleLen = maxCols < 70 ? maxCols : 70;
    printf("\033[H");
    printf("\033[1;36m Claw Workspace File Explorer\033[m\r\n");
    for (int r = 0; r < ruleLen; r++) putchar('=');
    printf("\r\n");
    printf(" Current: \033[1m%.*s\033[m\r\n", maxCols > 10 ? maxCols - 10 : 1, explorerState.currentDir);
    for (int r = 0; r < ruleLen; r++) putchar('-');
    printf("\r\n");

    int maxDisplay = viewport.screenRows - 8;
    if (maxDisplay < 1)
        maxDisplay = 1;

    int start = explorerState.selectedIndex - (maxDisplay / 2);
    if (start < 0)
        start = 0;
    if (start + maxDisplay > explorerState.count)
        start = explorerState.count > maxDisplay ? explorerState.count - maxDisplay : 0;

    int end = start + maxDisplay;
    if (end > explorerState.count)
        end = explorerState.count;

    if (explorerState.count == 0)
    {
        printf(" (empty directory)\r\n");
    }

    for (int i = start; i < end; i++)
    {
        ExplorerEntry *e = &explorerState.entries[i];
        char cursorChar = (i == explorerState.selectedIndex) ? '>' : ' ';

        if (i == explorerState.selectedIndex)
            printf("\033[7m");

        char lineBuf[600];
        if (e->isDir)
            snprintf(lineBuf, sizeof(lineBuf), " %c [DIR]  %-40s", cursorChar, e->name);
        else
            snprintf(lineBuf, sizeof(lineBuf), " %c [FILE] %-40s  %6ld B", cursorChar, e->name, e->sizeBytes);

        printf("%.*s\r\n", maxCols, lineBuf);

        if (i == explorerState.selectedIndex)
            printf("\033[m");
    }

    for (int i = end - start; i < maxDisplay; i++)
    {
        printf("\r\n");
    }

    for (int r = 0; r < ruleLen; r++) putchar('-');
    printf("\r\n");
    printf("%.*s\r\n", maxCols, " [Enter] Open/Descend  [Bksp/Left] Parent Dir  [Up/Down] Nav  [Esc] Close");
    if (explorerState.count > 0)
    {
        int cursorLine = 5 + (explorerState.selectedIndex - start);
        printf("\033[%d;2H", cursorLine);
    }
}

void drawFileSwitcher(void)
{
    int maxCols = viewport.screenCols > 0 ? viewport.screenCols : 80;
    int ruleLen = maxCols < 70 ? maxCols : 70;
    printf("\033[H");
    printf("\033[1;35m Quick File Switcher\033[m\r\n");
    for (int r = 0; r < ruleLen; r++) putchar('=');
    printf("\r\n");
    printf(" Filter: \033[1m%.*s\033[m_\r\n", maxCols > 10 ? maxCols - 10 : 1, fileSwitcherState.query);
    for (int r = 0; r < ruleLen; r++) putchar('-');
    printf("\r\n");

    int maxDisplay = viewport.screenRows - 8;
    if (maxDisplay < 1)
        maxDisplay = 1;

    if (fileSwitcherState.filteredCount == 0)
    {
        printf(" (no matching files)\r\n");
    }

    int start = fileSwitcherState.selectedIndex - (maxDisplay / 2);
    if (start < 0)
        start = 0;
    if (start + maxDisplay > fileSwitcherState.filteredCount)
        start = fileSwitcherState.filteredCount > maxDisplay ? fileSwitcherState.filteredCount - maxDisplay : 0;

    int end = start + maxDisplay;
    if (end > fileSwitcherState.filteredCount)
        end = fileSwitcherState.filteredCount;

    for (int i = start; i < end; i++)
    {
        int realIdx = fileSwitcherState.filteredIndices[i];
        const char *path = fileSwitcherState.allFiles[realIdx];
        char cursorChar = (i == fileSwitcherState.selectedIndex) ? '>' : ' ';

        if (i == fileSwitcherState.selectedIndex)
            printf("\033[7m");

        char lineBuf[1100];
        snprintf(lineBuf, sizeof(lineBuf), " %c %-60s", cursorChar, path);
        printf("%.*s\r\n", maxCols, lineBuf);

        if (i == fileSwitcherState.selectedIndex)
            printf("\033[m");
    }

    for (int i = end - start; i < maxDisplay; i++)
    {
        printf("\r\n");
    }

    for (int r = 0; r < ruleLen; r++) putchar('-');
    printf("\r\n");
    printf("%.*s\r\n", maxCols, " [Enter] Select  [Up/Down] Navigate  [Type to Filter]  [Esc] Cancel");
    printf("\033[3;%dH", (int)strlen(" Filter: ") + (int)strlen(fileSwitcherState.query) + 1);
}