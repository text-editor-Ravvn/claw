/* Claw Swarm Intelligence & Multi-Agent Protocol Header (Phase 14) */
#ifndef SWARM_H
#define SWARM_H

#include <stddef.h>

#define SWARM_MAX_AGENTS 32
#define SWARM_MAX_TASKS 64
#define SWARM_AGENT_NAME_MAX 64
#define SWARM_TASK_TITLE_MAX 96
#define SWARM_TASK_DESC_MAX 256
#define SWARM_PROPOSAL_MAX 1024

typedef enum
{
    SWARM_ROLE_REVIEWER = 0,
    SWARM_ROLE_REFACTOR,
    SWARM_ROLE_SECURITY,
    SWARM_ROLE_TESTER,
    SWARM_ROLE_ARCHITECT
} SwarmAgentRole;

typedef enum
{
    SWARM_AGENT_IDLE = 0,
    SWARM_AGENT_WORKING,
    SWARM_AGENT_PROPOSING,
    SWARM_AGENT_OFFLINE
} SwarmAgentStatus;

typedef enum
{
    SWARM_TASK_PENDING = 0,
    SWARM_TASK_IN_PROGRESS,
    SWARM_TASK_PROPOSED,
    SWARM_TASK_APPROVED,
    SWARM_TASK_REJECTED,
    SWARM_TASK_APPLIED
} SwarmTaskStatus;

typedef struct
{
    int id;
    char name[SWARM_AGENT_NAME_MAX];
    SwarmAgentRole role;
    SwarmAgentStatus status;
    int tasksCompleted;
    int reputationScore; /* 0 - 100 */
} SwarmAgent;

typedef struct
{
    int id;
    char title[SWARM_TASK_TITLE_MAX];
    char description[SWARM_TASK_DESC_MAX];
    char targetFile[256];
    int targetLine;
    int assignedAgentId;
    SwarmTaskStatus status;
    char proposalDiff[SWARM_PROPOSAL_MAX];
    int votesFor;
    int votesAgainst;
    int confidenceScore; /* 0 - 100 */
} SwarmTask;

typedef struct
{
    int active;
    int currentTab; /* 0=Tasks, 1=Agents, 2=Proposals */
    int selectedIndex;
    int scrollOffset;
    char statusMessage[128];
} SwarmDashboardState;

extern SwarmDashboardState swarmUI;

/* --- Swarm Core Engine --- */
int swarmInit(void);
void swarmShutdown(void);
int swarmRegisterAgent(const char *name, SwarmAgentRole role);
int swarmCreateTask(const char *title, const char *description, const char *file, int line);
int swarmDispatchTask(int taskId);
int swarmSubmitProposal(int taskId, int agentId, const char *proposalDiff, int confidenceScore);
int swarmConsensusVote(int taskId, int agentId, int approve);
int swarmApplyProposal(int taskId);

int swarmGetAgentCount(void);
const SwarmAgent *swarmGetAgent(int index);
const SwarmAgent *swarmFindAgentById(int agentId);

int swarmGetTaskCount(void);
const SwarmTask *swarmGetTask(int index);
const SwarmTask *swarmFindTaskById(int taskId);

const char *swarmRoleName(SwarmAgentRole role);
const char *swarmStatusName(SwarmTaskStatus status);

/* --- Interactive Swarm UI Modal --- */
void swarmDashboardOpen(void);
void swarmDashboardClose(void);
int swarmDashboardIsActive(void);
void swarmDashboardHandleKey(int key, int modifiers);
void swarmDashboardDraw(void);

#endif /* SWARM_H */
