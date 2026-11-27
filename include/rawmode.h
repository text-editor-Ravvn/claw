#ifndef RAWMODE_H
#define RAWMODE_H

/* Switch stdin to character-at-a-time mode and restore it on shutdown. */
void enableRawMode(void);
void disableRawMode(void);

/* Returns 1 if a terminal resize (SIGWINCH) occurred since the last check, 0 otherwise. */
int rawModeResizePending(void);

#endif
