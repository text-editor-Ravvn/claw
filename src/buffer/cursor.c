#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "cursor.h"
#include "buffer.h"

Cursor cursor = {0, 0, 0};
int bracketMatchX = -1;
int bracketMatchY = -1;

extern Buffer buffer;

/* Weak hooks so standalone unit tests that omit history.c/search.c/row.c still link. */
__attribute__((weak)) void historyPushDelete(int row, int col, char ch)
{
    (void)row;
    (void)col;
    (void)ch;
}

__attribute__((weak)) void historyPushJoin(int row, int col)
{
    (void)row;
    (void)col;
}

__attribute__((weak)) void refreshSearchMatches(void)
{
}

__attribute__((weak)) void insertChar(char c)
{
    (void)c;
}

__attribute__((weak)) void splitLineAtCursor(void)
{
}

/* Sticky horizontal column tracking across vertical movements. */
static int stickyLastX = -1;
static int stickyLastY = -1;
static int stickyDesiredX = 0;

static void syncStickyColumn(void)
{
    int x = (cursor.x < 0) ? 0 : cursor.x;
    cursor.desiredX = x;
    stickyDesiredX = x;
    stickyLastX = cursor.x;
    stickyLastY = cursor.y;
}

static int isUtf8Continuation(unsigned char c)
{
    return (c & 0xC0) == 0x80;
}

static int snapToUtf8BoundaryLeft(const Row *row, int x)
{
    if (!row || !row->chars || row->size <= 0)
        return 0;
    if (x < 0)
        return 0;
    if (x > row->size)
        x = row->size;
    while (x > 0 && x < row->size && isUtf8Continuation((unsigned char)row->chars[x]))
        x--;
    return x;
}

static int isWordDelim(char c)
{
    switch (c)
    {
        case '(': case ')':
        case '[': case ']':
        case '{': case '}':
        case ',': case ';':
        case '.': case ':':
        case '"': case '\'':
        case '+': case '-':
        case '*': case '/':
        case '=': case '<':
        case '>': case '&':
        case '|': case '^':
        case '%': case '!':
        case '~':
            return 1;
        default:
            return 0;
    }
}

static void clampCursorY(void)
{
    if (buffer.numRows <= 0 || !buffer.rows)
    {
        cursor.y = 0;
        cursor.x = 0;
        return;
    }
    if (cursor.y < 0)
        cursor.y = 0;
    if (cursor.y >= buffer.numRows)
        cursor.y = buffer.numRows - 1;
}

void moveCursorLeft(void)
{
    if (buffer.numRows <= 0 || !buffer.rows)
    {
        cursor.x = 0;
        cursor.y = 0;
        syncStickyColumn();
        return;
    }

    clampCursorY();
    Row *row = &buffer.rows[cursor.y];

    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > row->size)
        cursor.x = row->size;

    if (cursor.x > 0)
    {
        cursor.x--;
        int steps = 0;
        while (cursor.x > 0 && steps < 3 &&
               isUtf8Continuation((unsigned char)row->chars[cursor.x]))
        {
            cursor.x--;
            steps++;
        }
    }

    syncStickyColumn();
}

void moveCursorRight(void)
{
    /* The cursor may sit immediately after the final character. */
    if (buffer.numRows <= 0 || !buffer.rows)
        return;

    clampCursorY();
    Row *row = &buffer.rows[cursor.y];

    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > row->size)
        cursor.x = row->size;

    if (cursor.x < row->size)
    {
        cursor.x++;
        int steps = 0;
        while (cursor.x < row->size && steps < 3 &&
               isUtf8Continuation((unsigned char)row->chars[cursor.x]))
        {
            cursor.x++;
            steps++;
        }
    }

    syncStickyColumn();
}

static void moveCursorVertical(int delta)
{
    if (buffer.numRows <= 0 || !buffer.rows)
        return;

    clampCursorY();

    /* Capture current horizontal position if cursor moved outside vertical nav. */
    if (cursor.x != stickyLastX || cursor.y != stickyLastY)
    {
        stickyDesiredX = (cursor.x < 0) ? 0 : cursor.x;
        cursor.desiredX = stickyDesiredX;
    }

    int targetY = cursor.y + delta;
    if (targetY < 0)
        targetY = 0;
    if (targetY >= buffer.numRows)
        targetY = buffer.numRows - 1;

    cursor.y = targetY;

    Row *row = &buffer.rows[cursor.y];
    int targetX = stickyDesiredX;
    if (targetX < 0)
        targetX = 0;
    if (targetX > row->size)
        targetX = row->size;
    targetX = snapToUtf8BoundaryLeft(row, targetX);

    cursor.x = targetX;
    cursor.desiredX = stickyDesiredX;
    stickyLastX = cursor.x;
    stickyLastY = cursor.y;
}

void moveCursorUp(void)
{
    moveCursorVertical(-1);
}

void moveCursorDown(void)
{
    moveCursorVertical(1);
}

void moveCursorPageUp(int pageSize)
{
    if (pageSize <= 0)
        pageSize = 20;
    moveCursorVertical(-pageSize);
}

void moveCursorPageDown(int pageSize)
{
    if (pageSize <= 0)
        pageSize = 20;
    moveCursorVertical(pageSize);
}

void moveCursorToFileStart(void)
{
    cursor.y = 0;
    cursor.x = 0;
    syncStickyColumn();
}

void moveCursorToFileEnd(void)
{
    if (buffer.numRows <= 0 || !buffer.rows)
    {
        cursor.y = 0;
        cursor.x = 0;
    }
    else
    {
        cursor.y = buffer.numRows - 1;
        cursor.x = buffer.rows[cursor.y].size;
    }
    syncStickyColumn();
}

void moveCursorWordLeft(void)
{
    if (buffer.numRows <= 0 || !buffer.rows)
        return;

    clampCursorY();

    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > buffer.rows[cursor.y].size)
        cursor.x = buffer.rows[cursor.y].size;

    if (cursor.x <= 0 && cursor.y <= 0)
    {
        cursor.x = 0;
        syncStickyColumn();
        return;
    }

    /* Cross to previous line's end and continue to its last word. */
    if (cursor.x <= 0)
    {
        cursor.y--;
        cursor.x = buffer.rows[cursor.y].size;
    }

    Row *row = &buffer.rows[cursor.y];
    int x = cursor.x;

    /* Skip whitespace going left */
    while (x > 0 && (row->chars[x - 1] == ' ' || row->chars[x - 1] == '\t'))
        x--;

    if (x > 0)
    {
        if (isWordDelim(row->chars[x - 1]))
        {
            while (x > 0 && isWordDelim(row->chars[x - 1]))
                x--;
        }
        else
        {
            while (x > 0 &&
                   row->chars[x - 1] != ' ' &&
                   row->chars[x - 1] != '\t' &&
                   !isWordDelim(row->chars[x - 1]))
            {
                x--;
            }
        }
    }

    cursor.x = snapToUtf8BoundaryLeft(row, x);
    syncStickyColumn();
}

void moveCursorWordRight(void)
{
    if (buffer.numRows <= 0 || !buffer.rows)
        return;

    clampCursorY();
    Row *row = &buffer.rows[cursor.y];

    if (cursor.x < 0)
        cursor.x = 0;

    if (cursor.x >= row->size)
    {
        if (cursor.y < buffer.numRows - 1)
        {
            cursor.y++;
            cursor.x = 0;
        }
        syncStickyColumn();
        return;
    }

    int x = cursor.x;

    if (isWordDelim(row->chars[x]))
    {
        while (x < row->size && isWordDelim(row->chars[x]))
            x++;
    }
    else
    {
        while (x < row->size &&
               row->chars[x] != ' ' &&
               row->chars[x] != '\t' &&
               !isWordDelim(row->chars[x]))
        {
            x++;
        }
    }

    /* Skip trailing whitespace */
    while (x < row->size && (row->chars[x] == ' ' || row->chars[x] == '\t'))
        x++;

    cursor.x = x;
    syncStickyColumn();
}

void jumpToBracketMatch(void)
{
    if (buffer.numRows <= 0 || !buffer.rows)
        return;

    if (bracketMatchY >= 0 && bracketMatchY < buffer.numRows &&
        bracketMatchX >= 0 && bracketMatchX <= buffer.rows[bracketMatchY].size)
    {
        cursor.y = bracketMatchY;
        cursor.x = bracketMatchX;
        syncStickyColumn();
    }
}

void moveCursorToStart(void)
{
    cursor.x = 0;
    syncStickyColumn();
}

void moveCursorToEnd(void)
{
    if (cursor.y >= 0 && cursor.y < buffer.numRows && buffer.rows)
    {
        cursor.x = buffer.rows[cursor.y].size;
    }
    else
    {
        cursor.x = 0;
    }
    syncStickyColumn();
}

Selection selection = {0};

void selectionClear(void)
{
    selection.active = 0;
    selection.startX = 0;
    selection.startY = 0;
    selection.endX = 0;
    selection.endY = 0;
}

void selectionStart(void)
{
    if (!selectionIsActive())
    {
        selection.active = 1;
        selection.startX = cursor.x;
        selection.startY = cursor.y;
        selection.endX = cursor.x;
        selection.endY = cursor.y;
    }
}

void selectionUpdate(void)
{
    if (selection.active)
    {
        selection.endX = cursor.x;
        selection.endY = cursor.y;
        if (selection.startX == selection.endX && selection.startY == selection.endY)
        {
            selection.active = 0;
        }
    }
}

int selectionIsActive(void)
{
    return selection.active &&
           (selection.startX != selection.endX || selection.startY != selection.endY);
}

static void normalizeSelection(int *r1, int *c1, int *r2, int *c2)
{
    int sr = selection.startY;
    int sc = selection.startX;
    int er = selection.endY;
    int ec = selection.endX;

    if (sr > er || (sr == er && sc > ec))
    {
        int tr = sr; sr = er; er = tr;
        int tc = sc; sc = ec; ec = tc;
    }

    *r1 = sr;
    *c1 = sc;
    *r2 = er;
    *c2 = ec;
}

int selectionContains(int row, int col)
{
    if (!selectionIsActive())
        return 0;

    int r1, c1, r2, c2;
    normalizeSelection(&r1, &c1, &r2, &c2);

    if (row < r1 || row > r2)
        return 0;

    if (r1 == r2)
        return (row == r1 && col >= c1 && col < c2);

    if (row == r1)
        return (col >= c1);

    if (row == r2)
        return (col < c2);

    return 1;
}

void selectionDelete(void)
{
    if (!selection.active)
        return;

    int r1, c1, r2, c2;
    normalizeSelection(&r1, &c1, &r2, &c2);

    if (r1 == r2 && c1 == c2)
    {
        selectionClear();
        return;
    }

    if (!buffer.rows || buffer.numRows <= 0)
    {
        selectionClear();
        return;
    }

    if (r1 < 0) r1 = 0;
    if (r1 >= buffer.numRows) r1 = buffer.numRows - 1;
    if (r2 < 0) r2 = 0;
    if (r2 >= buffer.numRows) r2 = buffer.numRows - 1;

    if (r1 == r2)
    {
        Row *r = &buffer.rows[r1];
        if (c1 < 0) c1 = 0;
        if (c1 > r->size) c1 = r->size;
        if (c2 < 0) c2 = 0;
        if (c2 > r->size) c2 = r->size;

        int delCount = c2 - c1;
        if (delCount > 0)
        {
            for (int i = c2 - 1; i >= c1; i--)
                historyPushDelete(r1, i, r->chars[i]);

            memmove(r->chars + c1, r->chars + c2, (size_t)(r->size - c2 + 1));
            r->size -= delCount;
            if (r->hl)
            {
                free(r->hl);
                r->hl = NULL;
                r->hlSize = 0;
            }
            buffer.modified = 1;
        }
    }
    else
    {
        /* Multi-line selection deletion */
        Row *first = &buffer.rows[r1];
        Row *last = &buffer.rows[r2];
        if (c1 < 0) c1 = 0;
        if (c1 > first->size) c1 = first->size;
        if (c2 < 0) c2 = 0;
        if (c2 > last->size) c2 = last->size;

        /* Allocate combined row BEFORE mutating or freeing anything so OOM preserves buffer. */
        size_t newFirstSize = (size_t)c1 + (size_t)(last->size - c2);
        char *newChars = malloc(newFirstSize + 1);
        if (!newChars)
            return;

        /* Record undo actions in reverse-execution order (last pushed = undone first). */
        historyPushJoin(r1, c1);
        for (int row = r1 + 1; row < r2; row++)
            historyPushJoin(row, 0);

        for (int i = 0; i < c2; i++)
            historyPushDelete(r2, i, last->chars[i]);

        for (int row = r2 - 1; row >= r1 + 1; row--)
        {
            Row *mid = &buffer.rows[row];
            for (int i = 0; i < mid->size; i++)
                historyPushDelete(row, i, mid->chars[i]);
        }

        for (int i = c1; i < first->size; i++)
            historyPushDelete(r1, i, first->chars[i]);

        memcpy(newChars, first->chars, (size_t)c1);
        memcpy(newChars + c1, last->chars + c2, (size_t)(last->size - c2));
        newChars[newFirstSize] = '\0';

        free(first->chars);
        first->chars = newChars;
        first->size = (int)newFirstSize;
        if (first->hl)
        {
            free(first->hl);
            first->hl = NULL;
            first->hlSize = 0;
        }

        /* Free middle and last rows */
        for (int i = r1 + 1; i <= r2; i++)
        {
            free(buffer.rows[i].chars);
            free(buffer.rows[i].hl);
        }

        int linesRemoved = r2 - r1;
        memmove(&buffer.rows[r1 + 1], &buffer.rows[r2 + 1],
                (size_t)(buffer.numRows - (r2 + 1)) * sizeof(Row));
        buffer.numRows -= linesRemoved;
        buffer.modified = 1;
    }

    cursor.y = r1;
    cursor.x = c1;
    syncStickyColumn();
    selectionClear();
    refreshSearchMatches();
}

/* ===== Internal Clipboard (Copy / Cut / Paste) ===== */

static char *clipboardText = NULL;
static size_t clipboardLen = 0;

void clipboardClear(void)
{
    free(clipboardText);
    clipboardText = NULL;
    clipboardLen = 0;
}

const char *clipboardGetText(void)
{
    return clipboardText ? clipboardText : "";
}

void clipboardCopy(void)
{
    if (!selectionIsActive() || !buffer.rows || buffer.numRows <= 0)
        return;

    int r1, c1, r2, c2;
    normalizeSelection(&r1, &c1, &r2, &c2);

    if (r1 < 0) r1 = 0;
    if (r1 >= buffer.numRows) r1 = buffer.numRows - 1;
    if (r2 < 0) r2 = 0;
    if (r2 >= buffer.numRows) r2 = buffer.numRows - 1;

    size_t total = 0;
    if (r1 == r2)
    {
        Row *r = &buffer.rows[r1];
        if (c1 < 0) c1 = 0;
        if (c1 > r->size) c1 = r->size;
        if (c2 < 0) c2 = 0;
        if (c2 > r->size) c2 = r->size;
        if (c2 <= c1)
            return;
        total = (size_t)(c2 - c1);
    }
    else
    {
        Row *first = &buffer.rows[r1];
        Row *last = &buffer.rows[r2];
        if (c1 < 0) c1 = 0;
        if (c1 > first->size) c1 = first->size;
        if (c2 < 0) c2 = 0;
        if (c2 > last->size) c2 = last->size;

        total = (size_t)(first->size - c1) + 1; /* + '\n' */
        for (int i = r1 + 1; i < r2; i++)
            total += (size_t)buffer.rows[i].size + 1;
        total += (size_t)c2;
    }

    char *buf = malloc(total + 1);
    if (!buf)
        return;

    size_t pos = 0;
    if (r1 == r2)
    {
        memcpy(buf, buffer.rows[r1].chars + c1, total);
        pos = total;
    }
    else
    {
        Row *first = &buffer.rows[r1];
        size_t firstTail = (size_t)(first->size - c1);
        memcpy(buf + pos, first->chars + c1, firstTail);
        pos += firstTail;
        buf[pos++] = '\n';

        for (int i = r1 + 1; i < r2; i++)
        {
            Row *mid = &buffer.rows[i];
            if (mid->size > 0)
            {
                memcpy(buf + pos, mid->chars, (size_t)mid->size);
                pos += (size_t)mid->size;
            }
            buf[pos++] = '\n';
        }

        if (c2 > 0)
        {
            memcpy(buf + pos, buffer.rows[r2].chars, (size_t)c2);
            pos += (size_t)c2;
        }
    }
    buf[pos] = '\0';

    free(clipboardText);
    clipboardText = buf;
    clipboardLen = pos;
}

void clipboardCut(void)
{
    if (!selectionIsActive())
        return;
    clipboardCopy();
    selectionDelete();
}

void clipboardPaste(void)
{
    if (!clipboardText || clipboardLen == 0)
        return;

    if (selectionIsActive())
        selectionDelete();

    for (size_t i = 0; i < clipboardLen; i++)
    {
        if (clipboardText[i] == '\n')
            splitLineAtCursor();
        else
            insertChar(clipboardText[i]);
    }
    syncStickyColumn();
}
