#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#ifndef S_ISDIR
#ifdef _S_IFDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
#endif

#include "fileio.h"
#include "plugin.h"
#include "buffer.h"
#include "cursor.h"
#include "history.h"
#include "plugin_api.h"

extern Buffer buffer;

__attribute__((weak)) void historyInit(void)
{
}

static void freeRows(Buffer *target)
{
    /* Used for transactional loads so a failed load cannot leak partial rows. */
    for (int i = 0; i < target->numRows; i++)
    {
        free(target->rows[i].chars);
        free(target->rows[i].hl);
    }

    free(target->rows);
}

static int appendRow(Buffer *target, int *rowsCap, const char *chars, size_t size)
{
    /* Append a NUL-terminated editor row without using strlen on file bytes. */
    if (size > (size_t)INT_MAX - 1)
        return 0;

    if (target->numRows >= INT_MAX)
        return 0;

    if (target->numRows >= *rowsCap)
    {
        int newCap = (*rowsCap > 0) ? (*rowsCap <= INT_MAX / 2 ? *rowsCap * 2 : INT_MAX) : 16;
        if (newCap <= target->numRows)
            return 0;
        Row *rows = realloc(target->rows, sizeof(Row) * (size_t)newCap);
        if (!rows)
            return 0;
        target->rows = rows;
        *rowsCap = newCap;
    }

    char *rowChars = malloc(size + 1);
    if (!rowChars)
        return 0;

    if (size > 0)
        memcpy(rowChars, chars, size);
    rowChars[size] = '\0';
    target->rows[target->numRows].size = (int)size;
    target->rows[target->numRows].chars = rowChars;
    target->rows[target->numRows].hl = NULL;
    target->rows[target->numRows].hlSize = 0;
    target->rows[target->numRows].hlOpenState = 0;
    target->numRows++;
    return 1;
}

int openFile(const char *filename)
{
    if (!filename || !*filename)
        return 0;

    struct stat st;
    if (stat(filename, &st) == 0 && S_ISDIR(st.st_mode))
        return 0;

    /* Load into a temporary buffer and replace the active document only at EOF. */
    FILE *fp = fopen(filename, "rb");
    Buffer loaded = {0, NULL, 0, 0};
    int rowsCap = 0;
    char *line = NULL;
    size_t size = 0;
    size_t capacity = 0;
    int lastWasNewline = 0;
    int value;

    if (!fp)
        return 0;

    while ((value = fgetc(fp)) != EOF)
    {
        if (value == '\n')
        {
            /* Strip trailing CR on CRLF line endings. */
            if (size > 0 && line[size - 1] == '\r')
                size--;

            if (!appendRow(&loaded, &rowsCap, line, size))
                goto failure;
            size = 0;
            lastWasNewline = 1;
            continue;
        }

        if (size == capacity)
        {
            size_t newCapacity = capacity ? capacity * 2 : 128;
            char *newLine = realloc(line, newCapacity);

            if (!newLine)
                goto failure;

            line = newLine;
            capacity = newCapacity;
        }

        line[size++] = (char)value;
        lastWasNewline = 0;
    }

    if (ferror(fp))
        goto failure;

    if (size > 0 || loaded.numRows == 0)
    {
        if (!appendRow(&loaded, &rowsCap, line, size))
            goto failure;
    }

    loaded.endsWithNewline = lastWasNewline;
    loaded.modified = 0;
    free(line);
    fclose(fp);
    bufferFree();
    buffer = loaded;
    cursor.x = 0;
    cursor.y = 0;
    selectionClear();
    historyInit();
    return 1;

failure:
    free(line);
    freeRows(&loaded);
    fclose(fp);
    return 0;
}

static int writeBufferToStream(FILE *fp)
{
    for (int i = 0; i < buffer.numRows; i++)
    {
        if (buffer.rows[i].size > 0 &&
            fwrite(
                buffer.rows[i].chars,
                1,
                (size_t)buffer.rows[i].size,
                fp
            ) != (size_t)buffer.rows[i].size)
        {
            return 0;
        }

        if (i < buffer.numRows - 1 || buffer.endsWithNewline)
        {
            if (fputc('\n', fp) == EOF)
                return 0;
        }
    }
    return 1;
}

int saveFile(const char *filename)
{
    if (!filename || !*filename)
        return 0;

    int isSymlink = 0;
    int hasOrigMode = 0;
    unsigned int origMode = 0644;

#ifndef _WIN32
    struct stat lst;
    if (lstat(filename, &lst) == 0)
    {
        if (S_ISDIR(lst.st_mode))
            return 0;
        if (S_ISLNK(lst.st_mode))
            isSymlink = 1;
        hasOrigMode = 1;
        origMode = (unsigned int)(lst.st_mode & 07777);
    }
#else
    struct stat st;
    if (stat(filename, &st) == 0 && S_ISDIR(st.st_mode))
        return 0;
#endif

    if (isSymlink)
    {
        /* Preserve symlinks by writing directly through the link target. */
        FILE *fp = fopen(filename, "wb");
        if (!fp)
            return 0;
        if (!writeBufferToStream(fp) || fclose(fp) != 0)
            return 0;

        buffer.modified = 0;
        pluginTriggerEvent(PLUGIN_EVENT_SAVE);
        return 1;
    }

    char temporaryName[4096];
    FILE *fp = NULL;

#ifndef _WIN32
    int n = snprintf(temporaryName, sizeof(temporaryName), "%s.claw.XXXXXX", filename);
    if (n < 0 || (size_t)n >= sizeof(temporaryName))
        return 0;

    int fd = mkstemp(temporaryName);
    if (fd < 0)
        return 0;

    if (hasOrigMode)
        fchmod(fd, (mode_t)origMode);

    fp = fdopen(fd, "wb");
    if (!fp)
    {
        close(fd);
        remove(temporaryName);
        return 0;
    }
#else
    (void)hasOrigMode;
    (void)origMode;
    int n = snprintf(
        temporaryName,
        sizeof(temporaryName),
        "%s.claw.%lu.tmp",
        filename,
        (unsigned long)GetCurrentProcessId()
    );
    if (n < 0 || (size_t)n >= sizeof(temporaryName))
        return 0;

    fp = fopen(temporaryName, "wb");
    if (!fp)
        return 0;
#endif

    if (!writeBufferToStream(fp) || fclose(fp) != 0)
    {
        remove(temporaryName);
        return 0;
    }

#ifdef _WIN32
    if (!MoveFileExA(temporaryName, filename,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        remove(temporaryName);
        return 0;
    }
#else
    if (rename(temporaryName, filename) != 0)
    {
        remove(temporaryName);
        return 0;
    }
#endif

    buffer.modified = 0;
    pluginTriggerEvent(PLUGIN_EVENT_SAVE);
    return 1;
}
