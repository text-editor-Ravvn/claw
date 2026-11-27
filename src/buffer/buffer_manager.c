#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifndef S_ISDIR
#ifdef _S_IFDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
#endif

#include "buffer_manager.h"
#include "editor.h"
#include "viewport.h"
#include "fileio.h"
#include "highlight.h"
#include "git.h"
#include "split.h"
#include "search.h"
#include "history.h"

BufferManager bufferManager = {0};
static int nextBufferId = 1;

extern Buffer buffer;
extern Cursor cursor;
extern Viewport viewport;
extern char *currentFile;

/* Weak hooks so standalone unit tests that omit search.c/history.c still link. */
__attribute__((weak)) void clearSearchResults(void)
{
}

__attribute__((weak)) void historySelectBuffer(int bufferId)
{
    (void)bufferId;
}

__attribute__((weak)) void historyRemoveBuffer(int bufferId)
{
    (void)bufferId;
}

__attribute__((weak)) void historyInitAll(void)
{
}

static void extractBaseName(const char *path, char *out, size_t outSize)
{
    if (!path || !*path)
    {
        snprintf(out, outSize, "[Untitled]");
        return;
    }

    size_t len = strlen(path);
    while (len > 1 && (path[len - 1] == '/' || path[len - 1] == '\\'))
        len--;

    char temp[BUFFER_PATH_MAX];
    if (len >= sizeof(temp))
        len = sizeof(temp) - 1;
    memcpy(temp, path, len);
    temp[len] = '\0';

    const char *lastSlash = strrchr(temp, '/');
    const char *lastBackslash = strrchr(temp, '\\');
    const char *base = temp;

    if (lastSlash && lastSlash + 1 > base)
        base = lastSlash + 1;
    if (lastBackslash && lastBackslash + 1 > base)
        base = lastBackslash + 1;

    snprintf(out, outSize, "%s", base[0] ? base : temp);
}

static void normalizePathForCompare(const char *path, char *out, size_t outSize)
{
    if (!path || !out || outSize == 0)
        return;

    char temp[BUFFER_PATH_MAX];
    size_t tIdx = 0;
    for (const char *p = path; *p && tIdx + 1 < sizeof(temp); p++)
    {
        char c = *p;
#ifdef _WIN32
        if (c == '\\')
            c = '/';
#endif
        temp[tIdx++] = c;
    }
    temp[tIdx] = '\0';

    /* Collapse '.', '..', and duplicate '/' segments lexically. */
    const char *segs[128];
    int segLens[128];
    int segCount = 0;
    int isAbs = (temp[0] == '/');

    const char *cur = temp;
    while (*cur)
    {
        while (*cur == '/')
            cur++;
        if (!*cur)
            break;

        const char *start = cur;
        while (*cur && *cur != '/')
            cur++;
        int len = (int)(cur - start);

        if (len == 1 && start[0] == '.')
            continue;
        if (len == 2 && start[0] == '.' && start[1] == '.')
        {
            if (segCount > 0 && !(segLens[segCount - 1] == 2 &&
                segs[segCount - 1][0] == '.' && segs[segCount - 1][1] == '.'))
            {
                segCount--;
                continue;
            }
            if (isAbs)
                continue;
        }
        if (segCount < 128)
        {
            segs[segCount] = start;
            segLens[segCount] = len;
            segCount++;
        }
    }

    size_t idx = 0;
    if (isAbs && idx + 1 < outSize)
        out[idx++] = '/';
    for (int i = 0; i < segCount; i++)
    {
        if (i > 0 && idx + 1 < outSize)
            out[idx++] = '/';
        for (int j = 0; j < segLens[i] && idx + 1 < outSize; j++)
            out[idx++] = segs[i][j];
    }
    if (idx == 0 && outSize > 1)
        out[idx++] = '.';
    out[idx] = '\0';
}

static void freeDocRows(Buffer *doc)
{
    if (!doc || !doc->rows)
        return;

    for (int i = 0; i < doc->numRows; i++)
    {
        free(doc->rows[i].chars);
        free(doc->rows[i].hl);
    }
    free(doc->rows);
    doc->rows = NULL;
    doc->numRows = 0;
    doc->endsWithNewline = 0;
    doc->modified = 0;
}

static void initEmptyDoc(Buffer *doc)
{
    doc->numRows = 1;
    doc->endsWithNewline = 0;
    doc->modified = 0;
    doc->rows = malloc(sizeof(Row));
    if (!doc->rows)
    {
        doc->numRows = 0;
        return;
    }
    doc->rows[0].size = 0;
    doc->rows[0].chars = malloc(1);
    if (!doc->rows[0].chars)
    {
        free(doc->rows);
        doc->rows = NULL;
        doc->numRows = 0;
        return;
    }
    doc->rows[0].chars[0] = '\0';
    doc->rows[0].hl = NULL;
    doc->rows[0].hlSize = 0;
    doc->rows[0].hlOpenState = 0;
}

void bufferManagerInit(void)
{
    if (bufferManager.count > 0)
    {
        bufferManagerSyncFromGlobal();
    }
    else if (buffer.rows != NULL)
    {
        bufferFree();
    }

    bufferManagerFreeAll();
    bufferManager.count = 1;
    bufferManager.activeIndex = 0;

    FileBuffer *fb = &bufferManager.buffers[0];
    fb->id = nextBufferId++;
    fb->active = 1;
    fb->filename[0] = '\0';
    snprintf(fb->displayName, sizeof(fb->displayName), "[Untitled]");
    initEmptyDoc(&fb->doc);
    fb->cursor.x = 0;
    fb->cursor.y = 0;
    fb->cursor.desiredX = 0;
    fb->rowOffset = 0;
    fb->colOffset = 0;

    /* Sync active slot to global state */
    bufferManagerSyncToGlobal();
    historySelectBuffer(fb->id);
}

int bufferManagerCount(void)
{
    return bufferManager.count;
}

int bufferManagerActiveIndex(void)
{
    return bufferManager.activeIndex;
}

FileBuffer *bufferManagerGet(int index)
{
    if (index < 0 || index >= bufferManager.count)
        return NULL;
    return &bufferManager.buffers[index];
}

FileBuffer *bufferManagerGetActive(void)
{
    if (bufferManager.activeIndex < 0 || bufferManager.activeIndex >= bufferManager.count)
        return NULL;
    return &bufferManager.buffers[bufferManager.activeIndex];
}

int bufferManagerFind(const char *filename)
{
    if (!filename || !*filename)
        return -1;

    char targetNorm[BUFFER_PATH_MAX];
    normalizePathForCompare(filename, targetNorm, sizeof(targetNorm));

    for (int i = 0; i < bufferManager.count; i++)
    {
        if (bufferManager.buffers[i].filename[0] == '\0')
            continue;

        if (strcmp(bufferManager.buffers[i].filename, filename) == 0)
            return i;

        char existingNorm[BUFFER_PATH_MAX];
        normalizePathForCompare(bufferManager.buffers[i].filename, existingNorm, sizeof(existingNorm));
        if (strcmp(existingNorm, targetNorm) == 0)
            return i;
    }
    return -1;
}

void bufferManagerSyncFromGlobal(void)
{
    if (bufferManager.activeIndex < 0 || bufferManager.activeIndex >= bufferManager.count)
        return;

    FileBuffer *fb = &bufferManager.buffers[bufferManager.activeIndex];
    fb->doc = buffer;
    fb->cursor = cursor;
    fb->rowOffset = viewport.rowOffset;
    fb->colOffset = viewport.colOffset;

    if (currentFile && currentFile[0] != '\0')
    {
        snprintf(fb->filename, sizeof(fb->filename), "%s", currentFile);
        extractBaseName(currentFile, fb->displayName, sizeof(fb->displayName));
    }
}

void bufferManagerSyncToGlobal(void)
{
    if (bufferManager.activeIndex < 0 || bufferManager.activeIndex >= bufferManager.count)
        return;

    FileBuffer *fb = &bufferManager.buffers[bufferManager.activeIndex];
    buffer = fb->doc;
    cursor = fb->cursor;
    viewport.rowOffset = fb->rowOffset;
    viewport.colOffset = fb->colOffset;

    if (currentFile)
    {
        free(currentFile);
        currentFile = NULL;
    }

    if (fb->filename[0] != '\0')
    {
        currentFile = strdup(fb->filename);
    }
}

int bufferManagerSwitchTo(int index)
{
    if (index < 0 || index >= bufferManager.count)
        return 0;

    if (splitIsActive())
    {
        splitLayout.panes[splitLayout.activePane].bufferIndex = index;
    }

    if (index == bufferManager.activeIndex)
        return 0;

    selectionClear();
    clearSearchResults();

    bufferManagerSyncFromGlobal();
    bufferManager.activeIndex = index;
    bufferManagerSyncToGlobal();
    historySelectBuffer(bufferManager.buffers[index].id);

    if (splitIsActive())
    {
        splitLayout.panes[splitLayout.activePane].cursorX = cursor.x;
        splitLayout.panes[splitLayout.activePane].cursorY = cursor.y;
        splitLayout.panes[splitLayout.activePane].rowOffset = viewport.rowOffset;
        splitLayout.panes[splitLayout.activePane].colOffset = viewport.colOffset;
    }

    highlightInit();
    gitRefreshStatus(currentFile);
    return 1;
}

int bufferManagerNext(void)
{
    if (bufferManager.count <= 1)
        return 0;

    int otherBuf = splitIsActive() ? splitLayout.panes[1 - splitLayout.activePane].bufferIndex : -1;
    int nextIdx = (bufferManager.activeIndex + 1) % bufferManager.count;
    if (splitIsActive() && nextIdx == otherBuf)
    {
        if (bufferManager.count <= 2)
            return 0;
        nextIdx = (nextIdx + 1) % bufferManager.count;
    }
    return bufferManagerSwitchTo(nextIdx);
}

int bufferManagerPrev(void)
{
    if (bufferManager.count <= 1)
        return 0;

    int otherBuf = splitIsActive() ? splitLayout.panes[1 - splitLayout.activePane].bufferIndex : -1;
    int prevIdx = (bufferManager.activeIndex - 1 + bufferManager.count) % bufferManager.count;
    if (splitIsActive() && prevIdx == otherBuf)
    {
        if (bufferManager.count <= 2)
            return 0;
        prevIdx = (prevIdx - 1 + bufferManager.count) % bufferManager.count;
    }
    return bufferManagerSwitchTo(prevIdx);
}

int bufferManagerNew(const char *optionalName)
{
    if (bufferManager.count >= BUFFER_MAX_COUNT)
        return -1;

    selectionClear();
    clearSearchResults();
    bufferManagerSyncFromGlobal();

    int newIdx = bufferManager.count;
    FileBuffer *fb = &bufferManager.buffers[newIdx];
    memset(fb, 0, sizeof(*fb));
    fb->id = nextBufferId++;
    fb->active = 1;

    if (optionalName && *optionalName)
    {
        snprintf(fb->filename, sizeof(fb->filename), "%s", optionalName);
        extractBaseName(optionalName, fb->displayName, sizeof(fb->displayName));
    }
    else
    {
        fb->filename[0] = '\0';
        snprintf(fb->displayName, sizeof(fb->displayName), "[Untitled-%d]", fb->id);
    }

    initEmptyDoc(&fb->doc);
    fb->cursor.x = 0;
    fb->cursor.y = 0;
    fb->cursor.desiredX = 0;
    fb->rowOffset = 0;
    fb->colOffset = 0;

    bufferManager.count++;
    bufferManager.activeIndex = newIdx;
    bufferManagerSyncToGlobal();
    historySelectBuffer(fb->id);

    if (splitIsActive())
    {
        splitLayout.panes[splitLayout.activePane].bufferIndex = newIdx;
        splitLayout.panes[splitLayout.activePane].cursorX = 0;
        splitLayout.panes[splitLayout.activePane].cursorY = 0;
        splitLayout.panes[splitLayout.activePane].rowOffset = 0;
        splitLayout.panes[splitLayout.activePane].colOffset = 0;
    }

    highlightInit();
    gitRefreshStatus(currentFile);
    return newIdx;
}

int bufferManagerOpen(const char *filename)
{
    if (!filename || !*filename)
        return -1;

    struct stat st;
    if (stat(filename, &st) == 0 && S_ISDIR(st.st_mode))
        return -1;

    /* Check if already open */
    int existing = bufferManagerFind(filename);
    if (existing >= 0)
    {
        bufferManagerSwitchTo(existing);
        if (splitIsActive())
        {
            splitLayout.panes[splitLayout.activePane].bufferIndex = existing;
            splitLayout.panes[splitLayout.activePane].cursorX = cursor.x;
            splitLayout.panes[splitLayout.activePane].cursorY = cursor.y;
            splitLayout.panes[splitLayout.activePane].rowOffset = viewport.rowOffset;
            splitLayout.panes[splitLayout.activePane].colOffset = viewport.colOffset;
        }
        return existing;
    }

    selectionClear();
    clearSearchResults();
    bufferManagerSyncFromGlobal();

    /* If current buffer is single, untitled, empty, and unmodified, reuse it */
    FileBuffer *cur = bufferManagerGetActive();
    int targetIdx = -1;
    int otherPaneBuffer = splitIsActive() ? splitLayout.panes[1 - splitLayout.activePane].bufferIndex : -1;
    if (cur && cur->filename[0] == '\0' &&
        cur->doc.modified == 0 && cur->doc.numRows == 1 && cur->doc.rows[0].size == 0 &&
        (!splitIsActive() || bufferManager.activeIndex != otherPaneBuffer))
    {
        targetIdx = bufferManager.activeIndex;
        historyRemoveBuffer(cur->id);
        freeDocRows(&cur->doc);
    }
    else if (bufferManager.count < BUFFER_MAX_COUNT)
    {
        targetIdx = bufferManager.count;
        bufferManager.count++;
    }
    else
    {
        return -1; /* Maximum buffers reached */
    }

    bufferManager.activeIndex = targetIdx;
    FileBuffer *fb = &bufferManager.buffers[targetIdx];
    memset(fb, 0, sizeof(*fb));
    fb->id = nextBufferId++;
    fb->active = 1;
    snprintf(fb->filename, sizeof(fb->filename), "%s", filename);
    extractBaseName(filename, fb->displayName, sizeof(fb->displayName));
    initEmptyDoc(&fb->doc);
    fb->cursor.x = 0;
    fb->cursor.y = 0;
    fb->cursor.desiredX = 0;
    fb->rowOffset = 0;
    fb->colOffset = 0;

    bufferManagerSyncToGlobal();
    historySelectBuffer(fb->id);

    if (splitIsActive())
    {
        splitLayout.panes[splitLayout.activePane].bufferIndex = targetIdx;
        splitLayout.panes[splitLayout.activePane].cursorX = 0;
        splitLayout.panes[splitLayout.activePane].cursorY = 0;
        splitLayout.panes[splitLayout.activePane].rowOffset = 0;
        splitLayout.panes[splitLayout.activePane].colOffset = 0;
    }

    if (openFile(filename))
    {
        viewport.rowOffset = 0;
        viewport.colOffset = 0;
        cursor.x = 0;
        cursor.y = 0;
        cursor.desiredX = 0;
        bufferManagerSyncFromGlobal();
        if (splitIsActive())
        {
            splitLayout.panes[splitLayout.activePane].bufferIndex = targetIdx;
            splitLayout.panes[splitLayout.activePane].cursorX = 0;
            splitLayout.panes[splitLayout.activePane].cursorY = 0;
            splitLayout.panes[splitLayout.activePane].rowOffset = 0;
            splitLayout.panes[splitLayout.activePane].colOffset = 0;
        }
        highlightInit();
        gitRefreshStatus(currentFile);
        return targetIdx;
    }

    /* Fallback: open failed, keep empty doc with filename */
    viewport.rowOffset = 0;
    viewport.colOffset = 0;
    cursor.x = 0;
    cursor.y = 0;
    cursor.desiredX = 0;
    bufferManagerSyncFromGlobal();
    if (splitIsActive())
    {
        splitLayout.panes[splitLayout.activePane].bufferIndex = targetIdx;
        splitLayout.panes[splitLayout.activePane].cursorX = 0;
        splitLayout.panes[splitLayout.activePane].cursorY = 0;
        splitLayout.panes[splitLayout.activePane].rowOffset = 0;
        splitLayout.panes[splitLayout.activePane].colOffset = 0;
    }
    highlightInit();
    gitRefreshStatus(currentFile);
    return targetIdx;
}

int bufferManagerClose(int index)
{
    if (index < 0 || index >= bufferManager.count)
        return 0;

    selectionClear();
    clearSearchResults();
    bufferManagerSyncFromGlobal();

    FileBuffer *closing = &bufferManager.buffers[index];
    historyRemoveBuffer(closing->id);
    freeDocRows(&closing->doc);

    if (bufferManager.count == 1)
    {
        /* Last buffer: re-initialize as clean untitled */
        closing->id = nextBufferId++;
        closing->active = 1;
        closing->filename[0] = '\0';
        snprintf(closing->displayName, sizeof(closing->displayName), "[Untitled]");
        initEmptyDoc(&closing->doc);
        closing->cursor.x = 0;
        closing->cursor.y = 0;
        closing->cursor.desiredX = 0;
        closing->rowOffset = 0;
        closing->colOffset = 0;
        bufferManager.activeIndex = 0;
        bufferManagerSyncToGlobal();
        historySelectBuffer(closing->id);
        highlightInit();
        gitRefreshStatus(NULL);
        return 1;
    }

    /* Shift subsequent buffers left */
    for (int i = index; i < bufferManager.count - 1; i++)
    {
        bufferManager.buffers[i] = bufferManager.buffers[i + 1];
    }
    memset(&bufferManager.buffers[bufferManager.count - 1], 0, sizeof(FileBuffer));
    bufferManager.count--;

    if (bufferManager.activeIndex >= bufferManager.count)
    {
        bufferManager.activeIndex = bufferManager.count - 1;
    }
    else if (index < bufferManager.activeIndex)
    {
        bufferManager.activeIndex--;
    }

    /* Update split panes if active */
    if (splitIsActive())
    {
        int needsReassign[2] = {0, 0};
        for (int p = 0; p < 2; p++)
        {
            if (splitLayout.panes[p].bufferIndex == index)
            {
                needsReassign[p] = 1;
            }
            else if (splitLayout.panes[p].bufferIndex > index)
            {
                splitLayout.panes[p].bufferIndex--;
            }
        }

        for (int p = 0; p < 2; p++)
        {
            if (needsReassign[p])
            {
                int otherPane = 1 - p;
                int otherBuf = needsReassign[otherPane] ? -1 : splitLayout.panes[otherPane].bufferIndex;
                int chosen = -1;
                for (int b = 0; b < bufferManager.count; b++)
                {
                    if (b != otherBuf)
                    {
                        chosen = b;
                        break;
                    }
                }
                if (chosen >= 0)
                    splitLayout.panes[p].bufferIndex = chosen;
                else
                    splitLayout.panes[p].bufferIndex = 0;

                splitLayout.panes[p].cursorX = 0;
                splitLayout.panes[p].cursorY = 0;
                splitLayout.panes[p].rowOffset = 0;
                splitLayout.panes[p].colOffset = 0;
                needsReassign[p] = 0;
            }
        }

        /* Ensure activeIndex tracks the active pane's buffer */
        bufferManager.activeIndex = splitLayout.panes[splitLayout.activePane].bufferIndex;
    }

    bufferManagerSyncToGlobal();
    historySelectBuffer(bufferManager.buffers[bufferManager.activeIndex].id);
    highlightInit();
    gitRefreshStatus(currentFile);
    return 1;
}

int bufferManagerCloseActive(void)
{
    return bufferManagerClose(bufferManager.activeIndex);
}

void bufferManagerFreeAll(void)
{
    if (bufferManager.count > 0)
        bufferManagerSyncFromGlobal();

    for (int i = 0; i < bufferManager.count; i++)
    {
        freeDocRows(&bufferManager.buffers[i].doc);
    }
    memset(&bufferManager, 0, sizeof(bufferManager));
    historyInitAll();
    buffer.rows = NULL;
    buffer.numRows = 0;
    buffer.endsWithNewline = 0;
    buffer.modified = 0;
}

const char *bufferManagerGetDisplayName(int index)
{
    FileBuffer *fb = bufferManagerGet(index);
    if (!fb)
        return "[Unknown]";
    return fb->displayName;
}

/* Weak fallback definitions when highlight.c is not linked in standalone unit tests */
__attribute__((weak)) const char *highlightLanguageName(void)
{
    return "Plain Text";
}

__attribute__((weak)) const SyntaxDef *highlightFindLanguageByFilename(const char *filename)
{
    (void)filename;
    return NULL;
}

__attribute__((weak)) const SyntaxDef *highlightDetectLanguageFromContent(const char *firstLine)
{
    (void)firstLine;
    return NULL;
}

const char *bufferManagerGetLanguage(int index)
{
    if (index < 0 || index >= bufferManager.count)
        return "Plain Text";

    FileBuffer *fb = &bufferManager.buffers[index];
    if (index == bufferManager.activeIndex)
        return highlightLanguageName();

    if (fb->filename[0] != '\0')
    {
        const SyntaxDef *def = highlightFindLanguageByFilename(fb->filename);
        if (def)
            return def->name;
    }

    if (fb->doc.numRows > 0 && fb->doc.rows && fb->doc.rows[0].chars)
    {
        const SyntaxDef *def = highlightDetectLanguageFromContent(fb->doc.rows[0].chars);
        if (def)
            return def->name;
    }

    return "Plain Text";
}
