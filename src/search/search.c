#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>

#include "search.h"
#include "editor.h"
#include "buffer.h"
#include "cursor.h"
#include "history.h"
#include "viewport.h"
#include "plugin_api.h"

extern Buffer buffer;
extern Cursor cursor;

SearchState searchState = {0};

static const char *findBytes(
    const char *haystack,
    size_t hayLen,
    const char *needle,
    size_t needleLen)
{
    if (!haystack || !needle || needleLen == 0 || hayLen < needleLen)
        return NULL;

    size_t limit = hayLen - needleLen;
    for (size_t i = 0; i <= limit; i++)
    {
        if (haystack[i] == needle[0] &&
            memcmp(haystack + i, needle, needleLen) == 0)
        {
            return haystack + i;
        }
    }
    return NULL;
}

static void clampCursorToBuffer(void)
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
    if (cursor.x < 0)
        cursor.x = 0;
    if (cursor.x > buffer.rows[cursor.y].size)
        cursor.x = buffer.rows[cursor.y].size;
}

static void recordReplaceUndo(
    int row,
    int col,
    const char *oldBytes,
    int oldLen,
    const char *newBytes,
    int newLen)
{
    for (int i = oldLen - 1; i >= 0; i--)
        historyPushDelete(row, col + i, oldBytes[i]);
    for (int i = 0; i < newLen; i++)
        historyPushInsert(row, col + i, newBytes[i]);
}

void clearSearchResults(void)
{
    searchState.active = 0;
    searchState.replaceMode = 0;

    searchState.length = 0;
    searchState.query[0] = '\0';

    searchState.replacementLength = 0;
    searchState.replacement[0] = '\0';

    searchState.matchCount = 0;
    searchState.currentMatch = 0;
}

void openSearchPrompt(void)
{
    pluginTriggerEvent(PLUGIN_EVENT_SEARCH);

    searchState.active = 1;
    searchState.replaceMode = 0;

    if (searchState.length <= 0 && searchState.query[0] != '\0')
        searchState.length = (int)strlen(searchState.query);
}

void openReplacePrompt(void)
{
    if (searchState.matchCount == 0)
    {
        editorSetStatusMessage("Search something first");
        return;
    }

    searchState.active = 1;
    searchState.replaceMode = 1;

    /* KEEP search query */
    searchState.replacementLength = 0;
    searchState.replacement[0] = '\0';

    editorSetStatusMessage("");
}

void closeSearchPrompt(void)
{
    searchState.active = 0;
}

static void scanMatches(void)
{
    searchState.matchCount = 0;
    searchState.currentMatch = 0;

    if (searchState.length <= 0 || !buffer.rows || buffer.numRows <= 0)
        return;

    size_t qLen = (size_t)searchState.length;

    for (int row = 0; row < buffer.numRows; row++)
    {
        Row *r = &buffer.rows[row];
        if (!r->chars || r->size <= 0)
            continue;

        size_t offset = 0;
        while (offset < (size_t)r->size)
        {
            const char *match = findBytes(
                r->chars + offset,
                (size_t)r->size - offset,
                searchState.query,
                qLen
            );

            if (!match)
                break;

            int col = (int)(match - r->chars);
            if (searchState.matchCount < SEARCH_MAX_MATCHES)
            {
                int i = searchState.matchCount++;
                searchState.matchRows[i] = row;
                searchState.matchCols[i] = col;
            }

            offset = (size_t)col + qLen;
        }
    }
}

void performSearch(void)
{
    if (searchState.length <= 0 && searchState.query[0] != '\0')
        searchState.length = (int)strlen(searchState.query);

    if (searchState.length <= 0)
    {
        searchState.matchCount = 0;
        searchState.currentMatch = 0;
        return;
    }

    scanMatches();

    if (searchState.matchCount == 0)
    {
        editorSetStatusMessage("No matches found");
        return;
    }

    cursor.y = searchState.matchRows[0];
    cursor.x = searchState.matchCols[0];
    clampCursorToBuffer();

    scrollEditor();

    char status[64];
    snprintf(status, sizeof(status), "%d matches found", searchState.matchCount);
    editorSetStatusMessage(status);

    pluginTriggerEvent(PLUGIN_EVENT_SEARCH);
}

void nextMatch(void)
{
    if (searchState.matchCount == 0)
        return;

    searchState.currentMatch++;
    if (searchState.currentMatch >= searchState.matchCount)
        searchState.currentMatch = 0;

    cursor.y = searchState.matchRows[searchState.currentMatch];
    cursor.x = searchState.matchCols[searchState.currentMatch];
    clampCursorToBuffer();

    scrollEditor();

    char status[64];
    snprintf(
        status,
        sizeof(status),
        "Match %d/%d",
        searchState.currentMatch + 1,
        searchState.matchCount
    );
    editorSetStatusMessage(status);
}

void previousMatch(void)
{
    if (searchState.matchCount == 0)
        return;

    searchState.currentMatch--;
    if (searchState.currentMatch < 0)
        searchState.currentMatch = searchState.matchCount - 1;

    cursor.y = searchState.matchRows[searchState.currentMatch];
    cursor.x = searchState.matchCols[searchState.currentMatch];
    clampCursorToBuffer();

    scrollEditor();

    char status[64];
    snprintf(
        status,
        sizeof(status),
        "Match %d/%d",
        searchState.currentMatch + 1,
        searchState.matchCount
    );
    editorSetStatusMessage(status);
}

void replaceCurrentMatch(void)
{
    if (searchState.matchCount == 0 || searchState.currentMatch < 0 ||
        searchState.currentMatch >= searchState.matchCount)
    {
        editorSetStatusMessage("Nothing to replace");
        return;
    }

    int row = searchState.matchRows[searchState.currentMatch];
    int col = searchState.matchCols[searchState.currentMatch];

    if (!buffer.rows || row < 0 || row >= buffer.numRows)
    {
        editorSetStatusMessage("Nothing to replace");
        return;
    }

    Row *r = &buffer.rows[row];
    if (!r->chars)
        return;

    int queryLen = (searchState.length > 0)
                       ? searchState.length
                       : (int)strlen(searchState.query);
    int repLen = (searchState.replacementLength > 0 || searchState.replacement[0] == '\0')
                     ? searchState.replacementLength
                     : (int)strlen(searchState.replacement);

    if (queryLen <= 0 || col < 0 || col + queryLen > r->size ||
        memcmp(r->chars + col, searchState.query, (size_t)queryLen) != 0)
    {
        editorSetStatusMessage("Nothing to replace");
        return;
    }

    size_t newSize = (size_t)r->size - (size_t)queryLen + (size_t)repLen;
    if (newSize > (size_t)INT_MAX)
        return;

    char *newChars = malloc(newSize + 1);
    if (!newChars)
        return;

    recordReplaceUndo(
        row,
        col,
        r->chars + col,
        queryLen,
        searchState.replacement,
        repLen
    );

    memcpy(newChars, r->chars, (size_t)col);
    if (repLen > 0)
        memcpy(newChars + col, searchState.replacement, (size_t)repLen);
    memcpy(newChars + col + repLen, r->chars + col + queryLen, (size_t)(r->size - col - queryLen));
    newChars[newSize] = '\0';

    free(r->chars);
    r->chars = newChars;
    r->size = (int)newSize;

    free(r->hl);
    r->hl = NULL;
    r->hlSize = 0;

    buffer.modified = 1;

    /* Position cursor after replaced token before refreshing matches. */
    cursor.y = row;
    cursor.x = col + repLen;
    clampCursorToBuffer();

    refreshSearchMatches();

    char status[512];
    if (searchState.matchCount > 0)
    {
        /* Advance to the first match at or after (row, col + repLen), wrapping if needed. */
        int nextIdx = 0;
        for (int i = 0; i < searchState.matchCount; i++)
        {
            int mr = searchState.matchRows[i];
            int mc = searchState.matchCols[i];
            if (mr > row || (mr == row && mc >= col + repLen))
            {
                nextIdx = i;
                break;
            }
        }
        searchState.currentMatch = nextIdx;
        cursor.y = searchState.matchRows[nextIdx];
        cursor.x = searchState.matchCols[nextIdx];
        clampCursorToBuffer();

        scrollEditor();

        snprintf(
            status,
            sizeof(status),
            "Replaced \"%s\" with \"%s\"",
            searchState.query,
            searchState.replacement
        );
    }
    else
    {
        scrollEditor();
        snprintf(status, sizeof(status), "All matches replaced");
    }

    editorSetStatusMessage(status);
}

void refreshSearchMatches(void)
{
    if (searchState.length <= 0 && searchState.query[0] != '\0')
        searchState.length = (int)strlen(searchState.query);

    if (searchState.length <= 0)
    {
        searchState.matchCount = 0;
        searchState.currentMatch = 0;
        return;
    }

    int savedX = cursor.x;
    int savedY = cursor.y;
    int oldRow = -1;
    int oldCol = -1;

    if (searchState.currentMatch >= 0 &&
        searchState.currentMatch < searchState.matchCount)
    {
        oldRow = searchState.matchRows[searchState.currentMatch];
        oldCol = searchState.matchCols[searchState.currentMatch];
    }

    scanMatches();

    for (int i = 0; i < searchState.matchCount; i++)
    {
        if (searchState.matchRows[i] == oldRow &&
            searchState.matchCols[i] == oldCol)
        {
            searchState.currentMatch = i;
            break;
        }
    }

    cursor.x = savedX;
    cursor.y = savedY;
    clampCursorToBuffer();
}

int replaceAllMatches(void)
{
    if (searchState.length <= 0 && searchState.query[0] != '\0')
        searchState.length = (int)strlen(searchState.query);

    if (searchState.length <= 0 || !buffer.rows || buffer.numRows <= 0)
    {
        editorSetStatusMessage("Nothing to replace");
        return 0;
    }

    int replacements = 0;
    size_t qLen = (size_t)searchState.length;
    size_t repLen = (searchState.replacementLength > 0 || searchState.replacement[0] == '\0')
                        ? (size_t)searchState.replacementLength
                        : strlen(searchState.replacement);

    for (int row = 0; row < buffer.numRows; row++)
    {
        Row *r = &buffer.rows[row];
        if (!r->chars || r->size <= 0)
            continue;

        size_t rowMatches = 0;
        size_t scanOff = 0;
        while (scanOff < (size_t)r->size)
        {
            const char *m = findBytes(r->chars + scanOff, (size_t)r->size - scanOff, searchState.query, qLen);
            if (!m)
                break;
            rowMatches++;
            scanOff = (size_t)(m - r->chars) + qLen;
        }

        if (rowMatches == 0)
            continue;

        size_t newLenEstimate = (size_t)r->size;
        if (repLen >= qLen)
        {
            size_t delta = repLen - qLen;
            if (delta > 0 && rowMatches > ((size_t)INT_MAX - (size_t)r->size) / delta)
                continue;
            newLenEstimate += rowMatches * delta;
        }
        else
        {
            newLenEstimate -= rowMatches * (qLen - repLen);
        }

        if (newLenEstimate > (size_t)INT_MAX - 1)
            continue;

        char *newChars = malloc(newLenEstimate + 1);
        if (!newChars)
            continue;

        size_t newLen = 0;
        size_t srcIdx = 0;
        while (srcIdx < (size_t)r->size)
        {
            const char *m = findBytes(r->chars + srcIdx, (size_t)r->size - srcIdx, searchState.query, qLen);
            if (!m)
            {
                size_t tail = (size_t)r->size - srcIdx;
                memcpy(newChars + newLen, r->chars + srcIdx, tail);
                newLen += tail;
                break;
            }

            size_t prefixLen = (size_t)(m - (r->chars + srcIdx));
            if (prefixLen > 0)
            {
                memcpy(newChars + newLen, r->chars + srcIdx, prefixLen);
                newLen += prefixLen;
            }

            recordReplaceUndo(
                row,
                (int)newLen,
                m,
                (int)qLen,
                searchState.replacement,
                (int)repLen
            );

            if (repLen > 0)
            {
                memcpy(newChars + newLen, searchState.replacement, repLen);
                newLen += repLen;
            }

            srcIdx = (size_t)(m - r->chars) + qLen;
            replacements++;
        }

        newChars[newLen] = '\0';
        free(r->chars);
        r->chars = newChars;
        r->size = (int)newLen;

        free(r->hl);
        r->hl = NULL;
        r->hlSize = 0;
    }

    if (replacements > 0)
    {
        buffer.modified = 1;
        refreshSearchMatches();
    }
    else
    {
        clampCursorToBuffer();
    }

    char status[64];
    snprintf(status, sizeof(status), "%d replacements made", replacements);
    editorSetStatusMessage(status);

    return replacements;
}
