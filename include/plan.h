/* Claw Project Planning & Roadmap Goal Engine Header (Phase 16) */
#ifndef PLAN_H
#define PLAN_H

#include <stddef.h>

#define PLAN_MAX_GOALS 64
#define PLAN_TITLE_MAX 80
#define PLAN_DESC_MAX 256
#define PLAN_MILESTONE_MAX 32
#define PLAN_ASSIGNEE_MAX 48

typedef enum
{
    PLAN_CAT_CORE = 0,
    PLAN_CAT_FEATURE,
    PLAN_CAT_BUGFIX,
    PLAN_CAT_PERF,
    PLAN_CAT_SECURITY
} PlanCategory;

typedef enum
{
    PLAN_PRIO_LOW = 0,
    PLAN_PRIO_MED,
    PLAN_PRIO_HIGH,
    PLAN_PRIO_CRITICAL
} PlanPriority;

typedef enum
{
    PLAN_STATUS_TODO = 0,
    PLAN_STATUS_IN_PROGRESS,
    PLAN_STATUS_REVIEW,
    PLAN_STATUS_DONE
} PlanStatus;

typedef struct
{
    int id;
    char key[16]; /* e.g. "GOAL-01" */
    char title[PLAN_TITLE_MAX];
    char description[PLAN_DESC_MAX];
    PlanCategory category;
    PlanPriority priority;
    PlanStatus status;
    int progress; /* 0 - 100% */
    char assignee[PLAN_ASSIGNEE_MAX];
    char milestone[PLAN_MILESTONE_MAX];
} PlanGoal;

typedef struct
{
    int active;
    int selectedIndex;
    int scrollOffset;
    int filterCategory; /* -1 for All, or PlanCategory */
    char statusMessage[128];
} PlanDashboardState;

extern PlanDashboardState planUI;

/* --- Planning Core Engine --- */
int planInit(void);
void planShutdown(void);
int planLoad(const char *path);
int planSave(const char *path);

int planAddGoal(const char *title, const char *desc, PlanCategory category, PlanPriority priority, const char *milestone);
int planCycleGoalStatus(int goalId);
int planSetGoalProgress(int goalId, int progress);
int planDeleteGoal(int goalId);

int planGetGoalCount(void);
const PlanGoal *planGetGoal(int index);
const PlanGoal *planFindGoalById(int goalId);

int planGetCompletedCount(void);
int planGetOverallProgress(void);
void planGetSummaryString(char *out, size_t outSize);

const char *planCategoryName(PlanCategory cat);
const char *planPriorityName(PlanPriority prio);
const char *planStatusName(PlanStatus status);

/* --- Interactive Plan UI Modal --- */
void planDashboardOpen(void);
void planDashboardClose(void);
int planDashboardIsActive(void);
void planDashboardHandleKey(int key, int modifiers);
void planDashboardDraw(void);

#endif /* PLAN_H */
