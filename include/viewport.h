#ifndef VIEWPORT_H
#define VIEWPORT_H

#include "buffer.h"

typedef struct
{
    int screenRows;
    int screenCols;

    int rowOffset;
    int colOffset;

    /* Width of the line-number gutter (0 when line numbers are hidden). */
    int gutterWidth;

} Viewport;

extern Viewport viewport;

void viewportInit(void);

void scrollEditor(void);

void viewportUpdateSize(void);

/* Convert a raw byte offset in row to its 0-based visual display column. */
int viewportVisualCol(const Row *row, int byteCol);
#endif