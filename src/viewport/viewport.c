#include <sys/ioctl.h>
#include <unistd.h>

#include "viewport.h"
#include "cursor.h"
#include "config.h"
#include "buffer.h"
#include "layout.h"
#include "split.h"
#include "terminal.h"
#define HSCROLL_MARGIN 10
extern Cursor cursor;
extern Buffer buffer;
Viewport viewport;

static void getWindowSize(int *rows, int *cols)
{
    struct winsize ws;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 ||
        ws.ws_row == 0 || ws.ws_col == 0)
    {
        *rows = 24;
        *cols = 80;
        return;
    }

    *rows = ws.ws_row;
    *cols = ws.ws_col;
}

int viewportVisualCol(const Row *row, int byteCol)
{
    if (!row || !row->chars || byteCol <= 0)
        return 0;

    int limit = byteCol;
    if (limit > row->size)
        limit = row->size;

    int tabStop = configTabWidth();
    if (tabStop < 1)
        tabStop = 4;

    int vis = 0;
    for (int i = 0; i < limit; i++)
    {
        unsigned char c = (unsigned char)row->chars[i];
        if (c == '\r')
            continue;
        if (c == '\t')
            vis += tabStop - (vis % tabStop);
        else if ((c & 0xC0) != 0x80)
            vis++;
    }
    return vis;
}

void viewportInit(void)
{
    getWindowSize(
        &viewport.screenRows,
        &viewport.screenCols
    );

    viewport.rowOffset = 0;
    viewport.colOffset = 0;
    viewport.gutterWidth = 0;
}

void scrollEditor(void)
{
    int termRows = terminalIsActive() ? integratedTerminal.height : 0;
    int bottomRows = layoutState.showStatusBar ? 2 : 1;
    int availRows = viewport.screenRows - bottomRows - termRows;
    int availCols = viewport.screenCols - viewport.gutterWidth;

    if (splitIsActive())
    {
        EditorPane *ap = splitGetActivePane();
        if (ap)
        {
            availRows = ap->height;
            int paneGutter = (layoutState.showLineNumbers && ap->width >= 15) ? viewport.gutterWidth : 0;
            availCols = ap->width - paneGutter;
        }
    }
    else if (layoutState.centeredMode && !layoutState.wideMode)
    {
        const int centeredWidth = 100;
        if (availCols > centeredWidth)
            availCols = centeredWidth;
    }

    if (availRows < 1)
        availRows = 1;
    if (availCols < 1)
        availCols = 1;

    /* Vertical scrolling */
    if (cursor.y < viewport.rowOffset)
        viewport.rowOffset = cursor.y;

    if (cursor.y >= viewport.rowOffset + availRows)
    {
        viewport.rowOffset = cursor.y - availRows + 1;
    }

    if (viewport.rowOffset < 0)
        viewport.rowOffset = 0;

    /* Horizontal scrolling in visual display columns */
    int visX = (cursor.y >= 0 && cursor.y < buffer.numRows && buffer.rows)
                   ? viewportVisualCol(&buffer.rows[cursor.y], cursor.x)
                   : cursor.x;

    int hMargin = HSCROLL_MARGIN;
    if (hMargin > availCols / 3)
        hMargin = availCols / 3;
    if (hMargin < 0)
        hMargin = 0;

    if (visX < viewport.colOffset + hMargin)
    {
        viewport.colOffset = visX - hMargin;
        if (viewport.colOffset < 0)
            viewport.colOffset = 0;
    }

    if (visX >= viewport.colOffset + availCols - hMargin)
    {
        viewport.colOffset = visX - availCols + hMargin + 1;
        if (viewport.colOffset < 0)
            viewport.colOffset = 0;
    }
}

static int digitCount(int n)
{
    int count = 1;

    while (n >= 10)
    {
        n /= 10;
        count++;
    }

    return count;
}

void viewportUpdateSize(void)
{
    getWindowSize(
        &viewport.screenRows,
        &viewport.screenCols
    );

    /* Compute gutter width: digits for the largest line number + separator. */
    if (layoutState.showLineNumbers)
    {
        int digits = digitCount(buffer.numRows);

        if (digits < 2)
            digits = 2;

        /* digits + one space + separator bar + one space */
        viewport.gutterWidth = digits + 1;
    }
    else
    {
        viewport.gutterWidth = 0;
    }
}