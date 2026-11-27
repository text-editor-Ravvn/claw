#ifndef SEARCH_H
#define SEARCH_H

#define SEARCH_MAX_MATCHES 4096

typedef struct
{
    int active;

    int replaceMode;

    char query[128];
    int length;

    char replacement[128];
    int replacementLength;

    int matchRows[SEARCH_MAX_MATCHES];
    int matchCols[SEARCH_MAX_MATCHES];

    int matchCount;
    int currentMatch;

} SearchState;

extern SearchState searchState;

void openSearchPrompt(void);
void closeSearchPrompt(void);
void performSearch(void);
void nextMatch(void);
void previousMatch(void);
void openReplacePrompt(void);
void replaceCurrentMatch(void);
int replaceAllMatches(void);
void clearSearchResults(void);
void refreshSearchMatches(void);

#endif