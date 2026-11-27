#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif

#include "project.h"
#include "workspace.h"

ProjectConfig currentProject = {0};
ProjectOutput projectOutput = {0};
ProjectDiagnosticsView projectDiagnosticsView = {0};
ProjectDashboardView projectDashboardView = {0};
static ProjectDiagnostic diagnostics[PROJECT_MAX_DIAGNOSTICS];
static size_t diagnosticCount = 0;

static char *trimWhitespace(char *text)
{
    char *end;

    while (*text == ' ' || *text == '\t')
        text++;

    end = text + strlen(text);
    while (end > text &&
           (end[-1] == ' ' || end[-1] == '\t' ||
            end[-1] == '\r' || end[-1] == '\n'))
    {
        *--end = '\0';
    }

    return text;
}

static int copyValue(char *destination, size_t destinationSize,
                     const char *value)
{
    if (destinationSize == 0 || strlen(value) >= destinationSize)
        return 0;

    snprintf(destination, destinationSize, "%s", value);
    return 1;
}

static int parseProjectFile(FILE *file, ProjectConfig *project)
{
    char line[PROJECT_COMMAND_MAX + PROJECT_TASK_NAME_MAX + 64];

    while (fgets(line, sizeof(line), file))
    {
        char *entry = trimWhitespace(line);
        char *equals;
        char *key;
        char *value;

        if (*entry == '\0' || *entry == '#')
            continue;

        equals = strchr(entry, '=');
        if (!equals)
            continue;

        *equals = '\0';
        key = trimWhitespace(entry);
        value = trimWhitespace(equals + 1);

        if (strncmp(key, "task.", 5) == 0)
        {
            const char *taskName = key + 5;
            ProjectTask *task;

            if (*taskName == '\0' || project->taskCount >= PROJECT_MAX_TASKS)
                continue;

            task = &project->tasks[project->taskCount];
            if (!copyValue(task->name, sizeof(task->name), taskName) ||
                !copyValue(task->command, sizeof(task->command), value))
            {
                continue;
            }

            project->taskCount++;
        }
        else if (strcmp(key, "name") == 0)
            copyValue(project->name, sizeof(project->name), value);
        else if (strcmp(key, "type") == 0)
            copyValue(project->type, sizeof(project->type), value);
        else if (strcmp(key, "build") == 0)
            copyValue(project->buildCommand, sizeof(project->buildCommand), value);
        else if (strcmp(key, "run") == 0)
            copyValue(project->runCommand, sizeof(project->runCommand), value);
        else if (strcmp(key, "test") == 0)
            copyValue(project->testCommand, sizeof(project->testCommand), value);
    }

    return ferror(file) ? 0 : 1;
}

static void setProjectOutput(const char *text, size_t length, int exitCode)
{
    if (length >= sizeof(projectOutput.text))
        length = sizeof(projectOutput.text) - 1;

    memcpy(projectOutput.text, text, length);
    projectOutput.text[length] = '\0';
    projectOutput.length = length;
    projectOutput.exitCode = exitCode;
}

static int parseNumber(const char **cursor, int *value)
{
    const char *start = *cursor;
    int result = 0;

    if (*start < '0' || *start > '9')
        return 0;

    while (**cursor >= '0' && **cursor <= '9')
    {
        result = result * 10 + (**cursor - '0');
        if (result > 100000000)
            return 0;
        (*cursor)++;
    }

    *value = result;
    return *cursor != start;
}

static int parseDiagnosticLine(const char *line, ProjectDiagnostic *diagnostic)
{
    const char *separator = line;
    const char *cursor;
    const char *severityStart;
    const char *messageStart;
    size_t pathLength;
    size_t messageLength;

    while ((separator = strchr(separator, ':')) != NULL)
    {
        int lineNumber;
        int columnNumber = 0;

        cursor = separator + 1;
        if (!parseNumber(&cursor, &lineNumber) || *cursor != ':')
        {
            separator++;
            continue;
        }

        cursor++;
        if (*cursor >= '0' && *cursor <= '9')
        {
            if (!parseNumber(&cursor, &columnNumber) || *cursor != ':')
            {
                separator++;
                continue;
            }
            cursor++;
        }

        severityStart = cursor;
        while (*severityStart == ' ' || *severityStart == '\t')
            severityStart++;

        if (strncmp(severityStart, "error:", 6) == 0)
            diagnostic->severity = PROJECT_DIAGNOSTIC_ERROR;
        else if (strncmp(severityStart, "fatal error:", 12) == 0)
            diagnostic->severity = PROJECT_DIAGNOSTIC_ERROR;
        else if (strncmp(severityStart, "warning:", 8) == 0)
            diagnostic->severity = PROJECT_DIAGNOSTIC_WARNING;
        else if (strncmp(severityStart, "note:", 5) == 0)
            diagnostic->severity = PROJECT_DIAGNOSTIC_NOTE;
        else
        {
            separator++;
            continue;
        }

        pathLength = (size_t)(separator - line);
        if (pathLength == 0 || pathLength >= sizeof(diagnostic->file))
            return 0;

        memcpy(diagnostic->file, line, pathLength);
        diagnostic->file[pathLength] = '\0';
        diagnostic->line = lineNumber;
        diagnostic->column = columnNumber;

        messageStart = strchr(severityStart, ':') + 1;
        while (*messageStart == ' ' || *messageStart == '\t')
            messageStart++;

        messageLength = strcspn(messageStart, "\r\n");
        if (messageLength >= sizeof(diagnostic->message))
            messageLength = sizeof(diagnostic->message) - 1;

        memcpy(diagnostic->message, messageStart, messageLength);
        diagnostic->message[messageLength] = '\0';
        return 1;
    }

    return 0;
}

void projectParseDiagnostics(void)
{
    char line[PROJECT_OUTPUT_MAX];
    const char *cursor = projectOutput.text;

    projectDiagnosticsClear();

    while (*cursor != '\0')
    {
        const char *end = strchr(cursor, '\n');
        size_t length = end ? (size_t)(end - cursor) : strlen(cursor);
        ProjectDiagnostic diagnostic;

        if (length >= sizeof(line))
            length = sizeof(line) - 1;

        memcpy(line, cursor, length);
        line[length] = '\0';

        if (diagnosticCount < PROJECT_MAX_DIAGNOSTICS &&
            parseDiagnosticLine(line, &diagnostic))
        {
            diagnostics[diagnosticCount++] = diagnostic;
        }

        if (!end)
            break;
        cursor = end + 1;
    }
}

static int escapeDoubleQuoted(const char *src, char *dst, size_t dstSize)
{
    size_t j = 0;
    if (!src || !dst || dstSize == 0)
        return 0;
    for (size_t i = 0; src[i] != '\0'; i++)
    {
        unsigned char c = (unsigned char)src[i];
#ifdef _WIN32
        if (c == '"' || c == '\r' || c == '\n')
            return 0;
        if (j + 1 >= dstSize)
            return 0;
        dst[j++] = (char)c;
#else
        if (c == '"' || c == '\\' || c == '$' || c == '`')
        {
            if (j + 2 >= dstSize)
                return 0;
            dst[j++] = '\\';
            dst[j++] = (char)c;
        }
        else
        {
            if (j + 1 >= dstSize)
                return 0;
            dst[j++] = (char)c;
        }
#endif
    }
    dst[j] = '\0';
    return 1;
}

static int runProjectCommand(const char *commandText)
{
    char command[PROJECT_COMMAND_MAX + PROJECT_PATH_MAX * 2 + 128];
    char outputPath[PROJECT_PATH_MAX + 32];
    char safeRoot[PROJECT_PATH_MAX * 2];
    char safeOutput[PROJECT_PATH_MAX * 2 + 64];
    char output[PROJECT_OUTPUT_MAX];
    FILE *outputFile;
    size_t outputLength = 0;
    int length;

    if (!currentProject.active || !commandText || commandText[0] == '\0')
        return 0;

    char clawDir[PROJECT_PATH_MAX + 16];
    snprintf(clawDir, sizeof(clawDir), "%s/.claw", currentProject.rootPath);
#ifdef _WIN32
    mkdir(clawDir);
#else
    mkdir(clawDir, 0755);
#endif

    if (snprintf(outputPath, sizeof(outputPath),
                 "%s/.claw/project-output.log",
                 currentProject.rootPath) >= (int)sizeof(outputPath))
    {
        const char message[] = "Project output path is too long\n";
        setProjectOutput(message, strlen(message), -1);
        return 0;
    }

    if (!escapeDoubleQuoted(currentProject.rootPath, safeRoot, sizeof(safeRoot)) ||
        !escapeDoubleQuoted(outputPath, safeOutput, sizeof(safeOutput)))
    {
        const char message[] = "Invalid characters in project path\n";
        setProjectOutput(message, strlen(message), -1);
        return 0;
    }

#ifdef _WIN32
    length = snprintf(command, sizeof(command),
                      "cd /d \"%s\" && (%s) > \"%s\" 2>&1",
                      safeRoot, commandText, safeOutput);
#else
    length = snprintf(command, sizeof(command),
                      "cd \"%s\" && (%s) > \"%s\" 2>&1",
                      safeRoot, commandText, safeOutput);
#endif

    if (length < 0 || (size_t)length >= sizeof(command))
    {
        const char message[] = "Project command is too long\n";
        setProjectOutput(message, strlen(message), -1);
        return 0;
    }

    remove(outputPath);
    projectOutput.active = 0;
    projectOutput.length = 0;
    projectOutput.text[0] = '\0';
    int status = system(command);
#if !defined(_WIN32) && defined(WIFEXITED)
    if (WIFEXITED(status))
        projectOutput.exitCode = WEXITSTATUS(status);
    else
        projectOutput.exitCode = status;
#else
    projectOutput.exitCode = status;
#endif
    projectDiagnosticsClear();

    outputFile = fopen(outputPath, "rb");
    if (!outputFile)
    {
        const char message[] = "Project command produced no output\n";
        setProjectOutput(message, strlen(message), projectOutput.exitCode);
        return projectOutput.exitCode == 0;
    }

    outputLength = fread(output, 1, sizeof(output) - 1, outputFile);
    output[outputLength] = '\0';
    fclose(outputFile);

    if (outputLength == 0)
    {
        const char message[] = "Project command produced no output\n";
        setProjectOutput(message, strlen(message), projectOutput.exitCode);
        return projectOutput.exitCode == 0;
    }

    setProjectOutput(output, outputLength, projectOutput.exitCode);
    projectParseDiagnostics();
    return projectOutput.exitCode == 0;
}

int projectLoad(const char *workspaceRoot)
{
    char configPath[PROJECT_PATH_MAX];
    FILE *file;
    ProjectConfig loaded = {0};

    if (!workspaceRoot || !*workspaceRoot)
        return 0;

    if (snprintf(configPath, sizeof(configPath),
                 "%s/.claw/project.conf", workspaceRoot) >=
        (int)sizeof(configPath))
    {
        return 0;
    }

    file = fopen(configPath, "r");
    if (!file)
        return 0;

    if (!parseProjectFile(file, &loaded))
    {
        fclose(file);
        return 0;
    }

    fclose(file);
    if (!copyValue(loaded.rootPath, sizeof(loaded.rootPath), workspaceRoot) ||
        !copyValue(loaded.configPath, sizeof(loaded.configPath), configPath))
    {
        return 0;
    }
    loaded.active = 1;
    currentProject = loaded;
    projectOutputClose();
    projectDiagnosticsClose();
    projectDashboardClose();
    projectOutput.length = 0;
    projectOutput.text[0] = '\0';
    projectOutput.exitCode = 0;
    projectDiagnosticsClear();
    return 1;
}

int projectBuild(void)
{
    const char *buildCommand;

    if (!currentProject.active)
        return 0;

    buildCommand = projectGetBuildCommand();
    if (!buildCommand || buildCommand[0] == '\0')
        return 0;

    return runProjectCommand(buildCommand);
}

int projectRunTask(const char *name)
{
    const char *command = NULL;

    if (!name || !*name || !currentProject.active)
        return 0;

    if (strcmp(name, "build") == 0)
        command = currentProject.buildCommand;
    else if (strcmp(name, "run") == 0)
        command = currentProject.runCommand;
    else if (strcmp(name, "test") == 0)
        command = currentProject.testCommand;
    else
    {
        for (size_t i = 0; i < currentProject.taskCount; i++)
        {
            if (strcmp(currentProject.tasks[i].name, name) == 0)
            {
                command = currentProject.tasks[i].command;
                break;
            }
        }
    }

    if (!command || command[0] == '\0')
    {
        const char message[] = "Project task is not configured\n";
        setProjectOutput(message, strlen(message), -1);
        return 0;
    }

    return runProjectCommand(command);
}

void projectOutputOpen(void)
{
    projectOutput.active = 1;
}

void projectDiagnosticsClear(void)
{
    memset(diagnostics, 0, sizeof(diagnostics));
    diagnosticCount = 0;
    projectDiagnosticsView.selected = 0;
    projectDiagnosticsView.active = 0;
}

size_t projectDiagnosticCount(void)
{
    return diagnosticCount;
}

const ProjectDiagnostic *projectGetDiagnostic(size_t index)
{
    if (index >= diagnosticCount)
        return NULL;

    return &diagnostics[index];
}

const ProjectDiagnostic *projectGetSelectedDiagnostic(void)
{
    return projectGetDiagnostic(projectDiagnosticsView.selected);
}

int projectDiagnosticsNext(void)
{
    if (diagnosticCount == 0)
        return 0;

    projectDiagnosticsView.selected =
        (projectDiagnosticsView.selected + 1) % diagnosticCount;
    return 1;
}

int projectDiagnosticsPrevious(void)
{
    if (diagnosticCount == 0)
        return 0;

    if (projectDiagnosticsView.selected == 0)
        projectDiagnosticsView.selected = diagnosticCount - 1;
    else
        projectDiagnosticsView.selected--;

    return 1;
}

void projectDiagnosticsOpen(void)
{
    projectDiagnosticsView.selected = 0;
    projectDiagnosticsView.active = diagnosticCount > 0;
}

void projectDiagnosticsClose(void)
{
    projectDiagnosticsView.active = 0;
}

int projectDiagnosticsIsActive(void)
{
    return projectDiagnosticsView.active;
}

void projectDashboardOpen(void)
{
    projectDashboardView.active = 1;
}

void projectDashboardClose(void)
{
    projectDashboardView.active = 0;
}

int projectDashboardIsActive(void)
{
    return projectDashboardView.active;
}

void projectOutputClose(void)
{
    projectOutput.active = 0;
}

int projectOutputIsActive(void)
{
    return projectOutput.active;
}

size_t projectTaskCount(void)
{
    return currentProject.active ? currentProject.taskCount : 0;
}

const ProjectTask *projectGetTask(size_t index)
{
    if (!currentProject.active || index >= currentProject.taskCount)
        return NULL;

    return &currentProject.tasks[index];
}

void projectInit(void)
{
    memset(&currentProject, 0, sizeof(currentProject));
    projectOutputClose();
    projectDiagnosticsClose();
    projectDashboardClose();
    projectDiagnosticsClear();

    if (workspaceIsActive())
        projectLoad(workspaceGetRoot());
}

const char *projectGetName(void)
{
    return currentProject.active ? currentProject.name : NULL;
}

const char *projectGetType(void)
{
    return currentProject.active ? currentProject.type : NULL;
}

const char *projectGetBuildCommand(void)
{
    return currentProject.active ? currentProject.buildCommand : NULL;
}

const char *projectGetRunCommand(void)
{
    return currentProject.active ? currentProject.runCommand : NULL;
}

const char *projectGetTestCommand(void)
{
    return currentProject.active ? currentProject.testCommand : NULL;
}

const char *projectGetRoot(void)
{
    return currentProject.active ? currentProject.rootPath : NULL;
}

const char *projectGetConfigPath(void)
{
    return currentProject.active ? currentProject.configPath : NULL;
}

int projectIsActive(void)
{
    return currentProject.active;
}
