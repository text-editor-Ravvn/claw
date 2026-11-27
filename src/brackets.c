#include <stddef.h>
#include "brackets.h"
#include "buffer.h"
#include "cursor.h"

extern Buffer buffer;

int isBracket(char c)
{
    return (
        c == '(' ||
        c == ')' ||
        c == '[' ||
        c == ']' ||
        c == '{' ||
        c == '}'
    );
}

char getMatchingBracket(char c)
{
    switch (c)
    {
        case '(': return ')';
        case ')': return '(';
        case '[': return ']';
        case ']': return '[';
        case '{': return '}';
        case '}': return '{';
        default:  return '\0';
    }
}

/* Compute whether each byte in a row is outside strings and comments.
   For simplicity and speed, tracks block comments across rows when scanning
   backward, or inline during forward scan. */
static int isLineCommentPrefix(const char *chars, int size, int idx)
{
    return (idx + 1 < size && chars[idx] == '/' && chars[idx + 1] == '/');
}

static int findForwardMatch(char current, char target)
{
    int depth = 1;
    int inString = 0;
    int inBlockComment = 0;

    for (int y = cursor.y; y < buffer.numRows; y++)
    {
        Row *r = &buffer.rows[y];
        if (!r->chars)
            continue;

        int start = (y == cursor.y) ? (cursor.x + 1) : 0;
        for (int x = start; x < r->size; x++)
        {
            char c = r->chars[x];

            if (inBlockComment)
            {
                if (c == '*' && x + 1 < r->size && r->chars[x + 1] == '/')
                {
                    inBlockComment = 0;
                    x++;
                }
                continue;
            }

            if (inString)
            {
                if (c == '\\' && x + 1 < r->size)
                {
                    x++;
                    continue;
                }
                if (c == inString)
                    inString = 0;
                continue;
            }

            if (isLineCommentPrefix(r->chars, r->size, x))
                break;

            if (c == '/' && x + 1 < r->size && r->chars[x + 1] == '*')
            {
                inBlockComment = 1;
                x++;
                continue;
            }

            if (c == '"' || c == '\'')
            {
                inString = c;
                continue;
            }

            if (c == current)
                depth++;
            else if (c == target)
            {
                depth--;
                if (depth == 0)
                {
                    bracketMatchY = y;
                    bracketMatchX = x;
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int findBackwardMatch(char current, char target)
{
    /* Scan forward from row 0 up to (cursor.y, cursor.x) to get exact code-only positions. */
    int depth = 0;
    int inString = 0;
    int inBlockComment = 0;

    /* Simple dynamic stack of unmatched opening brackets up to cursor. */
    int stackCap = 64;
    int stackLen = 0;
    int *stackY = __builtin_malloc(sizeof(int) * (size_t)stackCap);
    int *stackX = __builtin_malloc(sizeof(int) * (size_t)stackCap);
    if (!stackY || !stackX)
    {
        __builtin_free(stackY);
        __builtin_free(stackX);
        return 0;
    }

    for (int y = 0; y <= cursor.y; y++)
    {
        Row *r = &buffer.rows[y];
        if (!r->chars)
            continue;

        int end = (y == cursor.y) ? cursor.x : r->size;
        inString = 0;

        for (int x = 0; x < end; x++)
        {
            char c = r->chars[x];

            if (inBlockComment)
            {
                if (c == '*' && x + 1 < r->size && r->chars[x + 1] == '/')
                {
                    inBlockComment = 0;
                    x++;
                }
                continue;
            }

            if (inString)
            {
                if (c == '\\' && x + 1 < r->size)
                {
                    x++;
                    continue;
                }
                if (c == inString)
                    inString = 0;
                continue;
            }

            if (isLineCommentPrefix(r->chars, r->size, x))
                break;

            if (c == '/' && x + 1 < r->size && r->chars[x + 1] == '*')
            {
                inBlockComment = 1;
                x++;
                continue;
            }

            if (c == '"' || c == '\'')
            {
                inString = c;
                continue;
            }

            if (c == target)
            {
                if (stackLen == stackCap)
                {
                    int newCap = stackCap * 2;
                    int *ny = __builtin_realloc(stackY, sizeof(int) * (size_t)newCap);
                    int *nx = __builtin_realloc(stackX, sizeof(int) * (size_t)newCap);
                    if (!ny || !nx)
                    {
                        __builtin_free(ny ? ny : stackY);
                        __builtin_free(nx ? nx : stackX);
                        return 0;
                    }
                    stackY = ny;
                    stackX = nx;
                    stackCap = newCap;
                }
                stackY[stackLen] = y;
                stackX[stackLen] = x;
                stackLen++;
                depth++;
            }
            else if (c == current && stackLen > 0)
            {
                stackLen--;
                depth--;
            }
        }
    }

    int found = 0;
    if (stackLen > 0)
    {
        bracketMatchY = stackY[stackLen - 1];
        bracketMatchX = stackX[stackLen - 1];
        found = 1;
    }

    __builtin_free(stackY);
    __builtin_free(stackX);
    (void)depth;
    return found;
}

void updateBracketMatch(void)
{
    bracketMatchX = -1;
    bracketMatchY = -1;

    if (!buffer.rows || cursor.y < 0 || cursor.y >= buffer.numRows)
        return;

    Row *row = &buffer.rows[cursor.y];
    if (!row->chars || cursor.x < 0 || cursor.x >= row->size)
        return;

    char current = row->chars[cursor.x];
    if (!isBracket(current))
        return;

    char target = getMatchingBracket(current);
    int isOpen = (current == '(' || current == '[' || current == '{');

    if (isOpen)
        findForwardMatch(current, target);
    else
        findBackwardMatch(current, target);
}
