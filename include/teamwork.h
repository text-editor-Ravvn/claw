/* Claw Real-Time Teamwork & Collaboration Engine Header (Phase 15) */
#ifndef TEAMWORK_H
#define TEAMWORK_H

#include <stddef.h>

#define TEAMWORK_MAX_PEERS 16
#define TEAMWORK_MAX_MESSAGES 32
#define TEAMWORK_NAME_MAX 48
#define TEAMWORK_MSG_MAX 160

typedef struct
{
    int id;
    char username[TEAMWORK_NAME_MAX];
    int colorIndex; /* 1..6 -> Red, Green, Yellow, Blue, Magenta, Cyan */
    char activeFile[256];
    int cursorX;
    int cursorY;
    int selectionActive;
    int selStartX, selStartY;
    int selEndX, selEndY;
    int isOnline;
} TeamPeer;

typedef struct
{
    int id;
    char sender[TEAMWORK_NAME_MAX];
    char text[TEAMWORK_MSG_MAX];
    char timestamp[16];
} TeamMessage;

typedef struct
{
    int active;
    int currentTab; /* 0=Peers, 1=Chat */
    int selectedIndex;
    char inputBuffer[TEAMWORK_MSG_MAX];
    int inputLen;
    char statusMessage[128];
} TeamworkModalState;

extern TeamworkModalState teamworkUI;

/* --- Teamwork Core Engine --- */
int teamworkInit(void);
void teamworkShutdown(void);
int teamworkConnect(const char *sessionName, const char *username);
void teamworkDisconnect(void);
int teamworkIsConnected(void);

const char *teamworkGetSessionName(void);
const char *teamworkGetLocalUser(void);

int teamworkUpdateLocalCursor(const char *file, int x, int y);
int teamworkUpdateLocalSelection(int active, int sx, int sy, int ex, int ey);
int teamworkBroadcastMessage(const char *text);

int teamworkPeerCount(void);
const TeamPeer *teamworkGetPeer(int index);
const TeamPeer *teamworkFindPeerById(int peerId);
const TeamPeer *teamworkGetPeerAt(const char *file, int row, int col);

int teamworkAddRemotePeer(int id, const char *username, int colorIndex);
int teamworkUpdateRemoteCursor(int peerId, const char *file, int x, int y);

int teamworkMessageCount(void);
const TeamMessage *teamworkGetMessage(int index);

const char *teamworkPeerColorAnsi(int colorIndex);

/* --- Teamwork UI Modal --- */
void teamworkModalOpen(void);
void teamworkModalClose(void);
int teamworkModalIsActive(void);
void teamworkModalHandleKey(int key, int modifiers);
void teamworkModalDraw(void);

#endif /* TEAMWORK_H */
