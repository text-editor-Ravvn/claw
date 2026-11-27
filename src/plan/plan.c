/* Claw Project Planning & Roadmap Goal Management Engine (Phase 16) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#include "plan.h"

static PlanGoal goals[PLAN_MAX_GOALS];
static int goalCount = 0;
static int nextGoalId = 1;

PlanDashboardState planUI = {0, 0, 0, -1, ""};

int planInit(void)
{
    goalCount = 0;
    nextGoalId = 1;
    memset(goals, 0, sizeof(goals));
    memset(&planUI, 0, sizeof(planUI));
    planUI.filterCategory = -1;

    /* Populate default platform evolution goals */
    planAddGoal("Multi-Agent Swarm Coordinator", "Autonomous code review, refactoring, and security verification", PLAN_CAT_FEATURE, PLAN_PRIO_HIGH, "v3.5");
    planAddGoal("Real-Time Teamwork Engine", "Shared workspace presence, multi-cursor sync, and team broadcast channel", PLAN_CAT_CORE, PLAN_PRIO_CRITICAL, "v3.5");
    planAddGoal("Project Planning & Goal Tracker", "Interactive goal management, sprint progress, and velocity metrics", PLAN_CAT_FEATURE, PLAN_PRIO_HIGH, "v3.5");
    planAddGoal("Turbo Boost Performance Engine", "Differential dirty-row caching, ANSI sequence compaction, and scratch arena", PLAN_CAT_PERF, PLAN_PRIO_CRITICAL, "v4.0");
    planAddGoal("ClawOS Convergence Bootstrap", "Operating system convergence, native diagnostics, and standalone shell", PLAN_CAT_CORE, PLAN_PRIO_CRITICAL, "v4.0");
    planAddGoal("Exhaustive Unit & Integration Coverage", "20 automated test suites with zero warnings under -Wall -Wextra -std=c11", PLAN_CAT_BUGFIX, PLAN_PRIO_CRITICAL, "v4.0");

    /* Mark initial progression */
    if (goalCount >= 3)
    {
        goals[0].status = PLAN_STATUS_DONE;
        goals[0].progress = 100;
        goals[1].status = PLAN_STATUS_DONE;
        goals[1].progress = 100;
        goals[2].status = PLAN_STATUS_DONE;
        goals[2].progress = 100;
    }

    return 1;
}

void planShutdown(void)
{
    goalCount = 0;
}

int planLoad(const char *path)
{
    if (!path)
        return 0;

    FILE *fp = fopen(path, "r");
    if (!fp)
        return 0;

    PlanGoal loadedGoals[PLAN_MAX_GOALS];
    int loaded = 0;

    char line[512];
    while (fgets(line, sizeof(line), fp))
    {
        /* Trim trailing newline and carriage return */
        char *nl = strchr(line, '\r');
        if (nl) *nl = '\0';
        nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        if (line[0] == '#' || line[0] == '\0')
            continue;

        if (loaded >= PLAN_MAX_GOALS)
            break;

        char key[16] = "";
        char title[PLAN_TITLE_MAX] = "";
        char milestone[PLAN_MILESTONE_MAX] = "v4.0";
        char assignee[PLAN_ASSIGNEE_MAX] = "Swarm";
        char description[PLAN_DESC_MAX] = "";
        char statusStr[32] = "TODO";
        int cat = 0, prio = 0, progress = 0;

        char *fields[9] = {0};
        int fCount = 0;
        char *cursor = line;
        fields[fCount++] = cursor;
        while (*cursor && fCount < 9)
        {
            if (*cursor == '|')
            {
                *cursor = '\0';
                fields[fCount++] = cursor + 1;
            }
            cursor++;
        }

        if (fCount < 2 || fields[0][0] == '\0')
            continue;

        snprintf(key, sizeof(key), "%s", fields[0]);
        snprintf(title, sizeof(title), "%s", fields[1]);
        if (fCount > 2 && fields[2][0] != '\0') cat = atoi(fields[2]);
        if (fCount > 3 && fields[3][0] != '\0') prio = atoi(fields[3]);
        if (fCount > 4 && fields[4][0] != '\0') snprintf(statusStr, sizeof(statusStr), "%s", fields[4]);
        if (fCount > 5 && fields[5][0] != '\0') progress = atoi(fields[5]);
        if (fCount > 6 && fields[6][0] != '\0') snprintf(milestone, sizeof(milestone), "%s", fields[6]);
        if (fCount > 7 && fields[7][0] != '\0') snprintf(assignee, sizeof(assignee), "%s", fields[7]);
        if (fCount > 8 && fields[8][0] != '\0') snprintf(description, sizeof(description), "%s", fields[8]);

        PlanGoal *g = &loadedGoals[loaded++];
        memset(g, 0, sizeof(*g));
        g->id = nextGoalId++;
        snprintf(g->key, sizeof(g->key), "%s", key);
        snprintf(g->title, sizeof(g->title), "%s", title);
        snprintf(g->milestone, sizeof(g->milestone), "%s", milestone);
        snprintf(g->assignee, sizeof(g->assignee), "%s", assignee);
        snprintf(g->description, sizeof(g->description), "%s", description);
        g->category = (PlanCategory)cat;
        g->priority = (PlanPriority)prio;
        g->progress = progress < 0 ? 0 : (progress > 100 ? 100 : progress);

        if (strcmp(statusStr, "DONE") == 0)
            g->status = PLAN_STATUS_DONE;
        else if (strcmp(statusStr, "IN_PROGRESS") == 0)
            g->status = PLAN_STATUS_IN_PROGRESS;
        else if (strcmp(statusStr, "REVIEW") == 0)
            g->status = PLAN_STATUS_REVIEW;
        else
            g->status = PLAN_STATUS_TODO;
    }
    fclose(fp);

    if (loaded > 0)
    {
        memcpy(goals, loadedGoals, sizeof(PlanGoal) * loaded);
        goalCount = loaded;
    }
    return loaded;
}

int planSave(const char *path)
{
    if (!path)
        return 0;

#ifdef _WIN32
    CreateDirectoryA(".claw", NULL);
#else
    mkdir(".claw", 0755);
#endif

    FILE *fp = fopen(path, "w");
    if (!fp)
        return 0;

    fprintf(fp, "# Claw Project Plan & Goals Registry\n");
    for (int i = 0; i < goalCount; i++)
    {
        fprintf(fp, "%s|%s|%d|%d|%s|%d|%s|%s|%s\n",
                goals[i].key,
                goals[i].title,
                (int)goals[i].category,
                (int)goals[i].priority,
                planStatusName(goals[i].status),
                goals[i].progress,
                goals[i].milestone[0] ? goals[i].milestone : "v4.0",
                goals[i].assignee[0] ? goals[i].assignee : "Swarm",
                goals[i].description[0] ? goals[i].description : "");
    }
    fclose(fp);
    return 1;
}

int planAddGoal(const char *title, const char *desc, PlanCategory category, PlanPriority priority, const char *milestone)
{
    if (!title || title[0] == '\0' || goalCount >= PLAN_MAX_GOALS)
        return -1;

    int id = nextGoalId++;
    PlanGoal *g = &goals[goalCount++];
    g->id = id;
    snprintf(g->key, sizeof(g->key), "GOAL-%02d", id);
    snprintf(g->title, sizeof(g->title), "%s", title);
    if (desc)
        snprintf(g->description, sizeof(g->description), "%s", desc);
    else
        g->description[0] = '\0';

    g->category = category;
    g->priority = priority;
    g->status = PLAN_STATUS_TODO;
    g->progress = 0;
    snprintf(g->assignee, sizeof(g->assignee), "Swarm");
    if (milestone)
        snprintf(g->milestone, sizeof(g->milestone), "%s", milestone);
    else
        snprintf(g->milestone, sizeof(g->milestone), "v4.0");

    return id;
}

int planCycleGoalStatus(int goalId)
{
    PlanGoal *g = NULL;
    for (int i = 0; i < goalCount; i++)
    {
        if (goals[i].id == goalId)
        {
            g = &goals[i];
            break;
        }
    }
    if (!g)
        return 0;

    switch (g->status)
    {
        case PLAN_STATUS_TODO:
            g->status = PLAN_STATUS_IN_PROGRESS;
            if (g->progress == 0) g->progress = 40;
            break;
        case PLAN_STATUS_IN_PROGRESS:
            g->status = PLAN_STATUS_REVIEW;
            if (g->progress < 80) g->progress = 80;
            break;
        case PLAN_STATUS_REVIEW:
            g->status = PLAN_STATUS_DONE;
            g->progress = 100;
            break;
        case PLAN_STATUS_DONE:
            g->status = PLAN_STATUS_TODO;
            g->progress = 0;
            break;
    }
    return 1;
}

int planSetGoalProgress(int goalId, int progress)
{
    for (int i = 0; i < goalCount; i++)
    {
        if (goals[i].id == goalId)
        {
            if (progress < 0) progress = 0;
            if (progress > 100) progress = 100;
            goals[i].progress = progress;
            if (progress == 100)
                goals[i].status = PLAN_STATUS_DONE;
            else if (progress > 0 && goals[i].status == PLAN_STATUS_TODO)
                goals[i].status = PLAN_STATUS_IN_PROGRESS;
            return 1;
        }
    }
    return 0;
}

int planDeleteGoal(int goalId)
{
    int found = -1;
    for (int i = 0; i < goalCount; i++)
    {
        if (goals[i].id == goalId)
        {
            found = i;
            break;
        }
    }
    if (found < 0)
        return 0;

    for (int i = found; i < goalCount - 1; i++)
        goals[i] = goals[i + 1];

    goalCount--;
    return 1;
}

int planGetGoalCount(void)
{
    return goalCount;
}

const PlanGoal *planGetGoal(int index)
{
    if (index < 0 || index >= goalCount)
        return NULL;
    return &goals[index];
}

const PlanGoal *planFindGoalById(int goalId)
{
    for (int i = 0; i < goalCount; i++)
    {
        if (goals[i].id == goalId)
            return &goals[i];
    }
    return NULL;
}

int planGetCompletedCount(void)
{
    int done = 0;
    for (int i = 0; i < goalCount; i++)
    {
        if (goals[i].status == PLAN_STATUS_DONE)
            done++;
    }
    return done;
}

int planGetOverallProgress(void)
{
    if (goalCount == 0)
        return 0;
    int total = 0;
    for (int i = 0; i < goalCount; i++)
        total += goals[i].progress;

    return total / goalCount;
}

void planGetSummaryString(char *out, size_t outSize)
{
    if (!out || outSize == 0)
        return;

    int pct = planGetOverallProgress();
    int done = planGetCompletedCount();
    snprintf(out, outSize, "Goals: %d%% (%d/%d)", pct, done, goalCount);
}

const char *planCategoryName(PlanCategory cat)
{
    switch (cat)
    {
        case PLAN_CAT_CORE:     return "Core";
        case PLAN_CAT_FEATURE:  return "Feature";
        case PLAN_CAT_BUGFIX:   return "Bugfix";
        case PLAN_CAT_PERF:     return "Perf";
        case PLAN_CAT_SECURITY: return "Security";
        default:                return "General";
    }
}

const char *planPriorityName(PlanPriority prio)
{
    switch (prio)
    {
        case PLAN_PRIO_LOW:      return "LOW";
        case PLAN_PRIO_MED:      return "MED";
        case PLAN_PRIO_HIGH:     return "HIGH";
        case PLAN_PRIO_CRITICAL: return "CRIT";
        default:                 return "NORM";
    }
}

const char *planStatusName(PlanStatus status)
{
    switch (status)
    {
        case PLAN_STATUS_TODO:        return "TODO";
        case PLAN_STATUS_IN_PROGRESS: return "IN_PROGRESS";
        case PLAN_STATUS_REVIEW:      return "REVIEW";
        case PLAN_STATUS_DONE:        return "DONE";
        default:                      return "UNKNOWN";
    }
}
