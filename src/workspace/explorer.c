#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>

#ifndef S_ISDIR
#ifdef _S_IFDIR
#define S_ISDIR(mode) (((mode) & _S_IFDIR) == _S_IFDIR)
#elif defined(S_IFDIR)
#define S_ISDIR(mode) (((mode) & S_IFMT) == S_IFDIR)
#else
#define S_ISDIR(mode) (((mode) & 0040000) == 0040000)
#endif
#endif

#include "explorer.h"
#include "workspace.h"
#include "fileio.h"
#include "editor.h"
#include "recent.h"
#include "bookmark.h"

ExplorerState explorerState = {0};
extern char *currentFile;

static int entryCompare(const void *a, const void *b)
{
    const ExplorerEntry *ea = (const ExplorerEntry *)a;
    const ExplorerEntry *eb = (const ExplorerEntry *)b;

    /* Directories first */
    if (ea->isDir && !eb->isDir)
        return -1;
    if (!ea->isDir && eb->isDir)
        return 1;

    return strcasecmp(ea->name, eb->name);
}

void explorerRefresh(void)
{
    explorerState.count = 0;

    DIR *dir = opendir(explorerState.currentDir);
    if (!dir)
        return;

    size_t cap = 64;
    size_t total = 0;
    ExplorerEntry *temp = malloc(cap * sizeof(ExplorerEntry));
    if (!temp)
    {
        closedir(dir);
        return;
    }

    size_t dirLen = strlen(explorerState.currentDir);
    int hasTrailingSep = (dirLen > 0 && (explorerState.currentDir[dirLen - 1] == '/' ||
                                         explorerState.currentDir[dirLen - 1] == '\\'));

    struct dirent *d;
    while ((d = readdir(dir)) != NULL)
    {
        /* Ignore . and .. */
        if (strcmp(d->d_name, ".") == 0 || strcmp(d->d_name, "..") == 0)
            continue;

        /* Ignore .git directory by default */
        if (strcmp(d->d_name, ".git") == 0)
            continue;

        if (total >= cap)
        {
            if (cap > (size_t)-1 / 2 / sizeof(ExplorerEntry))
                break;
            size_t newCap = cap * 2;
            ExplorerEntry *grown = realloc(temp, newCap * sizeof(ExplorerEntry));
            if (!grown)
                break;
            temp = grown;
            cap = newCap;
        }

        ExplorerEntry *entry = &temp[total];
        snprintf(entry->name, sizeof(entry->name), "%s", d->d_name);
        snprintf(entry->fullPath, sizeof(entry->fullPath),
                 hasTrailingSep ? "%s%s" : "%s/%s",
                 explorerState.currentDir, d->d_name);

        struct stat st;
        if (stat(entry->fullPath, &st) == 0)
        {
#ifdef S_ISDIR
            entry->isDir = S_ISDIR(st.st_mode);
#else
            entry->isDir = (st.st_mode & _S_IFDIR) != 0;
#endif
            entry->sizeBytes = (long)st.st_size;
        }
        else
        {
            entry->isDir = 0;
            entry->sizeBytes = 0;
        }

        total++;
    }

    closedir(dir);

    /* Sort all entries before truncating to EXPLORER_MAX_ENTRIES */
    if (total > 1)
    {
        qsort(temp, total, sizeof(ExplorerEntry), entryCompare);
    }

    size_t copyCount = total < EXPLORER_MAX_ENTRIES ? total : EXPLORER_MAX_ENTRIES;
    if (copyCount > 0)
    {
        memcpy(explorerState.entries, temp, copyCount * sizeof(ExplorerEntry));
    }
    explorerState.count = (int)copyCount;
    free(temp);

    if (explorerState.selectedIndex >= explorerState.count)
    {
        explorerState.selectedIndex = explorerState.count > 0 ? explorerState.count - 1 : 0;
    }
}

void explorerOpen(const char *dirPath)
{
    explorerState.active = 1;
    explorerState.selectedIndex = 0;
    explorerState.scrollOffset = 0;

    int validDir = 0;
    if (dirPath && strlen(dirPath) > 0)
    {
        struct stat st;
        if (stat(dirPath, &st) == 0 && S_ISDIR(st.st_mode))
        {
            snprintf(explorerState.currentDir, sizeof(explorerState.currentDir), "%s", dirPath);
            validDir = 1;
        }
    }

    if (!validDir)
    {
        if (workspaceIsActive())
        {
            snprintf(explorerState.currentDir, sizeof(explorerState.currentDir), "%s", workspaceGetRoot());
        }
        else
        {
            snprintf(explorerState.currentDir, sizeof(explorerState.currentDir), ".");
        }
    }

    explorerRefresh();
}

void explorerClose(void)
{
    explorerState.active = 0;
}

void explorerSelectNext(void)
{
    if (explorerState.count == 0)
        return;

    if (explorerState.selectedIndex < explorerState.count - 1)
    {
        explorerState.selectedIndex++;
    }
}

void explorerSelectPrev(void)
{
    if (explorerState.count == 0)
        return;

    if (explorerState.selectedIndex > 0)
    {
        explorerState.selectedIndex--;
    }
}

int explorerEnter(void)
{
    if (explorerState.count == 0 || explorerState.selectedIndex >= explorerState.count)
        return 0;

    ExplorerEntry *sel = &explorerState.entries[explorerState.selectedIndex];
    if (sel->isDir)
    {
        snprintf(explorerState.currentDir, sizeof(explorerState.currentDir), "%s", sel->fullPath);
        explorerState.selectedIndex = 0;
        explorerState.scrollOffset = 0;
        explorerRefresh();
        return 0;
    }
    else
    {
        if (openFile(sel->fullPath))
        {
            if (currentFile)
                free(currentFile);
            currentFile = strdup(sel->fullPath);
            recentAddFile(sel->fullPath);
            bookmarkClearAll();
            explorerClose();
            return 1;
        }
    }
    return 0;
}

void explorerGoUp(void)
{
    size_t len = strlen(explorerState.currentDir);
    while (len > 1 && (explorerState.currentDir[len - 1] == '/' ||
                       explorerState.currentDir[len - 1] == '\\'))
    {
        if (len == 3 && explorerState.currentDir[1] == ':')
            break;
        explorerState.currentDir[--len] = '\0';
    }

    if (strcmp(explorerState.currentDir, "/") == 0 ||
        (len == 3 && explorerState.currentDir[1] == ':' &&
         (explorerState.currentDir[2] == '\\' || explorerState.currentDir[2] == '/')))
    {
        return;
    }

    if (strcmp(explorerState.currentDir, ".") == 0)
    {
        snprintf(explorerState.currentDir, sizeof(explorerState.currentDir), "..");
    }
    else if (strcmp(explorerState.currentDir, "..") == 0 ||
             (len >= 3 && (strcmp(explorerState.currentDir + len - 3, "/..") == 0 ||
                           strcmp(explorerState.currentDir + len - 3, "\\..") == 0)))
    {
        snprintf(explorerState.currentDir + len,
                 sizeof(explorerState.currentDir) - len, "/..");
    }
    else
    {
        char *slash = strrchr(explorerState.currentDir, '/');
        char *backslash = strrchr(explorerState.currentDir, '\\');
        char *lastSep = (slash > backslash) ? slash : backslash;

        if (!lastSep)
        {
            snprintf(explorerState.currentDir, sizeof(explorerState.currentDir), ".");
        }
        else if (lastSep == explorerState.currentDir)
        {
            explorerState.currentDir[1] = '\0';
        }
        else if (lastSep == explorerState.currentDir + 2 && explorerState.currentDir[1] == ':')
        {
            explorerState.currentDir[3] = '\0';
        }
        else
        {
            *lastSep = '\0';
        }
    }

    explorerState.selectedIndex = 0;
    explorerState.scrollOffset = 0;
    explorerRefresh();
}

const char *explorerGetSelectedPath(void)
{
    if (explorerState.count == 0 || explorerState.selectedIndex >= explorerState.count)
        return NULL;
    return explorerState.entries[explorerState.selectedIndex].fullPath;
}

int explorerIsSelectedDir(void)
{
    if (explorerState.count == 0 || explorerState.selectedIndex >= explorerState.count)
        return 0;
    return explorerState.entries[explorerState.selectedIndex].isDir;
}
