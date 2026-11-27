#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>

#include "keymap.h"
#include "input.h"
#include "utils.h"

/* Parse leading modifier prefixes ("Ctrl+", "Alt+", "Shift+", case-insensitive)
   and return a pointer to the remaining key token. */
static const char *stripModifiers(const char *str, int *outMods)
{
    int mods = 0;
    const char *p = str ? str : "";

    while (*p)
    {
        while (*p == ' ' || *p == '\t')
            p++;

        const char *plus = strchr(p, '+');
        if (!plus || plus == p)
            break;

        size_t tokLen = (size_t)(plus - p);
        while (tokLen > 0 && (p[tokLen - 1] == ' ' || p[tokLen - 1] == '\t'))
            tokLen--;

        if (tokLen == 4 && strncasecmp(p, "ctrl", 4) == 0)
            mods |= MOD_CTRL;
        else if (tokLen == 3 && strncasecmp(p, "alt", 3) == 0)
            mods |= MOD_ALT;
        else if (tokLen == 5 && strncasecmp(p, "shift", 5) == 0)
            mods |= MOD_SHIFT;
        else
            break;

        p = plus + 1;
    }

    while (*p == ' ' || *p == '\t')
        p++;

    if (outMods)
        *outMods = mods;
    return p;
}

int keymapParseKey(const char *str)
{
    if (!str)
        return -1;

    const char *keyPart = stripModifiers(str, NULL);
    char keyBuf[64];
    size_t len = strlen(keyPart);
    while (len > 0 && (keyPart[len - 1] == ' ' || keyPart[len - 1] == '\t'))
        len--;
    if (len == 0 || len >= sizeof(keyBuf))
        return -1;

    memcpy(keyBuf, keyPart, len);
    keyBuf[len] = '\0';
    str = keyBuf;

    if (len == 1 && isalpha((unsigned char)str[0]))
        return tolower((unsigned char)str[0]);

    if (len == 1 && (unsigned char)str[0] >= 32 && (unsigned char)str[0] <= 126)
        return (unsigned char)str[0];

    if (strcasecmp(str, "Up") == 0)       return ARROW_UP;
    if (strcasecmp(str, "Down") == 0)     return ARROW_DOWN;
    if (strcasecmp(str, "Left") == 0)     return ARROW_LEFT;
    if (strcasecmp(str, "Right") == 0)    return ARROW_RIGHT;
    if (strcasecmp(str, "Home") == 0)     return HOME_KEY;
    if (strcasecmp(str, "End") == 0)      return END_KEY;
    if (strcasecmp(str, "Tab") == 0)      return '\t';
    if (strcasecmp(str, "BackTab") == 0)  return BACKTAB;
    if (strcasecmp(str, "Space") == 0)    return ' ';
    if (strcasecmp(str, "Enter") == 0 || strcasecmp(str, "Return") == 0)
        return '\r';
    if (strcasecmp(str, "Esc") == 0 || strcasecmp(str, "Escape") == 0)
        return 27;
    if (strcasecmp(str, "Backspace") == 0)
        return 127;
    if (strcasecmp(str, "Delete") == 0 || strcasecmp(str, "Del") == 0)
        return DELETE_KEY;
    if (strcasecmp(str, "PageUp") == 0 || strcasecmp(str, "PgUp") == 0)
        return PAGE_UP;
    if (strcasecmp(str, "PageDown") == 0 || strcasecmp(str, "PgDn") == 0)
        return PAGE_DOWN;
    if (strcasecmp(str, "Insert") == 0 || strcasecmp(str, "Ins") == 0)
        return INSERT_KEY;

    if (strcasecmp(str, "F1") == 0)  return KEY_F1;
    if (strcasecmp(str, "F2") == 0)  return KEY_F2;
    if (strcasecmp(str, "F3") == 0)  return KEY_F3;
    if (strcasecmp(str, "F4") == 0)  return KEY_F4;
    if (strcasecmp(str, "F5") == 0)  return KEY_F5;
    if (strcasecmp(str, "F6") == 0)  return KEY_F6;
    if (strcasecmp(str, "F7") == 0)  return KEY_F7;
    if (strcasecmp(str, "F8") == 0)  return KEY_F8;
    if (strcasecmp(str, "F9") == 0)  return KEY_F9;
    if (strcasecmp(str, "F10") == 0) return KEY_F10;
    if (strcasecmp(str, "F11") == 0) return KEY_F11;
    if (strcasecmp(str, "F12") == 0) return KEY_F12;

    return -1;
}

typedef struct
{
    const char *name;
    int action;
} ActionEntry;

static const ActionEntry actionTable[] = {
    { "save",                       CMD_SAVE },
    { "git_add",                    CMD_GIT_ADD },
    { "git_restore",                CMD_GIT_RESTORE },
    { "git_unstage",                CMD_GIT_UNSTAGE },
    { "git_blame",                  CMD_GIT_BLAME },
    { "plugin_list",                CMD_PLUGIN_LIST },
    { "plugin_reload",              CMD_PLUGIN_RELOAD },
    { "plugin_info",                CMD_PLUGIN_INFO },
    { "plugin_hello",               CMD_PLUGIN_HELLO },
    { "plugin_stats",               CMD_PLUGIN_STATS },
    { "plugin_format",              CMD_PLUGIN_FORMAT },
    { "plugin_stats_view",          CMD_PLUGIN_STATS_VIEW },
    { "plugin_help",                CMD_PLUGIN_HELP },
    { "plugin_clear_logs",          CMD_PLUGIN_CLEAR_LOGS },
    { "plugin_log",                 CMD_PLUGIN_LOG },
    { "plugin_manager",             CMD_PLUGIN_MANAGER },
    { "plugin_toggle",              CMD_PLUGIN_TOGGLE },
    { "plugin_health",              CMD_PLUGIN_HEALTH },
    { "quit",                       CMD_QUIT },
    { "search",                     CMD_SEARCH },
    { "replace",                    CMD_REPLACE },
    { "replace_all",                CMD_REPLACE_ALL },
    { "undo",                       CMD_UNDO },
    { "redo",                       CMD_REDO },
    { "next_match",                 CMD_NEXT_MATCH },
    { "prev_match",                 CMD_PREV_MATCH },
    { "duplicate_line",             CMD_DUPLICATE_LINE },
    { "move_line_up",               CMD_MOVE_LINE_UP },
    { "move_line_down",             CMD_MOVE_LINE_DOWN },
    { "comment_line",               CMD_COMMENT_LINE },
    { "join_lines",                 CMD_JOIN_LINES },
    { "unindent",                   CMD_UNINDENT },
    { "goto_bracket",               CMD_GOTO_BRACKET },
    { "word_left",                  CMD_WORD_LEFT },
    { "word_right",                 CMD_WORD_RIGHT },
    { "home",                       CMD_HOME },
    { "end",                        CMD_END },
    { "goto_line",                  CMD_GOTO_LINE },
    { "bookmark_toggle",            CMD_BOOKMARK_TOGGLE },
    { "bookmark_next",              CMD_BOOKMARK_NEXT },
    { "bookmark_prev",              CMD_BOOKMARK_PREV },
    { "bookmark_clear",             CMD_BOOKMARK_CLEAR },
    { "quick_switch",               CMD_QUICK_SWITCH },
    { "file_explorer",              CMD_FILE_EXPLORER },
    { "workspace_open",             CMD_WORKSPACE_OPEN },
    { "session_save",               CMD_SESSION_SAVE },
    { "session_restore",            CMD_SESSION_RESTORE },
    { "theme_next",                 CMD_THEME_NEXT },
    { "statusbar_settings",         CMD_STATUSBAR_SETTINGS },
    { "layout_settings",            CMD_LAYOUT_SETTINGS },
    { "theme_maker",                CMD_THEME_MAKER },
    { "theme_manager",              CMD_THEME_MANAGER },
    { "project_build",              CMD_PROJECT_BUILD },
    { "project_test",               CMD_PROJECT_TEST },
    { "project_output",             CMD_PROJECT_OUTPUT },
    { "project_diagnostics",        CMD_PROJECT_DIAGNOSTICS },
    { "project_diagnostics_next",   CMD_PROJECT_DIAGNOSTICS_NEXT },
    { "project_diagnostics_previous", CMD_PROJECT_DIAGNOSTICS_PREVIOUS },
    { "project_dashboard",          CMD_PROJECT_DASHBOARD },

    /* Phase 8 IDE Foundation Actions */
    { "buffer_close",               CMD_BUFFER_CLOSE },
    { "buffer_next",                CMD_BUFFER_NEXT },
    { "buffer_prev",                CMD_BUFFER_PREV },
    { "split_vertical",             CMD_SPLIT_VERTICAL },
    { "split_horizontal",           CMD_SPLIT_HORIZONTAL },
    { "pane_switch",                CMD_PANE_SWITCH },
    { "terminal_toggle",            CMD_TERMINAL_TOGGLE },
    { "symbol_search",              CMD_SYMBOL_SEARCH },
    { "buffer_1",                   CMD_BUFFER_1 },
    { "buffer_2",                   CMD_BUFFER_2 },
    { "buffer_3",                   CMD_BUFFER_3 },
    { "buffer_4",                   CMD_BUFFER_4 },
    { "buffer_5",                   CMD_BUFFER_5 },
    { "buffer_6",                   CMD_BUFFER_6 },
    { "buffer_7",                   CMD_BUFFER_7 },
    { "buffer_8",                   CMD_BUFFER_8 },
    { "buffer_9",                   CMD_BUFFER_9 },

    /* Phase 9 Source Control Actions */
    { "git_dashboard",              CMD_GIT_DASHBOARD },
    { "git_diff",                   CMD_GIT_DIFF },
    { "git_log",                    CMD_GIT_LOG },
    { "git_commit",                 CMD_GIT_COMMIT },
    { "git_branch",                 CMD_GIT_BRANCH },
    { "git_stash",                  CMD_GIT_STASH },

    /* Phase 11 Intelligent IDE Services Actions */
    { "lsp_completion",             CMD_LSP_COMPLETION },
    { "lsp_definition",             CMD_LSP_DEFINITION },
    { "lsp_hover",                  CMD_LSP_HOVER },
    { "lsp_references",             CMD_LSP_REFERENCES },
    { "lsp_code_action",            CMD_LSP_CODE_ACTION },
    { "lsp_diagnostics",            CMD_LSP_DIAGNOSTICS },

    /* Phase 12 Advanced Platform Services Actions */
    { "dap_start",                  CMD_DAP_START_CONTINUE },
    { "dap_continue",               CMD_DAP_START_CONTINUE },
    { "dap_stop",                   CMD_DAP_STOP },
    { "dap_pause",                  CMD_DAP_PAUSE },
    { "dap_breakpoint_toggle",      CMD_DAP_BREAKPOINT_TOGGLE },
    { "dap_toggle_breakpoint",      CMD_DAP_BREAKPOINT_TOGGLE },
    { "dap_step_over",              CMD_DAP_STEP_OVER },
    { "dap_step_into",              CMD_DAP_STEP_INTO },
    { "dap_step_out",               CMD_DAP_STEP_OUT },
    { "dap_dashboard",              CMD_DAP_DASHBOARD },
    { "remote_open",                CMD_REMOTE_OPEN },
    { "project_new",                CMD_PROJECT_NEW },
    { "template_new",               CMD_PROJECT_NEW },

    /* Phase 13 Claw Ecosystem Actions */
    { "marketplace",                CMD_MARKETPLACE },
    { "marketplace_open",           CMD_MARKETPLACE },
    { "package_manager",            CMD_PACKAGE_MANAGER },
    { "marketplace_update",         CMD_PACKAGE_MANAGER },

    /* Phase 14 Swarm Actions */
    { "swarm_dashboard",            CMD_SWARM_DASHBOARD },
    { "swarm_dispatch",             CMD_SWARM_TASK_DISPATCH },

    /* Phase 15 Teamwork Actions */
    { "teamwork_chat",              CMD_TEAMWORK_CHAT },
    { "teamwork_peers",             CMD_TEAMWORK_PEERS },
    { "teamwork_toggle",            CMD_TEAMWORK_TOGGLE },

    /* Phase 16 Plan & Goals Actions */
    { "plan_dashboard",             CMD_PLAN_DASHBOARD },
    { "goal_toggle",                CMD_GOAL_TOGGLE },

    /* Phase 17 Turbo Boost Actions */
    { "boost_toggle",               CMD_BOOST_TOGGLE },
    { "boost_dashboard",            CMD_BOOST_DASHBOARD },

    /* Phase 18 ClawOS Actions */
    { "os_info",                    CMD_OS_SYSTEM_INFO },
    { "os_diagnostics",             CMD_OS_SYSTEM_INFO },

    /* Clipboard & Document Navigation Actions */
    { "copy",                       CMD_COPY },
    { "cut",                        CMD_CUT },
    { "paste",                      CMD_PASTE },
    { "page_up",                    CMD_PAGE_UP },
    { "page_down",                  CMD_PAGE_DOWN },
    { "file_start",                 CMD_FILE_START },
    { "file_end",                   CMD_FILE_END },
};

/* Map a human-readable action name to its enum value. */
static int parseActionName(const char *name)
{
    size_t count = sizeof(actionTable) / sizeof(actionTable[0]);
    for (size_t i = 0; i < count; i++)
    {
        if (strcmp(name, actionTable[i].name) == 0)
            return actionTable[i].action;
    }
    return CMD_NONE;
}

int keymapParseFile(
    const char *path,
    void (*setter)(
        int action,
        int key,
        int modifiers
    )
)
{
    FILE *fp = fopen(path, "r");

    if (!fp)
        return 0;

    char line[256];

    while (fgets(line, sizeof(line), fp))
    {
        line[strcspn(line, "\r\n")] = '\0';

        char *trimmed = trimWhitespace(line);

        if (*trimmed == '\0' || *trimmed == '#')
            continue;

        char *equals = strchr(trimmed, '=');
        if (!equals)
            continue;

        *equals = '\0';

        char *actionStr = trimWhitespace(trimmed);
        char *keyStr = trimWhitespace(equals + 1);

        int action = parseActionName(actionStr);
        if (action == CMD_NONE)
            continue;

        int modifiers = 0;
        stripModifiers(keyStr, &modifiers);

        int key = keymapParseKey(keyStr);
        if (key < 0)
            continue;

        setter(action, key, modifiers);
    }

    fclose(fp);

    return 1;
}
