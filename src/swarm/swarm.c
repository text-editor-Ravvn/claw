/* Claw Swarm Intelligence & Multi-Agent Protocol Engine (Phase 14) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "swarm.h"
#include "editor.h"

static SwarmAgent agents[SWARM_MAX_AGENTS];
static int agentCount = 0;
static int nextAgentId = 100;

static SwarmTask tasks[SWARM_MAX_TASKS];
static int taskCount = 0;
static int nextTaskId = 1;

SwarmDashboardState swarmUI = {0, 0, 0, 0, ""};

int swarmInit(void)
{
    agentCount = 0;
    taskCount = 0;
    nextAgentId = 100;
    nextTaskId = 1;
    memset(agents, 0, sizeof(agents));
    memset(tasks, 0, sizeof(tasks));
    memset(&swarmUI, 0, sizeof(swarmUI));

    /* Bootstrap default swarm specialist agents */
    swarmRegisterAgent("Reviewer-Alpha", SWARM_ROLE_REVIEWER);
    swarmRegisterAgent("Refactor-Prime", SWARM_ROLE_REFACTOR);
    swarmRegisterAgent("Security-Shield", SWARM_ROLE_SECURITY);
    swarmRegisterAgent("Tester-Automata", SWARM_ROLE_TESTER);
    swarmRegisterAgent("Architect-Core", SWARM_ROLE_ARCHITECT);

    return 1;
}

void swarmShutdown(void)
{
    agentCount = 0;
    taskCount = 0;
}

int swarmRegisterAgent(const char *name, SwarmAgentRole role)
{
    if (!name || name[0] == '\0' || agentCount >= SWARM_MAX_AGENTS)
        return -1;

    int id = nextAgentId++;
    SwarmAgent *a = &agents[agentCount++];
    a->id = id;
    snprintf(a->name, sizeof(a->name), "%s", name);
    a->role = role;
    a->status = SWARM_AGENT_IDLE;
    a->tasksCompleted = 0;
    a->reputationScore = 95;

    return id;
}

int swarmCreateTask(const char *title, const char *description, const char *file, int line)
{
    if (!title || title[0] == '\0' || taskCount >= SWARM_MAX_TASKS)
        return -1;

    int id = nextTaskId++;
    SwarmTask *t = &tasks[taskCount++];
    t->id = id;
    snprintf(t->title, sizeof(t->title), "%s", title);
    if (description)
        snprintf(t->description, sizeof(t->description), "%s", description);
    else
        t->description[0] = '\0';

    if (file)
        snprintf(t->targetFile, sizeof(t->targetFile), "%s", file);
    else
        t->targetFile[0] = '\0';

    t->targetLine = line;
    t->assignedAgentId = -1;
    t->status = SWARM_TASK_PENDING;
    t->proposalDiff[0] = '\0';
    t->votesFor = 0;
    t->votesAgainst = 0;
    t->confidenceScore = 0;

    return id;
}

int swarmDispatchTask(int taskId)
{
    SwarmTask *t = NULL;
    for (int i = 0; i < taskCount; i++)
    {
        if (tasks[i].id == taskId)
        {
            t = &tasks[i];
            break;
        }
    }
    if (!t || t->status != SWARM_TASK_PENDING)
        return 0;

    /* Find idle agent */
    int assigned = -1;
    for (int i = 0; i < agentCount; i++)
    {
        if (agents[i].status == SWARM_AGENT_IDLE)
        {
            agents[i].status = SWARM_AGENT_WORKING;
            assigned = agents[i].id;
            break;
        }
    }

    if (assigned < 0 && agentCount > 0)
    {
        /* Assign to first agent */
        assigned = agents[0].id;
        agents[0].status = SWARM_AGENT_WORKING;
    }

    t->assignedAgentId = assigned;
    t->status = SWARM_TASK_IN_PROGRESS;
    return 1;
}

int swarmSubmitProposal(int taskId, int agentId, const char *proposalDiff, int confidenceScore)
{
    SwarmTask *t = NULL;
    for (int i = 0; i < taskCount; i++)
    {
        if (tasks[i].id == taskId)
        {
            t = &tasks[i];
            break;
        }
    }
    if (!t || !proposalDiff)
        return 0;

    t->assignedAgentId = agentId;
    snprintf(t->proposalDiff, sizeof(t->proposalDiff), "%s", proposalDiff);
    t->confidenceScore = (confidenceScore < 0) ? 0 : (confidenceScore > 100 ? 100 : confidenceScore);
    t->status = SWARM_TASK_PROPOSED;
    t->votesFor = 1; /* Agent self-approval */
    t->votesAgainst = 0;

    /* Mark agent proposing */
    for (int i = 0; i < agentCount; i++)
    {
        if (agents[i].id == agentId)
        {
            agents[i].status = SWARM_AGENT_PROPOSING;
            break;
        }
    }

    return 1;
}

int swarmConsensusVote(int taskId, int agentId, int approve)
{
    if (agentId <= 0 || !swarmFindAgentById(agentId))
        return 0;

    SwarmTask *t = NULL;
    for (int i = 0; i < taskCount; i++)
    {
        if (tasks[i].id == taskId)
        {
            t = &tasks[i];
            break;
        }
    }
    if (!t || t->status != SWARM_TASK_PROPOSED)
        return 0;

    if (approve)
    {
        t->votesFor++;
        if (t->votesFor >= 2)
            t->status = SWARM_TASK_APPROVED;
    }
    else
    {
        t->votesAgainst++;
        if (t->votesAgainst >= 2)
            t->status = SWARM_TASK_REJECTED;
    }

    return 1;
}

int swarmApplyProposal(int taskId)
{
    SwarmTask *t = NULL;
    for (int i = 0; i < taskCount; i++)
    {
        if (tasks[i].id == taskId)
        {
            t = &tasks[i];
            break;
        }
    }
    if (!t || t->status != SWARM_TASK_APPROVED)
        return 0;

    /* Proposal marked complete & agent freed */
    t->status = SWARM_TASK_APPLIED;
    if (t->assignedAgentId > 0)
    {
        for (int i = 0; i < agentCount; i++)
        {
            if (agents[i].id == t->assignedAgentId)
            {
                agents[i].tasksCompleted++;
                agents[i].status = SWARM_AGENT_IDLE;
                if (agents[i].reputationScore < 100)
                    agents[i].reputationScore++;
                break;
            }
        }
    }

    return 1;
}

int swarmGetAgentCount(void)
{
    return agentCount;
}

const SwarmAgent *swarmGetAgent(int index)
{
    if (index < 0 || index >= agentCount)
        return NULL;
    return &agents[index];
}

const SwarmAgent *swarmFindAgentById(int agentId)
{
    for (int i = 0; i < agentCount; i++)
    {
        if (agents[i].id == agentId)
            return &agents[i];
    }
    return NULL;
}

int swarmGetTaskCount(void)
{
    return taskCount;
}

const SwarmTask *swarmGetTask(int index)
{
    if (index < 0 || index >= taskCount)
        return NULL;
    return &tasks[index];
}

const SwarmTask *swarmFindTaskById(int taskId)
{
    for (int i = 0; i < taskCount; i++)
    {
        if (tasks[i].id == taskId)
            return &tasks[i];
    }
    return NULL;
}

const char *swarmRoleName(SwarmAgentRole role)
{
    switch (role)
    {
        case SWARM_ROLE_REVIEWER: return "Reviewer";
        case SWARM_ROLE_REFACTOR: return "Refactor";
        case SWARM_ROLE_SECURITY: return "Security";
        case SWARM_ROLE_TESTER:   return "Tester";
        case SWARM_ROLE_ARCHITECT:return "Architect";
        default:                  return "General";
    }
}

const char *swarmStatusName(SwarmTaskStatus status)
{
    switch (status)
    {
        case SWARM_TASK_PENDING:     return "PENDING";
        case SWARM_TASK_IN_PROGRESS: return "IN_PROGRESS";
        case SWARM_TASK_PROPOSED:    return "PROPOSED";
        case SWARM_TASK_APPROVED:    return "APPROVED";
        case SWARM_TASK_REJECTED:    return "REJECTED";
        case SWARM_TASK_APPLIED:     return "APPLIED";
        default:                     return "UNKNOWN";
    }
}
