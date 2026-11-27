#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include "buffer.h"
#include "cursor.h"
#include "history.h"
#include "config.h"
#include "search.h"

__attribute__((weak)) int pasteIsActive(void)
{
    return 0;
}

extern Buffer buffer;

/* Language-aware smart editing hooks (Phase 10) */
static const char *defaultCommentPrefix(void) { return "//"; }
static const char *defaultCommentSuffix(void) { return NULL; }
static char defaultIndentTrigger(void) { return '{'; }

const char *(*clawCommentPrefixHook)(void) = defaultCommentPrefix;
const char *(*clawCommentSuffixHook)(void) = defaultCommentSuffix;
char (*clawIndentTriggerHook)(void) = defaultIndentTrigger;

static int isUtf8ContinuationByte(unsigned char c)
{
    return (c & 0xC0) == 0x80;
}

static void invalidateRowHighlight(Row *row)
{
    if (!row)
        return;
    free(row->hl);
    row->hl = NULL;
    row->hlSize = 0;
}

static void recordRowReplaceUndo(
    int rowIdx,
    const char *oldChars,
    int oldSize,
    const char *newChars,
    int newSize)
{
    for (int i = oldSize - 1; i >= 0; i--)
        historyPushDelete(rowIdx, i, oldChars[i]);
    for (int i = 0; i < newSize; i++)
        historyPushInsert(rowIdx, i, newChars[i]);
}

static char getLastNonWhitespaceChar(const char *chars, int len, const char *singleLineComment)
{
    if (!chars || len <= 0)
        return '\0';

    if (singleLineComment && *singleLineComment)
    {
        /* Trim trailing spaces from comment token, e.g. "#" from "# " */
        char cTok[16];
        size_t cLen = 0;
        while (singleLineComment[cLen] && !isspace((unsigned char)singleLineComment[cLen]) &&
               cLen < sizeof(cTok) - 1)
        {
            cTok[cLen] = singleLineComment[cLen];
            cLen++;
        }
        cTok[cLen] = '\0';

        if (cLen > 0)
        {
            int inQuote = 0;
            for (int i = 0; i + (int)cLen <= len; i++)
            {
                if ((chars[i] == '"' || chars[i] == '\'') && (i == 0 || chars[i - 1] != '\\'))
                {
                    if (!inQuote)
                        inQuote = chars[i];
                    else if (inQuote == chars[i])
                        inQuote = 0;
                }
                if (!inQuote && memcmp(&chars[i], cTok, cLen) == 0)
                {
                    len = i;
                    break;
                }
            }
        }
    }

    while (len > 0 && isspace((unsigned char)chars[len - 1]))
        len--;
    return (len > 0) ? chars[len - 1] : '\0';
}

/* ===== Phase 4: Smart Delimiter Support ===== */

static int getIndentation(const char *line)
{
    int count = 0;

    while (line[count] == ' ' || line[count] == '\t')
        count++;

    return count;
}

int isOpeningDelimiter(char c)
{
    return (
        c == '(' ||
        c == '[' ||
        c == '{' ||
        c == '"' ||
        c == '\''
    );
}

int isClosingDelimiter(char c)
{
    return (
        c == ')' ||
        c == ']' ||
        c == '}'
    );
}

char matchingDelimiter(char c)
{
    switch (c)
    {
        case '(': return ')';
        case '[': return ']';
        case '{': return '}';
        case '"': return '"';
        case '\'': return '\'';
        default: return '\0';
    }
}

void insertPair(char opening, char closing)
{
    if (cursor.y < 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return;

    Row *row = &buffer.rows[cursor.y];

    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > row->size)
        cursor.x = row->size;

    int originalPos = cursor.x;

    insertChar(opening);
    insertChar(closing);

    cursor.x = originalPos + 1;
}

int handleSmartCharacter(char c)
{
    if (pasteIsActive())
        return 0;

    if (cursor.y < 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return 0;

    Row *row = &buffer.rows[cursor.y];
    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > row->size)
        cursor.x = row->size;

    /* Smart closing brace alignment */
    if (c == '}')
    {
        int onlySpaces = 1;
        for (int i = 0; i < cursor.x; i++)
        {
            if (row->chars[i] != ' ')
            {
                onlySpaces = 0;
                break;
            }
        }

        if (onlySpaces)
        {
            int tabWidth = configTabWidth();
            if (tabWidth <= 0)
                tabWidth = 4;

            int currentIndent = cursor.x;
            if (currentIndent >= tabWidth)
            {
                for (int i = 0; i < tabWidth; i++)
                    historyPushDelete(cursor.y, currentIndent - 1 - i, ' ');

                memmove(
                    &row->chars[currentIndent - tabWidth],
                    &row->chars[currentIndent],
                    (size_t)(row->size - currentIndent + 1)
                );

                row->size -= tabWidth;
                cursor.x -= tabWidth;
                invalidateRowHighlight(row);
                buffer.modified = 1;
                refreshSearchMatches();
            }
        }
    }

    /* Skip over existing closing delimiter */
    if (isClosingDelimiter(c) &&
        cursor.x < row->size &&
        row->chars[cursor.x] == c)
    {
        cursor.x++;
        return 1;
    }

    /* Skip over existing quote */
    if ((c == '"' || c == '\'') &&
        cursor.x < row->size &&
        row->chars[cursor.x] == c)
    {
        cursor.x++;
        return 1;
    }

    /* Auto-pair opening delimiters */
    if (isOpeningDelimiter(c))
    {
        char closing = matchingDelimiter(c);
        if (closing != '\0')
        {
            insertPair(c, closing);
            return 1;
        }
    }

    return 0;
}

void insertChar(char c)
{
    if (cursor.y < 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return;

    Row *row = &buffer.rows[cursor.y];

    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > row->size)
        cursor.x = row->size;

    if ((size_t)row->size >= (size_t)INT_MAX - 2)
        return;

    char *newChars = realloc(row->chars, (size_t)row->size + 2);
    if (!newChars)
        return;

    row->chars = newChars;

    historyPushInsert(cursor.y, cursor.x, c);

    memmove(
        &row->chars[cursor.x + 1],
        &row->chars[cursor.x],
        (size_t)(row->size - cursor.x + 1)
    );

    row->chars[cursor.x] = c;
    row->size++;
    row->chars[row->size] = '\0';

    invalidateRowHighlight(row);

    cursor.x++;
    buffer.modified = 1;
    refreshSearchMatches();
}

static int handleSmartBackspace(void)
{
    if (!historyIsRecording() || pasteIsActive())
        return 0;

    if (cursor.y < 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return 0;

    Row *row = &buffer.rows[cursor.y];

    if (cursor.x <= 0 || cursor.x > row->size)
        return 0;

    /* Only trigger when cursor is inside leading spaces */
    for (int i = 0; i < cursor.x; i++)
    {
        if (row->chars[i] != ' ')
            return 0;
    }

    int tabWidth = configTabWidth();
    if (tabWidth <= 0)
        tabWidth = 4;

    if (cursor.x >= tabWidth)
    {
        int removeCount = tabWidth;

        for (int i = 0; i < removeCount; i++)
            historyPushDelete(cursor.y, cursor.x - 1 - i, ' ');

        memmove(
            &row->chars[cursor.x - removeCount],
            &row->chars[cursor.x],
            (size_t)(row->size - cursor.x + 1)
        );

        row->size -= removeCount;
        cursor.x -= removeCount;

        invalidateRowHighlight(row);

        buffer.modified = 1;
        refreshSearchMatches();
        return 1;
    }

    return 0;
}

void deleteChar(void)
{
    if (handleSmartBackspace())
        return;

    /* Backspace removes left; at column zero it joins with the prior row. */
    if (cursor.y < 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return;

    Row *row = &buffer.rows[cursor.y];

    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > row->size)
        cursor.x = row->size;

    /* Normal backspace inside a line */
    if (cursor.x > 0)
    {
        /* Delete matching auto-pair when backspacing between empty pair. */
        if (historyIsRecording() && !pasteIsActive() && cursor.x < row->size)
        {
            char openCh = row->chars[cursor.x - 1];
            char closeCh = row->chars[cursor.x];
            if (isOpeningDelimiter(openCh) && matchingDelimiter(openCh) == closeCh)
            {
                historyPushDelete(cursor.y, cursor.x, closeCh);
                memmove(
                    &row->chars[cursor.x],
                    &row->chars[cursor.x + 1],
                    (size_t)(row->size - cursor.x)
                );
                row->size--;
            }
        }

        int delStart = cursor.x - 1;
        if (historyIsRecording())
        {
            int steps = 0;
            while (delStart > 0 && steps < 3 &&
                   isUtf8ContinuationByte((unsigned char)row->chars[delStart]))
            {
                delStart--;
                steps++;
            }
        }

        int delLen = cursor.x - delStart;
        for (int i = cursor.x - 1; i >= delStart; i--)
            historyPushDelete(cursor.y, i, row->chars[i]);

        memmove(
            &row->chars[delStart],
            &row->chars[cursor.x],
            (size_t)(row->size - cursor.x + 1)
        );

        row->size -= delLen;
        row->chars[row->size] = '\0';

        invalidateRowHighlight(row);

        cursor.x = delStart;
        buffer.modified = 1;
        refreshSearchMatches();
        return;
    }

    /* Beginning of first line */
    if (cursor.y == 0)
        return;

    /* Merge with previous line */
    Row *current = &buffer.rows[cursor.y];
    Row *previous = &buffer.rows[cursor.y - 1];

    if ((size_t)previous->size + (size_t)current->size > (size_t)INT_MAX - 1)
        return;

    int oldSize = previous->size;

    char *newChars = realloc(
        previous->chars,
        (size_t)previous->size + (size_t)current->size + 1
    );

    if (!newChars)
        return;

    historyPushJoin(cursor.y - 1, oldSize);

    previous->chars = newChars;

    if (current->size > 0)
    {
        memcpy(
            &previous->chars[previous->size],
            current->chars,
            (size_t)current->size
        );
    }

    previous->size += current->size;
    previous->chars[previous->size] = '\0';

    invalidateRowHighlight(previous);

    free(current->chars);
    free(current->hl);

    for (int i = cursor.y; i < buffer.numRows - 1; i++)
        buffer.rows[i] = buffer.rows[i + 1];

    buffer.numRows--;

    Row *newRows = realloc(buffer.rows, sizeof(Row) * (size_t)buffer.numRows);
    if (newRows)
        buffer.rows = newRows;

    cursor.y--;
    cursor.x = oldSize;
    buffer.modified = 1;
    refreshSearchMatches();
}

void deleteForward(void)
{
    /* Delete right; at row end it joins the following row. */
    if (cursor.y < 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return;

    Row *row = &buffer.rows[cursor.y];

    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > row->size)
        cursor.x = row->size;

    if (cursor.x < row->size)
    {
        int delEnd = cursor.x + 1;
        if (historyIsRecording())
        {
            int steps = 0;
            while (delEnd < row->size && steps < 3 &&
                   isUtf8ContinuationByte((unsigned char)row->chars[delEnd]))
            {
                delEnd++;
                steps++;
            }
        }

        int delLen = delEnd - cursor.x;
        for (int i = delEnd - 1; i >= cursor.x; i--)
            historyPushDelete(cursor.y, i, row->chars[i]);

        memmove(
            &row->chars[cursor.x],
            &row->chars[delEnd],
            (size_t)(row->size - delEnd + 1)
        );
        row->size -= delLen;

        invalidateRowHighlight(row);
        buffer.modified = 1;
        refreshSearchMatches();
        return;
    }

    if (cursor.y < buffer.numRows - 1)
    {
        Row *next = &buffer.rows[cursor.y + 1];
        if ((size_t)row->size + (size_t)next->size > (size_t)INT_MAX - 1)
            return;

        int oldSize = row->size;
        char *newChars = realloc(
            row->chars,
            (size_t)row->size + (size_t)next->size + 1
        );

        if (!newChars)
            return;

        historyPushJoin(cursor.y, oldSize);

        row->chars = newChars;
        if (next->size > 0)
            memcpy(&row->chars[row->size], next->chars, (size_t)next->size);
        row->size += next->size;
        row->chars[row->size] = '\0';

        invalidateRowHighlight(row);

        free(next->chars);
        free(next->hl);

        for (int i = cursor.y + 1; i < buffer.numRows - 1; i++)
            buffer.rows[i] = buffer.rows[i + 1];

        buffer.numRows--;
        Row *newRows = realloc(buffer.rows, sizeof(Row) * (size_t)buffer.numRows);
        if (newRows)
            buffer.rows = newRows;
        cursor.x = oldSize;
        buffer.modified = 1;
        refreshSearchMatches();
    }
}

void insertNewLine(void)
{
    /* Move the text after the cursor into a newly inserted row. */
    if (cursor.y < 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return;

    Row *current = &buffer.rows[cursor.y];

    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > current->size)
        cursor.x = current->size;

    int leftSize = cursor.x;
    int rightSize = current->size - cursor.x;

    char *rightPart = malloc((size_t)rightSize + 1);
    if (!rightPart)
        return;

    if (rightSize > 0)
        memcpy(rightPart, &current->chars[cursor.x], (size_t)rightSize);
    rightPart[rightSize] = '\0';

    /* Grow buffer.rows BEFORE mutating current so OOM leaves buffer intact. */
    Row *newRows = realloc(
        buffer.rows,
        sizeof(Row) * (size_t)(buffer.numRows + 1)
    );
    if (!newRows)
    {
        free(rightPart);
        return;
    }

    buffer.rows = newRows;
    current = &buffer.rows[cursor.y];

    historyPushNewLine(cursor.y, cursor.x);

    current->size = leftSize;
    current->chars[leftSize] = '\0';
    invalidateRowHighlight(current);

    for (int i = buffer.numRows; i > cursor.y + 1; i--)
        buffer.rows[i] = buffer.rows[i - 1];

    buffer.rows[cursor.y + 1].size = rightSize;
    buffer.rows[cursor.y + 1].chars = rightPart;
    buffer.rows[cursor.y + 1].hl = NULL;
    buffer.rows[cursor.y + 1].hlSize = 0;
    buffer.rows[cursor.y + 1].hlOpenState = 0;

    buffer.numRows++;
    cursor.y++;

    /* During paste or Undo/Redo replay, do not synthesize extra auto-indent. */
    if (pasteIsActive() || !historyIsRecording())
    {
        cursor.x = 0;
        buffer.modified = 1;
        refreshSearchMatches();
        return;
    }

    /* Auto indentation preserving existing leading spaces/tabs */
    Row *prevRow = &buffer.rows[cursor.y - 1];
    int baseIndent = getIndentation(prevRow->chars);
    if (baseIndent > leftSize)
        baseIndent = leftSize;

    int extraSpaces = 0;
    char trig = clawIndentTriggerHook ? clawIndentTriggerHook() : 0;
    const char *cmtPrefix = clawCommentPrefixHook ? clawCommentPrefixHook() : NULL;
    char lastNonSpace = getLastNonWhitespaceChar(prevRow->chars, leftSize, cmtPrefix);

    if (trig == ':')
    {
        if (lastNonSpace == ':' || lastNonSpace == '{' || lastNonSpace == '(' || lastNonSpace == '[')
        {
            int tw = configTabWidth();
            extraSpaces = (tw > 0) ? tw : 4;
        }
    }
    else if (trig == '{')
    {
        if (lastNonSpace == '{' || lastNonSpace == '(' || lastNonSpace == '[')
        {
            int tw = configTabWidth();
            extraSpaces = (tw > 0) ? tw : 4;
        }
    }

    int totalIndent = baseIndent + extraSpaces;
    if (totalIndent > 0)
    {
        Row *row = &buffer.rows[cursor.y];
        char *newChars = realloc(row->chars, (size_t)row->size + (size_t)totalIndent + 1);
        if (newChars)
        {
            row->chars = newChars;
            memmove(&row->chars[totalIndent], row->chars, (size_t)row->size + 1);

            if (baseIndent > 0)
                memcpy(row->chars, prevRow->chars, (size_t)baseIndent);
            if (extraSpaces > 0)
                memset(row->chars + baseIndent, ' ', (size_t)extraSpaces);

            row->size += totalIndent;

            for (int i = 0; i < totalIndent; i++)
                historyPushInsert(cursor.y, i, row->chars[i]);

            cursor.x = totalIndent;
        }
        else
        {
            cursor.x = 0;
        }
    }
    else
    {
        cursor.x = 0;
    }

    buffer.modified = 1;
    refreshSearchMatches();
}

void duplicateLine(void)
{
    if (cursor.y < 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return;

    int lineIndex = cursor.y;
    Row source = buffer.rows[lineIndex];

    /* Allocate copy BEFORE realloc/shifting buffer.rows so OOM cannot corrupt buffer. */
    char *copyChars = malloc((size_t)source.size + 1);
    if (!copyChars)
        return;

    memcpy(copyChars, source.chars, (size_t)source.size + 1);

    Row *newRows = realloc(
        buffer.rows,
        sizeof(Row) * (size_t)(buffer.numRows + 1)
    );
    if (!newRows)
    {
        free(copyChars);
        return;
    }

    buffer.rows = newRows;

    for (int i = buffer.numRows; i > lineIndex + 1; i--)
        buffer.rows[i] = buffer.rows[i - 1];

    Row *copy = &buffer.rows[lineIndex + 1];
    copy->size = source.size;
    copy->chars = copyChars;
    copy->hl = NULL;
    copy->hlSize = 0;
    copy->hlOpenState = 0;

    buffer.numRows++;

    historyPushNewLine(lineIndex, source.size);
    for (int i = 0; i < copy->size; i++)
        historyPushInsert(lineIndex + 1, i, copy->chars[i]);

    cursor.y++;
    if (cursor.x > copy->size)
        cursor.x = copy->size;

    buffer.modified = 1;
    refreshSearchMatches();
}

void moveLineUp(void)
{
    if (cursor.y <= 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return;

    int yTop = cursor.y - 1;
    int yBot = cursor.y;

    Row oldTop = buffer.rows[yTop];
    Row oldBot = buffer.rows[yBot];

    recordRowReplaceUndo(yTop, oldTop.chars, oldTop.size, oldBot.chars, oldBot.size);
    recordRowReplaceUndo(yBot, oldBot.chars, oldBot.size, oldTop.chars, oldTop.size);

    buffer.rows[yTop] = oldBot;
    buffer.rows[yBot] = oldTop;

    invalidateRowHighlight(&buffer.rows[yTop]);
    invalidateRowHighlight(&buffer.rows[yBot]);

    cursor.y--;
    if (cursor.x > buffer.rows[cursor.y].size)
        cursor.x = buffer.rows[cursor.y].size;

    buffer.modified = 1;
    refreshSearchMatches();
}

void moveLineDown(void)
{
    if (cursor.y < 0 || cursor.y >= buffer.numRows - 1 || !buffer.rows)
        return;

    int yTop = cursor.y;
    int yBot = cursor.y + 1;

    Row oldTop = buffer.rows[yTop];
    Row oldBot = buffer.rows[yBot];

    recordRowReplaceUndo(yTop, oldTop.chars, oldTop.size, oldBot.chars, oldBot.size);
    recordRowReplaceUndo(yBot, oldBot.chars, oldBot.size, oldTop.chars, oldTop.size);

    buffer.rows[yTop] = oldBot;
    buffer.rows[yBot] = oldTop;

    invalidateRowHighlight(&buffer.rows[yTop]);
    invalidateRowHighlight(&buffer.rows[yBot]);

    cursor.y++;
    if (cursor.x > buffer.rows[cursor.y].size)
        cursor.x = buffer.rows[cursor.y].size;

    buffer.modified = 1;
    refreshSearchMatches();
}

void toggleCommentLine(void)
{
    if (cursor.y < 0 || cursor.y >= buffer.numRows || !buffer.rows)
        return;

    Row *row = &buffer.rows[cursor.y];
    int indent = 0;

    while (indent < row->size && (row->chars[indent] == ' ' || row->chars[indent] == '\t'))
        indent++;

    const char *pfx = clawCommentPrefixHook ? clawCommentPrefixHook() : "//";
    const char *sfx = clawCommentSuffixHook ? clawCommentSuffixHook() : NULL;
    if (!pfx || !*pfx)
        pfx = "//";

    char token[16];
    size_t tokenLen = 0;
    while (pfx[tokenLen] && !isspace((unsigned char)pfx[tokenLen]) && tokenLen < sizeof(token) - 1)
    {
        token[tokenLen] = pfx[tokenLen];
        tokenLen++;
    }
    token[tokenLen] = '\0';

    if (sfx && *sfx)
    {
        /* Block comment toggle, e.g. HTML / Markdown <!-- ... --> */
        char sfxToken[16];
        size_t sfxTokenLen = 0;
        const char *sp = sfx;
        while (*sp && isspace((unsigned char)*sp))
            sp++;
        while (*sp && !isspace((unsigned char)*sp) && sfxTokenLen < sizeof(sfxToken) - 1)
            sfxToken[sfxTokenLen++] = *sp++;
        sfxToken[sfxTokenLen] = '\0';

        if (indent + (int)tokenLen <= row->size &&
            memcmp(&row->chars[indent], token, tokenLen) == 0)
        {
            /* Uncomment block comment */
            int removeStart = (int)tokenLen;
            if (indent + removeStart < row->size && row->chars[indent + removeStart] == ' ')
                removeStart++;

            for (int i = removeStart - 1; i >= 0; i--)
                historyPushDelete(cursor.y, indent + i, row->chars[indent + i]);

            memmove(&row->chars[indent], &row->chars[indent + removeStart],
                    (size_t)(row->size - indent - removeStart + 1));
            row->size -= removeStart;

            /* Strip suffix at end if present */
            int trailing = row->size;
            while (trailing > indent && isspace((unsigned char)row->chars[trailing - 1]))
                trailing--;
            if (trailing - indent >= (int)sfxTokenLen &&
                memcmp(&row->chars[trailing - sfxTokenLen], sfxToken, sfxTokenLen) == 0)
            {
                int endStart = trailing - (int)sfxTokenLen;
                if (endStart > indent && row->chars[endStart - 1] == ' ')
                    endStart--;
                for (int i = row->size - 1; i >= endStart; i--)
                    historyPushDelete(cursor.y, i, row->chars[i]);
                row->chars[endStart] = '\0';
                row->size = endStart;
            }
        }
        else
        {
            /* Comment with block comment */
            char addPrefix[32];
            char addSuffix[32];
            snprintf(addPrefix, sizeof(addPrefix), "%s ", token);
            snprintf(addSuffix, sizeof(addSuffix), " %s", sfxToken);
            size_t addPreLen = strlen(addPrefix);
            size_t addSufLen = strlen(addSuffix);

            char *newChars = realloc(row->chars, (size_t)row->size + addPreLen + addSufLen + 1);
            if (!newChars)
                return;
            row->chars = newChars;

            memmove(&row->chars[indent + addPreLen], &row->chars[indent],
                    (size_t)(row->size - indent + 1));
            memcpy(&row->chars[indent], addPrefix, addPreLen);
            for (size_t i = 0; i < addPreLen; i++)
                historyPushInsert(cursor.y, indent + (int)i, addPrefix[i]);
            row->size += (int)addPreLen;

            int sufStart = row->size;
            memcpy(&row->chars[row->size], addSuffix, addSufLen);
            for (size_t i = 0; i < addSufLen; i++)
                historyPushInsert(cursor.y, sufStart + (int)i, addSuffix[i]);
            row->size += (int)addSufLen;
            row->chars[row->size] = '\0';
        }
    }
    else
    {
        /* Single-line comment toggle, e.g. // or # */
        if (indent + (int)tokenLen <= row->size &&
            memcmp(&row->chars[indent], token, tokenLen) == 0)
        {
            /* Uncomment */
            int removeCount = (int)tokenLen;
            if (indent + removeCount < row->size && row->chars[indent + removeCount] == ' ')
                removeCount++;

            for (int i = removeCount - 1; i >= 0; i--)
                historyPushDelete(cursor.y, indent + i, row->chars[indent + i]);

            memmove(&row->chars[indent], &row->chars[indent + removeCount],
                    (size_t)(row->size - indent - removeCount + 1));
            row->size -= removeCount;
            row->chars[row->size] = '\0';
        }
        else
        {
            /* Comment */
            char addPrefix[32];
            snprintf(addPrefix, sizeof(addPrefix), "%s ", token);
            size_t addLen = strlen(addPrefix);

            char *newChars = realloc(row->chars, (size_t)row->size + addLen + 1);
            if (!newChars)
                return;
            row->chars = newChars;

            memmove(&row->chars[indent + addLen], &row->chars[indent],
                    (size_t)(row->size - indent + 1));
            memcpy(&row->chars[indent], addPrefix, addLen);
            for (size_t i = 0; i < addLen; i++)
                historyPushInsert(cursor.y, indent + (int)i, addPrefix[i]);
            row->size += (int)addLen;
        }
    }

    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > row->size)
        cursor.x = row->size;

    invalidateRowHighlight(row);
    row->hlOpenState = 0;

    buffer.modified = 1;
    refreshSearchMatches();
}

void joinLineWithNext(void)
{
    if (cursor.y < 0 || cursor.y >= buffer.numRows - 1 || !buffer.rows)
        return;

    Row *current = &buffer.rows[cursor.y];
    Row *next = &buffer.rows[cursor.y + 1];

    if ((size_t)current->size + (size_t)next->size > (size_t)INT_MAX - 1)
        return;

    int newSize = current->size + next->size;
    char *newChars = realloc(current->chars, (size_t)newSize + 1);
    if (!newChars)
        return;

    historyPushJoin(cursor.y, current->size);

    current->chars = newChars;
    if (next->size > 0)
        memcpy(current->chars + current->size, next->chars, (size_t)next->size);
    current->size = newSize;
    current->chars[newSize] = '\0';

    free(next->chars);
    free(next->hl);

    invalidateRowHighlight(current);

    memmove(
        &buffer.rows[cursor.y + 1],
        &buffer.rows[cursor.y + 2],
        sizeof(Row) * (size_t)(buffer.numRows - cursor.y - 2)
    );

    buffer.numRows--;
    buffer.modified = 1;
    refreshSearchMatches();
}

void splitLineAtCursor(void)
{
    insertNewLine();
}
