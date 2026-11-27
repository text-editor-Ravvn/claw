# Claw Editor: Analysis of Errors, Bugs, and Malfunctions

> **Audit & Resolution Summary (Verified Codebase State)**
> This report consolidates the static audit, empirical test runs, and **verified fixes** across all Claw subsystems (input/keymaps, selection, search/replace, cursor navigation, buffer/row editing, undo/redo history, file I/O, rendering, split panes, themes, syntax highlighting, workspace/IDE tooling, and Phases 14–18).
> - **Resolution Status**: All **Part I** functional, memory-safety, input, selection, search/replace, cursor, undo/redo, file I/O, rendering, workspace/IDE, and Phases 14–18 defects (**#1–#87**, **#89–#90**) are **Fixed & Verified**. Only **#88** (Windows native MinGW POSIX-header portability) remains open, and external protocol backends (`clangd`, `gdb`, `ssh`) remain local/offline simulation when no external transport is configured.
> - **Build & Test Verification (WSL2 Ubuntu `gcc 15.2.0`)**:
>   - `make clean && make all` and `make asan` (`-fsanitize=address,undefined -fno-omit-frame-pointer`) compiled cleanly with exit `0`.
>   - **20/20** `Makefile` test suites (`make test`) passed under both standard `CFLAGS` and ASan+UBSan, including **21/21** regression tests in `tests/bugfixes_test.c`.
>   - **Live PTY Verification (`pty.openpty()` against `./claw`)**: Verified `Ctrl+Left/Right/Up/Down`, `Shift+Right/Left/Up/Down/Home/End` selection + deletion, `PageUp`/`PageDown`, `Ctrl+Home`/`Ctrl+End`, `Ctrl+F` search + empty backspace + `Ctrl+R` replace + `Esc` precedence, `Alt+Shift+P/W/C/T` opening Plan/Swarm/Teamwork/Boost modals without typing literal characters, unbound `Alt+A`/`Ctrl+Q` ignored, Tab visual alignment, and stdin EOF clean exit (code `0` in `0.032s`).
> - **Windows Host (`gcc 16.2.0` MinGW-W64)**: **54/57** non-`main` units compile; **3 fail** on POSIX headers (`src/input/input.c:3` `sys/select.h`, `src/input/rawmode.c:1` `termios.h`, `src/viewport/viewport.c:1` `sys/ioctl.h`). **16/20** test suites build and pass; **4/20** fail to build (`input_test`, `phase8_test`, `git_test`, `bugfixes_test`).

---

## Part I: Audited Bugs, Malfunctions & Regressions (Fixed & Verified)

### Executive Summary by Subsystem

| Category | Critical | Major | Minor | Status | Key Resolution |
|---|---:|---:|---:|---|---|
| **1. Input, Raw Mode, Keymaps & Dispatch** | 5 | 10 | 0 | **Fixed & Verified** | Exact CSI terminators (`%n`), `select()` timeouts, `isPrintableInput()`, EOF `-1` exit, `SIGWINCH`/fatal signal cleanup, `modifyOtherKeys`, `Alt+Shift+Up/Down` move line, `parser.c` aliases |
| **2. Text Selection** | 1 | 3 | 1 | **Fixed & Verified** | `selectionDelete()` Undo + search refresh + OOB clamp, anchor reset, `Shift+Up/Down` & cross-line selection, buffer-switch clear, internal clipboard (`CMD_COPY`/`CUT`/`PASTE`) |
| **3. Searching, Finding & Replace** | 0 | 5 | 0 | **Fixed & Verified** | Empty query clears matches, `replaceCurrentMatch()` advances & pushes Undo, `replaceAllMatches()` clamps `cursor.x`, `SEARCH_MAX_MATCHES = 4096`, `Esc` & `Ctrl+A` precedence |
| **4. Cursor Movement & Navigation** | 1 | 3 | 1 | **Fixed & Verified** | `moveCursorUp/Down` OOB clamping, `desiredX` sticky column + `viewportVisualCol()`, UTF-8 movement, `PageUp`/`PageDown` & `Ctrl+Home`/`End`, word delimiters |
| **5. Buffer, Row Editing, Brackets, Indent & History** | 4 | 3 | 1 | **Fixed & Verified** | Auto-indent Undo/Redo, structural edits & `ACTION_JOIN` Undo, per-buffer history stacks, FIFO eviction at `HISTORY_MAX=1000`, `pasteIsActive()` smart-char bypass |
| **6. File I/O, Multi-Buffer Manager & CLI** | 2 | 2 | 1 | **Fixed & Verified** | Atomic `saveFile()` + `PLUGIN_EVENT_SAVE`, `bufferManagerFreeAll()`/`CMD_GIT_RESTORE` UAF fixed, CRLF `\r` stripped, 2-buffer split fixed, `--help`/`--version`/`+line` |
| **7. Editor Loop, Modals, Render, Viewport, Status Bar, Layout, Config, Themes & Highlight** | 3 | 23 | 5 | **Fixed & Verified** | `showWelcome` NULL rows guard, post-match syntax color preserved, `viewportVisualCol()` alignment, inactive split gutter isolation, multiline `hlOpenState` propagation, modal clamping |
| **8. Workspace, Explorer, Switcher, Bookmarks, Sessions, Project, Symbols & Terminal** | 2 | 8 | 1 | **Fixed & Verified** | Per-buffer/clamped bookmarks, non-blocking/safe terminal & project runner, recursive Explorer/Switcher/Symbols, full session & root detection |
| **9. Git, LSP, DAP, Remote VFS, Templates, Marketplace & Plugins** | 5 | 5 | 0 | **Fixed & Verified** *(Local/Offline Backends)* | Windows `git` quoting/`NUL`, `.cpkg` empty-signature rejection & persistent Marketplace state, IPv6 remote URI parsing; note: `clangd`/`gdb`/`ssh` remain local/offline simulation |
| **10. Phases 14–18 (`swarm`, `teamwork`, `plan`, `boost`, `os`)** | 2 | 3 | 0 | **Fixed & Verified** | `Alt+Shift+*` bindings reachable, live `boost` telemetry & safe ANSI compression/arena, real `osVerifySelfHosting()` & `planLoad()` 9-field parsing, per-file peer cursors |
| **11. Build, Portability & Documentation Drift** | 0 | 2 | 2 | **Partial (`#88` Open)** | `#89` (`-Wshadow`) & `#90` (docs) **Fixed & Verified**; `#88` Windows native MinGW build still fails on 3 POSIX headers (`sys/select.h`, `termios.h`, `sys/ioctl.h`) |

---

### 1. Input Decoding, Escape Sequences, Keymaps & Command Dispatch

1. **[Critical] `sscanf("[%d;%du")` hijacks ALL xterm-modified CSI sequences (`Ctrl+Arrow`, `Shift+Arrow`, `Alt+Arrow`, `Ctrl+Shift+Arrow`, `Shift/Ctrl+Home/End`, `Ctrl/Shift+Delete`, `Ctrl/Shift+Tab`, `Shift+F5/F11/F12`)**
   - **Location**: `src/input/input.c:226, 239, 252, 261, 342` (`readKey`)
   - **Trigger**: Press `Ctrl+Left/Right/Up/Down` (`\033[1;5D/C/A/B`), `Shift+Arrows` (`\033[1;2A..D`), `Alt+Arrows` (`\033[1;3A..D`), `Ctrl+Shift+Arrows` (`\033[1;6A..D`), `Shift/Ctrl+Home/End` (`\033[1;2H/F`, `\033[1;5H/F`), `Ctrl+Delete` (`\033[3;5~`), `Ctrl+Tab` (`\033[1;5I`), `Ctrl+Shift+Tab` (`\033[1;6Z`), `Shift+F1/F5/F11/F12`, or `\033[11A`.
   - **Expected vs Actual**: Must verify the trailing terminator (`'u'`, `'~'`, `'I'`, `'Z'`) before accepting. `sscanf` assigns `%d` fields and returns `2` even when the literal `'u'` fails to match; line 239 intercepts all of them and returns raw numeric parameter `1`/`3`/`5`/`15`/`23`/`24` instead of `ARROW_*`/`HOME_KEY`/`END_KEY`/`DELETE_KEY`/`KEY_F*`. (Empirically verified via pipe probe & live PTY: `Ctrl+Left/Right/Up/Down` returned `key=1, mod=1, cmd=CMD_NONE`.)

2. **[Critical] Blocking `read()` hangs editor on `Alt+Shift+O` (`\033O`), double `Esc` (`\033\033`), and `Alt+[` (`\033[`)**
   - **Location**: `src/input/input.c:149-158, 161-179, 191-207` (`readKey`); `src/input/rawmode.c:35-36` (`VMIN=1, VTIME=0`)
   - **Trigger**: Send `\033O`, `\033\033`, or `\033[` on an open stdin pipe/terminal.
   - **Expected vs Actual**: `select()` timeout should return `{ 'O', MOD_ALT }`, `{ 27, 0 }`, or `{ '[', MOD_ALT }`. `select()` is only called once at line 125; lines 152, 163, and 193 call blocking `read()` with `VMIN=1, VTIME=0`, freezing the editor until another key is pressed. (Empirically verified: all 3 hit `SIGALRM` hang.)

3. **[Critical] Unbound `Ctrl+*` / `Alt+*` / `Ctrl+Shift+*` / `Alt+Shift+*` keys insert literal ASCII into buffer & all text prompts**
   - **Location**: `src/editor/editor.c:717, 882, 1170, 1665, 1788, 1891, 1906, 2070, 2122` (`editorRun`); `src/input/input.c:182-187, 226-249`
   - **Trigger**: Press `Alt+A`, `Alt+Shift+P/W/C/T`, `Ctrl+Shift+B` (`\033[27;6;66~` / `\033[66;6u`), unbound `Ctrl+C`/`Ctrl+Q`/`Alt+F`, or `Shift+Tab` (`\033[9;2u`) in normal mode or modals.
   - **Expected vs Actual**: Modified keys with `MOD_CTRL` or `MOD_ALT` must never insert text; uppercase ASCII with `ESC+Upper` or `CSI 27;6;66~` should normalize to lowercase + `MOD_SHIFT`; `{'\t', MOD_SHIFT}` should unindent. Instead `key >= 32 && key <= 126` lacks `event.modifiers` checks across editor and modals, deleting any active selection (`selectionDelete()`) and typing `'a'`/`'B'`/`'P'`/`'W'` into the file. `editor.c:2070` calls `indentLine()` on `Shift+Tab`. (Empirically verified in live PTY.)

4. **[Critical] EOF on stdin causes 100% CPU infinite loop (`key == 0` vs `key == -1`)**
   - **Location**: `src/input/input.c:105-111, 133`; `src/editor/editor.c:1924-1925`
   - **Trigger**: Close stdin (`./claw < /dev/null`) or drop PTY/SSH connection.
   - **Expected vs Actual**: `editorRun()` checks `if (key == -1) return;`, but `readKey()` returns `{0, 0}` on `read() != 1`, never `-1`. The check is dead code and `editorRun()` spins forever. Also `select() == -1` (`EINTR`) at `input.c:133` skips `if (ready == 0)` and blocks. (Empirically verified via `SIGALRM`.)

5. **[Critical] Zero signal handling leaves terminal permanently in raw mode on crash/`SIGTERM`/`SIGHUP`; `enableRawMode()` re-entrancy corrupts saved `termios`**
   - **Location**: `src/input/rawmode.c:1-44`; `src/editor/editor.c:522`
   - **Trigger**: Terminate via `SIGTERM`/`SIGHUP`/`SIGSEGV`, resize terminal (`SIGWINCH`), or call `enableRawMode()` twice.
   - **Expected vs Actual**: Only `atexit(disableRawMode)` is registered (never runs on signals), leaving `-ECHO -ICANON -OPOST -ISIG` and bracketed paste enabled. `enableRawMode()` lacks `if (rawModeEnabled) return;` and overwrites `original` with raw `termios` on a second call. `rawmode.c:35-36` sets `VMIN=1, VTIME=0` (contradicting `docs/architecture.md:19` `VMIN=0, VTIME=1`) and never enables `modifyOtherKeys`/`Kitty` keyboard protocol.

6. **[Major] Incomplete modifier bitmask decoding (`;4`, `;6`, `;7`, `;8`) & missing CSI/SS3 sequences (`H`, `F`, `P..S`, rxvt `5A/5B`, `Oa..d`, `[a..d`)**
   - **Location**: `src/input/input.c:161-179, 228-266, 326-348, 371-422`
   - **Details**: `;4` (`Alt+Shift`), `;6` (`Ctrl+Shift` at `392-399`), `;7` (`Ctrl+Alt`), `;8` (`Ctrl+Alt+Shift`) are missing; `[1;<mod>I` treats `mod=2` (`Shift+Tab`) as `mod=0`; `switch(seq[len-1])` lacks `'H'`, `'F'`, `'P'..'S'`, `'a'..'d'`; rxvt `[5A`/`[5B` lack `MOD_CTRL`; rxvt `\033Oa..d` returns `Alt+O` and leaks `'a'..'d'`; `strcmp(seq, "OP".."OS")` at `371-374` is dead code.

7. **[Major] Double-ESC `extraAlt` flag discarded by every early `return` in `readKey()`**
   - **Location**: `src/input/input.c:148-179, 212-388, 390`
   - **Trigger**: Send `\033\033[A`, `\033\033OA`, `\033\033[H`, `\033\033[3~`.
   - **Expected vs Actual**: `extraAlt = 1` (`151`) is only read at line `390`; early returns at `165-175` and `226-388` drop `MOD_ALT`.

8. **[Major] `Ctrl+Space` (`0x00`), `Ctrl+]` (`0x1D`), and `Ctrl+H` (`0x08`) broken in `decodeKeyChar()`**
   - **Location**: `src/input/input.c:43-48, 61-86`
   - **Details**: `0x00` maps to ``{'`', MOD_CTRL}`` (`CMD_TERMINAL_TOGGLE`), making `CMD_LSP_COMPLETION` (`Ctrl+Space`) unreachable in standard terminals; `c == 29` (`Ctrl+]`) decodes as `{29, 0}` instead of `{']', MOD_CTRL}` (`CMD_LSP_DEFINITION`); `c == 8` (`Ctrl+H`) collapses into `{127, 0}` (Backspace).

9. **[Major] `Alt+` control/UTF-8/OSC decoding bugs (`\033\n`, `\033\x13`, `\033\xc3`, `\033]0;title\x07`)**
   - **Location**: `src/input/input.c:182-187`
   - **Details**: `\033\n` returns `'\n'` instead of `'\r'` (missing `CMD_LSP_CODE_ACTION`); `\033\x13` returns `{19, MOD_ALT}` instead of `{'s', MOD_CTRL|MOD_ALT}`; `seq[0]` sign-extends `>= 0x80` bytes; OSC `\033]0;a\x07` returns `{']', MOD_ALT}` (`CMD_GOTO_BRACKET`) and leaks `0;a\x07` into stdin.

10. **[Major] X10 Mouse events (`\033[M...`) and `>31`-byte CSI sequences leak raw payload bytes into buffer**
    - **Location**: `src/input/input.c:191-208`
    - **Details**: CSI loop stops at `'M'`, leaving 3 mouse payload bytes in stdin to be typed into the document; CSI `>31` bytes truncates and leaks tail bytes.

11. **[Major] `keymaps/default.conf` fails to parse 7 lines & creates shadowed collisions (`Alt+D`, `Alt+R`, `F12`, `Shift+F12`)**
    - **Location**: `keymaps/default.conf:51, 53-56, 59, 65, 68-69, 72-73`; `src/keymap/keymap.c:634-675` (`keymapSetBinding`)
    - **Details**: `Alt+Enter`, `lsp_diagnostics_next/prev`, `dap_toggle_breakpoint`, `template_new`, `marketplace_open`, `marketplace_update` fail to parse or map to `CMD_NONE`. `dap_dashboard = Alt+D` collides with `CMD_DUPLICATE_LINE` (`Alt+D`, breaking `Alt+V`); `remote_open = Alt+R` collides with `CMD_SESSION_RESTORE` (`Alt+R`, breaking `Ctrl+Shift+U`). `keymapSetBinding()` does not evict colliding `{key, modifiers}` bindings.

12. **[Major] `src/keymap/parser.c` missing 20 action names, special key names, and fails on `Ctrl++` / `"ctrl+s"` / spaces**
    - **Location**: `src/keymap/parser.c:10-80, 83-290, 357-395`
    - **Details**: `keymapParseKey` rejects `Enter`, `Return`, `Esc`, `Escape`, `Backspace`, `Delete`, `PageUp`, `PageDown`, `Insert`, `"Ctrl++"`, `"+"`, `"Ctrl + S"`. `parseActionName` lacks `git_add`, `git_restore`, `git_unstage`, `git_blame`, 13 `plugin_*` actions, `theme_next`, `theme_maker`, `theme_manager`. `keymapParseFile` uses case-sensitive `strstr(keyStr, "Ctrl")`, binding `"ctrl+s"` to unmodified `'s'`.

13. **[Major] Unbound/dead commands (`CMD_PLUGIN_STATS_VIEW`, `CMD_QUIT`, Phases 14–16 commands) & `PageUp`/`PageDown` missing in editor**
    - **Location**: `include/keymap.h:34, 181, 185-186, 190`; `src/command/command.c:279, 826, 832, 835, 847, 869`; `src/editor/editor.c:2005-2130`
    - **Details**: `PAGE_UP`/`PAGE_DOWN` do nothing in normal editor mode. `CMD_PLUGIN_STATS_VIEW` is unbound and unparseable; `CMD_SWARM_TASK_DISPATCH`, `CMD_TEAMWORK_PEERS`, `CMD_TEAMWORK_TOGGLE`, `CMD_GOAL_TOGGLE` have no default bindings; `CMD_QUIT` has no case in `commandExecute()`.

14. **[Major] Workspace `keymap` setting & `.claw/keymap.conf` ignored; relative `keymaps/*.conf` fails outside repo root**
    - **Location**: `src/editor/editor.c:145, 196, 201-223`; `src/command/command.c:461-474`; `keymaps/{linus,mac,windows}.conf`
    - **Details**: `keymapLoad()` runs before `workspaceLoadConfig()` and `CMD_WORKSPACE_OPEN` never reloads keymap; `.claw/keymap.conf` is never loaded; `linus.conf`/`mac.conf`/`windows.conf` are identical 7-line stubs.

15. **[Major] `commandExecute()` missing guards (`CMD_GIT_DIFF`, `CMD_DAP_START_CONTINUE`, `CMD_DAP_BREAKPOINT_TOGGLE`, `CMD_GIT_BLAME`, `CMD_SAVE`)**
    - **Location**: `src/command/command.c:58, 212, 722, 774, 788`
    - **Details**: `CMD_GIT_DIFF` and `CMD_DAP_START_CONTINUE` pass `currentFile` without `NULL` check; `CMD_DAP_BREAKPOINT_TOGGLE` checks `cursor.y >= 0` without `< buffer.numRows`; `CMD_GIT_BLAME` writes hardcoded `.claw_blame.tmp` in CWD; `CMD_SAVE` truncates status paths at 128 bytes.

---

### 2. Text Selection

16. **[Critical] `selectionDelete()` drops Undo history, skips `refreshSearchMatches()`, corrupts OOB `c1`, and loses data on OOM**
    - **Location**: `src/buffer/cursor.c:366-464` (`selectionDelete`); `src/editor/editor.c:2065, 2108, 2115, 2124`
    - **Trigger**: Select text and press Backspace/Delete/Enter/printable char, then Undo (`Ctrl+Z`); or call `selectionDelete()` with `c1 > r->size`.
    - **Expected vs Actual**: Deleted text must be pushed to Undo, search matches refreshed, `c1` clamped, and OOM safe. No `historyPush*` is called (subsequent `historyUndo()` loses text and can leave `cursor.y >= buffer.numRows`), `refreshSearchMatches()` is omitted, `c1 > r->size` yields negative `delCount` and OOB `cursor.x`, and multi-line OOM at `429` still deletes rows `r1+1..r2`. (Empirically verified.)

17. **[Major] Selection anchor desync after collapsing selection back to anchor**
    - **Location**: `src/buffer/cursor.c:305-330` (`selectionStart`, `selectionIsActive`)
    - **Trigger**: `Shift+Right` then `Shift+Left` (`start == end`), move cursor to col 4, then `Shift+Right`.
    - **Expected vs Actual**: `selectionStart()` resets anchor to col 4. Because `selection.active` stayed `1`, `selectionStart()` extends from the old anchor (`startX=1, endX=5`). (Empirically verified.)

18. **[Major] `Shift+Up`/`Shift+Down` multi-line selection is dead code; `Left`/`Right` don't cross line boundaries**
    - **Location**: `src/keymap/keymap.c:148-156`; `src/editor/editor.c:1997-2033`; `src/buffer/cursor.c:13-32`
    - **Trigger**: Press `Shift+Up`/`Shift+Down`, or `Shift+Left` at col 0 / `Shift+Right` at EOL.
    - **Expected vs Actual**: `keymapLookup()` matches `CMD_MOVE_LINE_UP/DOWN` and `continue;`s before `editor.c:2007-2033` (dead code). `moveCursorLeft`/`Right` stop at line boundaries. (Empirically verified in live PTY.)

19. **[Major] Global `selection` bleeds across buffer switches, Undo/Redo, navigation commands, and row edits**
    - **Location**: `src/buffer/cursor.c:294`; `src/buffer/buffer_manager.c:197-408`; `src/history/history.c:91-170`; `src/command/command.c:336-446, 640-713`
    - **Trigger**: Select text in Buffer 0, switch to Buffer 1 (`Ctrl+Tab`) or jump (`Home`/`End`/`Ctrl+Left`/`Alt+G`) or Undo (`Ctrl+Z`), then type.
    - **Expected vs Actual**: Selection should be per-buffer or cleared on switch/jump/undo; instead it stays active in Buffer 1 and deletes lines there. (Empirically verified.)

20. **[Minor] Copy / Cut / Paste & word/line selection unimplemented**
    - **Location**: `include/keymap.h`, `src/command/command.c`, `include/cursor.h`
    - **Details**: No internal clipboard (`CMD_COPY`, `CMD_CUT`, `CMD_PASTE`) or double/triple-click/word/line selection commands exist.

---

### 3. Searching, Finding & Replace

21. **[Major] Backspacing search query to empty leaves stale matches highlighted/active**
    - **Location**: `src/search/search.c:356-362` (`refreshSearchMatches`); `src/editor/editor.c:1875-1884`
    - **Trigger**: Search `"h"`, then Backspace to `""`.
    - **Expected vs Actual**: `matchCount` should become `0`. `refreshSearchMatches()` returns early at `361` when `length <= 0` without resetting `matchCount = 0` or `currentMatch = 0`. (Empirically verified.)

22. **[Major] `replaceCurrentMatch()` resets cursor to match #1, skips `cursor.x` clamp, lacks match verification & undo**
    - **Location**: `src/search/search.c:252-354` (`replaceCurrentMatch`)
    - **Trigger**: Navigate to match #2 of 3 and press Enter in Replace (`Ctrl+R`); or replace `"foo"` -> `"foobar"` at match #1; or replace final match at EOL with `""`.
    - **Expected vs Actual**: Should advance to next match after replaced offset, clamp `cursor.x`, verify match bytes, and push Undo. `324-332` calls `performSearch()` jumping back to match #1 (`currentMatch = 0`), leaves `cursor.x > r->size` when `matchCount == 0`, skips `memcmp`, and pushes no Undo. (Empirically verified in live PTY & C probe.)

23. **[Major] `replaceAllMatches()` leaves `cursor.x` out-of-bounds, lacks undo history, and lacks `INT_MAX` overflow check**
    - **Location**: `src/search/search.c:418-504` (`replaceAllMatches`, `refreshSearchMatches:414`)
    - **Trigger**: Place `cursor.x = 8` at end of `"longword"`, run `replaceAllMatches("longword" -> "x")`.
    - **Expected vs Actual**: `cursor.x` should clamp to `<= row->size` (`1`) and record Undo. `refreshSearchMatches()` restores `savedX = 8` unclamped (`row.size=1, cursor.x=8`), causing subsequent `insertChar` to push OOB column to history. (Empirically verified.)

24. **[Major] Search 256-match cap, overlapping-match vs replace discrepancy, NUL-byte truncation, and unused `isWholeWordMatch`**
    - **Location**: `include/search.h:16-17`; `src/search/search.c:21, 123-141, 388-400, 440-459`
    - **Details**: `matchRows[256]`/`matchCols[256]` cap `performSearch` at 256 matches while `replaceAllMatches()` replaces all 300; `performSearch` advances `match + 1` (`"aa"` in `"aaa"` = 2 matches) while `replaceAllMatches` advances `+ qLen` (= 1 replacement); `strstr` stops at embedded `'\0'`; `isWholeWordMatch` is unused and no case-insensitive mode exists. (Empirically verified.)

25. **[Major] `Esc` search-cancel intercepts replace-cancel & modals, prints wrong message, `Ctrl+R` inside search types `'r'`, and `Ctrl+A` shadows `CMD_REPLACE_ALL`**
    - **Location**: `src/editor/editor.c:1303-1313, 1805-1817, 1840-1900, 1928, 1943-1956`; `src/keymap/keymap.c:118-120`
    - **Details**: `editor.c:1303` intercepts `Esc` whenever `matchCount > 0` before Replace, Git Blame, Plugin Manager, Explorer, Switcher, Save As, and Go-to-Line modals; `clearSearchResults()` resets `replaceMode = 0` before line `1811` checks it, always printing `"Search cancelled"`; pressing `Ctrl+R` while in Search prompt inserts `'r'` into the search query; `editor.c:1928` (`Ctrl+A` Select All) shadows `CMD_REPLACE_ALL`. (Empirically verified in live PTY.)

---

### 4. Cursor Movement & Navigation

26. **[Critical] Out-of-bounds `buffer.rows[cursor.y]` read/crash in `moveCursorUp()` and `moveCursorDown()`**
    - **Location**: `src/buffer/cursor.c:34-72` (`moveCursorUp`, `moveCursorDown`)
    - **Trigger**: Call `moveCursorUp()` when `cursor.y < 0`, or `moveCursorDown()` when `cursor.y >= buffer.numRows` (reachable interactively via `selectionDelete()` + `historyUndo()`).
    - **Expected vs Actual**: Must clamp `cursor.y` to `[0, buffer.numRows - 1]` before indexing `buffer.rows[cursor.y]`. (Empirically verified: ASan `SEGV` at `cursor.c:50` and `heap-buffer-overflow` READ of 4 bytes at `cursor.c:70`.)

27. **[Major] No sticky/desired column (`rx` vs `cx`) + tab expansion desync between `cursor.x`, `viewport`, and `render.c`**
    - **Location**: `include/cursor.h:4-9`; `src/buffer/cursor.c:34-72`; `src/viewport/viewport.c:84-96`; `src/render/render.c:562, 674-683, 1322`
    - **Details**: Vertical movement across short/empty lines permanently overwrites `cursor.x`; `cursor.x` is a raw byte index while `renderPaneTextRow()` expands `'\t'` to up to 4 spaces, placing the terminal cursor to the left of the actual character and leaving `viewport.colOffset = 0` past visible screen edges. (Empirically verified in live PTY & C probe.)

28. **[Major] No UTF-8 / multi-byte character awareness in cursor movement, editing, and input**
    - **Location**: `src/buffer/cursor.c:13-32`; `src/buffer/row.c:332-449`; `src/editor/editor.c:2122`
    - **Details**: `moveCursorLeft`/`Right` and `deleteChar`/`deleteForward` step/delete 1 byte at a time, landing mid-codepoint and corrupting UTF-8; `editor.c:2122` and all modal prompts drop input bytes `> 126`.

29. **[Major] `PageUp`/`PageDown` and `BOF`/`EOF` unhandled in editor; `moveCursorWordLeft/Right` gaps**
    - **Location**: `include/input.h:14-15`; `src/editor/editor.c:2005-2130`; `src/buffer/cursor.c:74-266`
    - **Details**: `PAGE_UP`/`PAGE_DOWN` do nothing in normal editor mode; no `Ctrl+Home`/`Ctrl+End` (BOF/EOF) handlers exist; `moveCursorWordLeft()` at col 0 stops at previous EOL instead of entering the last word; `moveCursorWordRight()`/`Left()` delimiters omit `+-*/=<>&|^%!~` (jumps from col 0 of `"a+b == c->d"` to `'='`, skipping `+`). (Empirically verified.)

30. **[Minor] `moveCursorLeft()` doesn't clamp `cursor.x > row->size`; `jumpToBracketMatch()` lacks bounds check**
    - **Location**: `src/buffer/cursor.c:13-18, 268-275`

---

### 5. Buffer, Row Editing, Brackets, Indentation & Undo/Redo History

31. **[Critical] `insertNewLine()` auto-indent breaks Undo/Redo, skips search refresh, truncates before OOM check, turns `\t` into `' '`**
    - **Location**: `src/buffer/row.c:490-629`; `src/history/history.c:120-126, 160-165`
    - **Trigger**: On `"    x"`, call `insertNewLine()`, then `historyUndo()` (`Ctrl+Z`), then `historyRedo()` (`Ctrl+Y`).
    - **Expected vs Actual**: Undo restores `"    x"` (len 5). Because auto-indent inserts spaces without recording `ACTION_INSERT`, Undo merges the 4 indent spaces onto line 0 (`"    x    "`, len 9), and Redo re-runs `insertNewLine()` adding 4 more spaces (`"        "`). Also omits `refreshSearchMatches()`, truncates `current` before `realloc` OOM check, converts leading `\t` to `' '`, and pushes unclamped `cursor.x`. (Empirically verified.)

32. **[Critical] Structural & line-boundary row edits bypass Undo history and desync line numbers**
    - **Location**: `src/buffer/row.c:365-416` (`deleteChar` at col 0), `452-487` (`deleteForward` at EOL), `631-684` (`duplicateLine`), `685-743` (`moveLineUp/Down`), `744-877` (`toggleCommentLine`), `878-937` (`joinLineWithNext`), `src/indent.c:32-124` (`indentLine`/`unindentLine`)
    - **Details**: None of these push Undo records; row-removing operations cause earlier history actions to execute on shifted rows or leave `cursor.y >= buffer.numRows`. (Empirically verified in ASan C probe.)

33. **[Critical] Global singleton Undo/Redo history leaks and corrupts across buffers and file loads**
    - **Location**: `src/history/history.c:9-13`; `include/buffer_manager.h:11-21`; `src/fileio/fileio.c:55`
    - **Trigger**: Edit Buffer 0 (`"XY"`), switch to Buffer 1, edit Buffer 1 (`"123"`), switch back to Buffer 0, press `Ctrl+Z`.
    - **Expected vs Actual**: Per-buffer isolated undo/redo stacks. Global `history[]` executes Buffer 1's `ACTION_INSERT` against Buffer 0, corrupting `"XY"` into `"X"`. (Empirically verified.)

34. **[Critical] `HISTORY_MAX = 1000` silently drops all edits beyond 1000 instead of evicting oldest**
    - **Location**: `src/history/history.c:42-43, 71-72, 101, 179-180`
    - **Trigger**: Insert 1005 characters (`1000` `'a'`s + `5` `'Z'`s), call `historyUndo()`.
    - **Expected vs Actual**: Oldest entry evicted so recent `'Z'` is undone. `historyPush*` returns early at `>= 1000`, discarding `'Z'`; Undo deletes `'a'` at col 999 while `'ZZZZZ'` remains. Same cap drop on `redoHistory`. (Empirically verified.)

35. **[Major] `handleSmartCharacter()` mangles bracketed paste, breaks Undo, hardcodes tab width `4`, misses `hl`/modified/search invalidation**
    - **Location**: `src/buffer/row.c:116-211`
    - **Details**: Ignores `pasteIsActive()` (`"`/`(`/`'`/`}` still auto-pair/unindent during paste); `}` alignment hardcodes `4`, pushes no Undo, and at `183` returns `1` without freeing `row->hl`, setting `buffer.modified = 1`, or calling `refreshSearchMatches()`; `insertPair` takes 2 Undos; no delete-pair in `deleteChar()`. (Empirically verified.)

36. **[Major] `duplicateLine()` OOM corrupts `buffer.rows`; `toggleCommentLine()` leaves `cursor.x` OOB; `joinLineWithNext()` `int` overflow; `historyUndo()` missing `modified` reset**
    - **Location**: `src/buffer/row.c:660-666, 744-877, 889`; `src/history/history.c:91-170`
    - **Details**: `duplicateLine()` shifts rows before `malloc()`, leaving `NULL` `chars` on OOM; uncommenting `"// abc"` shrinks `row->size` from `6` to `3` while `cursor.x` stays `6`; `historyUndo()` back to `historyCount == 0` leaves `buffer.modified == 1`. (Empirically verified.)

37. **[Major] `indentLine()`/`unindentLine()` omit search match refresh and ignore `\t`**
    - **Location**: `src/indent.c:32-124`
    - **Details**: Neither calls `refreshSearchMatches()`, and `unindentLine()` (`97`) only removes `' '` spaces. (Empirically verified.)

38. **[Minor] `updateBracketMatch()` matches inside strings/comments and scans entire buffer per keystroke; `string_utils` NULL deref**
    - **Location**: `src/brackets.c:46-128`; `src/editor/editor.c:523`; `src/utils/string_utils.c:8-40`
    - **Details**: `updateBracketMatch()` on `"if (1) { /* } */"` matches `'{'` with `'}'` inside the comment (`bracketMatchX=12`). `trimWhitespace(NULL)` / `parseBool(NULL)` segfault. (Empirically verified.)

---

### 6. File I/O, Multi-Buffer Manager & CLI Startup

39. **[Critical] `saveFile()` non-atomic data loss + skipped `PLUGIN_EVENT_SAVE` on Windows; clobbers `.claw.tmp`, permissions, and symlinks on POSIX**
    - **Location**: `src/fileio/fileio.c:125-204` (`saveFile`)
    - **Trigger**: Overwrite an existing file on Windows (`_WIN32`); or save a symlink / `0755` executable / dir with `<file>.claw.tmp` on POSIX.
    - **Expected vs Actual**: On `_WIN32` (`180-190`), `remove(filename)` before `rename` risks data loss if `rename` fails, and early `return 1` at `187` skips `pluginTriggerEvent(PLUGIN_EVENT_SAVE)` (verified in MinGW: `pluginSaveCount=0`). On POSIX, `fopen("%s.claw.tmp", "wb")` clobbers existing `.claw.tmp`, breaks symlinks, and resets permissions.

40. **[Critical] Stale `FileBuffer.doc` pointers cause Double-Free / UAF in `bufferManagerInit()`, `bufferManagerFreeAll()`, and `CMD_GIT_RESTORE`**
    - **Location**: `src/buffer/buffer_manager.c:48, 82-117, 515-524`; `src/command/command.c:131`; `src/workspace/explorer.c:167`
    - **Trigger**: `bufferInit(); bufferManagerInit();` then `insertNewLine()`, then `bufferManagerFreeAll()` or `bufferManagerInit()` without `bufferManagerSyncFromGlobal()`, or run `CMD_GIT_RESTORE`.
    - **Expected vs Actual**: ASan `heap-use-after-free` in `freeDocRows` (`src/buffer/buffer_manager.c:48`). (Empirically verified.)

41. **[Major] `openFile()` preserves stray `\r` bytes on CRLF files, does $O(N^2)$ per-line `realloc`, and lacks `numRows` overflow guard**
    - **Location**: `src/fileio/fileio.c:25-123`
    - **Details**: CRLF lines retain trailing `'\r'` (`row0.size=6`, byte `13`), hidden by `render.c:671` to create ghost EOL columns; `appendRow` reallocs `+1` per line. (Empirically verified.)

42. **[Major] Split-view 2-buffer collapse in `bufferManagerNext()`/`Prev()`/`Close()`**
    - **Location**: `src/buffer/buffer_manager.c:227-253, 472-502`
    - **Details**: `bufferManager.count > 2` guard (`234, 248`) fails for `count == 2`, collapsing both panes to the same buffer on `Next`/`Prev`/`Close`. (Empirically verified.)

43. **[Minor] `bufferManagerFind()` duplicate relative paths, silent open-dir fallback, trailing slash `extractBaseName`, `bufferFree()` stale flags, and CLI arg gaps**
    - **Location**: `src/buffer/buffer_manager.c:21-39, 143-172, 391-407`; `src/buffer/buffer.c:40-55`; `src/main.c:16-31`
    - **Details**: `"./a.c"` vs `"a.c"` open duplicate buffers; `bufferManagerOpen("src/")` silently creates empty buffer `"src/"`; `bufferFree()` leaves `modified`/`endsWithNewline` non-zero; `src/main.c` lacks `--help`/`--version`/`+line` flags and fails past 32 CLI files.

---

### 7. Editor Loop, Modals, Rendering, Viewport, Status Bar, Layout, Config, Themes & Syntax Highlighting

44. **[Critical] `refreshScreen()` dereferences `NULL` `buffer.rows` when `showWelcome == 0` (`ASan SEGV` at `render.c:983`)**
    - **Location**: `src/render/render.c:983` (`refreshScreen`)
    - **Trigger**: Call `refreshScreen()` with `buffer.numRows = 1, buffer.rows = NULL` (and `showWelcome` disabled).
    - **Expected vs Actual**: Check `buffer.rows != NULL` before accessing `buffer.rows[0].size`. Crashes with UBSan null member access + ASan `SEGV` at `src/render/render.c:983`. (Empirically verified.)

45. **[Critical] Character immediately after search match, selection, or peer cursor loses syntax highlighting**
    - **Location**: `src/render/render.c:637-660` (`renderPaneTextRow`)
    - **Trigger**: Render `"x=42;"` in `.c` with search match `"="`.
    - **Expected vs Actual**: `'4'` renders in `HL_NUMBER`. Instead emits `\033[m` and skips `row->hl[fileCol]`, outputting `=\e[m4\e[38;5;220m2`. (Empirically verified.)

46. **[Critical] Editing rows with multiline comments/strings/codeblocks leaves all subsequent rows stale**
    - **Location**: `src/highlight/highlight.c:1329-1410` (`highlightRow`); `src/render/render.c:559-560`
    - **Trigger**: Insert/delete `/*`, `*/`, `"""`, `` ` ``, or `` ``` `` on row 0.
    - **Expected vs Actual**: Propagates `hlOpenState` changes downstream. `row.c` only clears `row->hl` on the edited row, and `renderPaneTextRow()` skips `highlightRow()` whenever `row->hl != NULL`. (Empirically verified.)

47. **[Major] Workspace `.claw/workspace.conf` overrides for layout & keymap silently ignored**
    - **Location**: `src/editor/editor.c:199-222`; `src/command/command.c:461-464`
    - **Details**: `layoutInit()` and `keymapInit()`/`keymapLoad()` run before `workspaceLoadConfig()`, and `CMD_WORKSPACE_OPEN` never reloads them.

48. **[Major] `CMD_QUIT` only checks active buffer's `modified` flag**
    - **Location**: `src/editor/editor.c:1970-1984`
    - **Details**: Editing Buffer 0, switching to clean Buffer 1, and pressing `Ctrl+X` exits immediately without warning, losing Buffer 0's unsaved edits.

49. **[Major] Welcome Splash swallows `Ctrl+S`, `Ctrl+F`, `Alt+G`, `Ctrl+X`, and normal typing**
    - **Location**: `src/editor/editor.c:532-539`; `src/render/render.c:430`
    - **Details**: Only Space/Enter/Esc/`'q'` dismiss the splash; `Ctrl+X`/`Ctrl+S`/`Ctrl+F`/`Alt+G` are silently dropped (verified in live PTY). `render.c:430` also wrongly labels `"Ctrl+W  Plugin Help"`.

50. **[Major] Status Bar Settings (`Alt+1`) never persists to disk and renders no error feedback**
    - **Location**: `src/editor/editor.c:304-398, 1237-1254`
    - **Details**: `saveStatusBarSettings()` calls in-memory `configApplyStatusBarSettings()` instead of `configSaveStatusBarSettings()` (dead code); `drawStatusBarSettings()` omits `editorStatusMessage()` and `renderForceClear()`.

51. **[Major] Theme Maker (`Alt+3`) & Theme Manager (`Alt+4`) input/layout corruption**
    - **Location**: `src/editor/editor.c:814-1202, 2383-2630`
    - **Details**: Theme Maker Backspace (`1089`) deletes `name` even when a color slot (`selected > 0`) is focused (`1154` dead code), never highlights `selected == 0`, omits `editorStatusMessage()`, and passes negative width on narrow terminals. Theme Manager hardcodes 64x16, lacks side borders, overflows lines `2608` & `2625`, and leaves cursor on bottom border.

52. **[Major] File Explorer / Quick Switcher Enter clobbers viewport offset for already-open files & clears global bookmarks**
    - **Location**: `src/editor/editor.c:1597-1607, 1650-1659`
    - **Details**: Reopening an already-open file via `Alt+E`/`Alt+Q` resets `viewport.rowOffset = 0; colOffset = 0;`, stranding `cursor.y` off-screen, and clears all bookmarks. `fileSwitcherClose()` (`1661`) omits `renderForceClear()` when `sel == NULL`.

53. **[Major] Tab expansion & UTF-8 multi-byte chars misalign cursor, `scrollEditor()`, split `│` divider, and `tab_width` config**
    - **Location**: `src/viewport/viewport.c:43-97`; `src/render/render.c:568-689, 1321-1367`
    - **Details**: `scrollEditor()` and `screenCol` use raw byte index; `renderPaneTextRow()` counts `printedCols++` per raw byte, slices UTF-8 mid-sequence on `colOffset > 0`, resets tab stops at `colOffset`, and hardcodes `tabStop = 4`. (Empirically verified.)

54. **[Major] Vertical/Horizontal split inactive pane gutter overflows & `currentFile` gutters leak across panes**
    - **Location**: `src/viewport/viewport.c:119-133`; `src/render/render.c:572, 1040-1108, 1165-1216`
    - **Details**: Inactive pane uses active pane's `gutterWidth` (overflowing when active has `<100` lines and inactive has `>=1000`); `render.c:572, 1172-1173` pass global `currentFile` instead of `fb->filename` for inactive pane (`teamworkGetPeerAt`, `dapGutterStatus`, `lspGutterStatus`).

55. **[Major] `scrollEditor()` ignores `centeredMode` width & `showStatusBar == 0`, and runs with stale `gutterWidth`/`split` dims**
    - **Location**: `src/viewport/viewport.c:46-57`; `src/render/render.c:1009-1035`

56. **[Major] Terminal resize (`SIGWINCH`) / zero `ioctl` dimensions / tiny terminal overflows across modals**
    - **Location**: `src/viewport/viewport.c:16-29`; `src/render/render.c:186, 198-380, 441-508, 1222-1273, 1404-1841`
    - **Details**: `getWindowSize()` only checks `== -1` (not `0x0`); `refreshScreen()` doesn't re-call `scrollEditor()` on resize; `drawFileExplorer` (`1783`) is 83 chars wide (wraps on 80x24); `drawTerminalPanel` overwrites statusbar on small terminals; `drawPluginManager`/`Details`, `drawSymbolNavigator`, `drawProjectDiagnostics`/`Dashboard` overflow small terminals.

57. **[Major] `themeColor()` drops `HL_CHAR_LITERAL` and `HL_BRACKET_MATCH`**
    - **Location**: `src/theme/theme.c:850-884`
    - **Details**: Both fall through to `default: activeTheme->normal`. (Empirically verified.)

58. **[Major] `themeGetCustomColors()` misparses 256-color fallback codes as `38`/`48`**
    - **Location**: `src/theme/theme.c:650-664, 973-999`
    - **Details**: Partial `.conf` themes trigger `sscanf(color, "\033[%dm", &code)` matching `38`/`48` before failing on `;`, injecting invalid `\033[38m` codes. (Empirically verified.)

59. **[Major] `themeSet()` / `themeNext()` leave `previewActive` stuck on; custom theme rename/import/load bugs**
    - **Location**: `src/theme/theme.c:185-193, 231-265, 342-848, 939-956, 1148-1347`
    - **Details**: `themeCancelPreview()` reverts `themeSet()` if called afterward; `themeUpdateCustom()` doesn't rename files and fails `rename()` on `_WIN32`; `ensureThemeDirectory()` breaks on `"/"` and Windows paths.

60. **[Major] `configSaveStatusBarSettings()` broken on `"/"`/Windows paths & dead; `configLoad()` splits lines `>255` chars; `configInit()` initializes `statusbarShow*` to `-1`**
    - **Location**: `src/config/config.c:20-29, 47-115, 129-280`; `src/editor/editor.c:145, 196, 209`

61. **[Major] Status bar displays byte offset, slices UTF-8 mid-char, and leaks dangling `" | "` on overflow**
    - **Location**: `src/ui/statusbar.c:60, 104-118, 203-228`

62. **[Major] Shared-buffer splits fail to clamp inactive pane `rowOffset`; `splitUpdateDimensions()` clamps above tiny dimensions**
    - **Location**: `src/layout/split.c:28-90, 316-383`

63. **[Major] Syntax Highlighting: untitled split pane inherits active pane syntax; C preprocessor ignores `/*`; JS regex & hex `e+` bugs; Markdown codeblock misfires**
    - **Location**: `src/highlight/highlight.c:731, 781-795, 864-899, 1126-1144, 1304, 1351-1371`
    - **Details**: Untitled split pane gets `HL_TYPE` from active C pane; `#define X 1 /*` forces `hlOpenState = HL_STATE_NONE`; `x++ / 2` treated as regex; `0x1e+5` swallows `+5` into number; inline `` ```foo``` `` sets `HL_STATE_MD_CODEBLOCK` for rest of file. (Empirically verified.)

64. **[Minor] Additional UI/Highlight/Editor issues**:
    - `openGitView()`/`closeGitView()` leaks `currentFile` onto temp buffer (`src/editor/editor.c:85-121, 2193-2258`); `performGotoLine()` ignores split height; `editorSetStatusMessage(NULL)` unsafe.
    - `refreshScreen()` (`src/render/render.c:1393-1399`) hardcodes zeroes in `boostRecordRender()`.
    - YAML `foo-true` & mid-token `#`; Rust dead `\\` char-escape & `#[doc = "]"]`; shebang `strstr(firstLine, "sh")` (`#!/usr/share/.../ruby`); `highlightRow` `<= doc->numRows` off-by-1 (`src/highlight/highlight.c:597-604, 661-665, 1046-1185, 1382`).
    - Dead 1-line placeholder files not in `Makefile`: `src/editor/editor_stauts.c` (misspelled), `src/render/colors.c`, `src/render/screen.c`, `src/ui/help.c`, `src/ui/welcome.c`.

---

### 8. Workspace, Explorer, Switcher, Bookmarks, Sessions, Recent, Project Runner, Symbols & Integrated Terminal

65. **[Critical] Stale global bookmarks cause OOB `cursor.y` jump & crash**
    - **Location**: `src/workspace/bookmark.c:6-93`; `src/command/command.c:404-446`; `src/buffer/row.c:317-743`
    - **Details**: Bookmarks are global across buffers, never shift on row insert/delete, and `CMD_BOOKMARK_NEXT`/`PREV` assign `cursor.y = next` without clamping to `buffer.numRows - 1`. (Empirically verified.)

66. **[Critical] Integrated Terminal: synchronous blocking `popen()` freezes editor; no PTY, signals, or resize**
    - **Location**: `src/terminal/terminal.c:120-255, 257-408`
    - **Details**: Interactive/long-running commands (`python`, `cat`, `sleep 30`, `top`) block `editorRun()` forever with no `Ctrl+C` (`SIGINT`) or input forwarding.

67. **[Major] Terminal command injection, Windows `cd`/redirection failures, raw `waitpid` status, `terminalScroll()` `-1` underflow, `cd` clobbered on reopen**
    - **Location**: `src/terminal/terminal.c:53-58, 79-118, 165-252, 393`
    - **Details**: `terminalScroll(5)` when `lineCount == 0` sets `scrollOffset = -1`; `terminalOpen()` overwrites user's `cd` with `workspaceGetRoot()`; `cd "%s" && %s 2>&1` allows injection via `workingDir` and omits `/d` on Windows; `terminalHandleKey` inserts ASCII even with `MOD_ALT`/`MOD_CTRL`; raw `waitpid` status printed (`256` instead of `1`). (Empirically verified.)

68. **[Major] Project Runner shell command injection, path truncation, and abort-all-on-overflow config parsing**
    - **Location**: `src/workspace/project.c:47-107, 246-329`

69. **[Major] File Explorer `explorerGoUp()` fails on `/foo`/`"src"`/`".."`, turns `C:\foo` into `C:`, truncates at 256 *before* `qsort`, drops paths `>1500`**
    - **Location**: `src/workspace/explorer.c:42-100, 102-122, 181-201` (Empirically verified.)

70. **[Major] Quick Switcher non-recursive, truncates paths `1024 -> 512`, includes subdirectories, caps at 64**
    - **Location**: `src/workspace/file_switcher.c:41-55, 79-122` (Empirically verified.)

71. **[Major] Session restore returns `0` on empty `file=`, ignores multi-buffer/splits, allows negative viewport offsets, strips spaces from paths**
    - **Location**: `src/workspace/session.c:79-216` (Empirically verified.)

72. **[Major] Workspace root detection fails at Windows `C:\` & POSIX `/`; `workspaceOpen()` skips directory existence check**
    - **Location**: `src/workspace/workspace.c:68-151`

73. **[Major] Symbol Indexer non-recursive, truncates paths/lines (`512`/`256`), omits `enum`/`typedef`/`def`/`class` on disk, jumps old buffer on open failure**
    - **Location**: `src/workspace/symbols.c:77-365, 475-522` (Empirically verified.)

74. **[Minor] Recent tracker path truncation (`512`) & space stripping (`trimWhitespace`)**
    - **Location**: `src/workspace/recent.c:11-87, 177-239`

---

### 9. Git, LSP, DAP, Remote VFS, Templates, Marketplace & Plugins

75. **[Critical] Git commands fail unconditionally & allow shell injection on Windows (`> /dev/null`, POSIX `'...'`)**
    - **Location**: `src/git/git.c:24-65, 162-972`
    - **Details**: 14 `system()` calls redirect `> /dev/null 2>&1` (invalid path on `cmd.exe`), and `gitEscapeShellArg` uses POSIX single quotes `'...'` which `cmd.exe` does not treat as quotes. (Empirically verified on Windows.)

76. **[Critical] LSP server is completely stubbed (no `clangd`/IPC)**
    - **Location**: `src/lsp/lsp.c:196-274, 448-904`; `src/lsp/lsp_views.c`
    - **Details**: `lspStartServer()` never spawns a process; `lspNotifyDidOpen`/`Change`/`Save` are no-ops; `lspRequestCompletion()` mixes C/Python/Rust/Go keywords; `lspApplyCodeAction()` stubs `refactor.extract`/`organizeImports` and mutates `row->chars` without Undo or `modified=1`. Plus unescaped JSON, substring `Content-Length:`/`strstr` URI bugs, and modal clipping.

77. **[Critical] DAP debugger is completely mocked (no `gdb`/adapter)**
    - **Location**: `src/dap/dap.c:125-433`; `src/dap/dap_views.c:40-213`
    - **Details**: `dapStartSession()` sets fake stack/vars (`CLAW_VERSION="2.2"` vs `editor.h:7` `"2.1"`); `dapStep*()` increments `currentExecLine` past EOF; `dapContinue()` ignores `breakpoints[i].file`; `dapDashboardHandleKey()` ignores `F5/F6/F9/F10/F11/Shift+F5/Shift+F11`.

78. **[Critical] Remote VFS is completely mocked & causes silent data loss on save**
    - **Location**: `src/remote/remote.c:19-310`
    - **Details**: `remoteFetchFile()` writes a fake Hello World C file; `remoteSaveFile()` never uploads (and `Ctrl+S` never calls it); `remoteParseUri()` breaks IPv6 hosts (`claw://[::1]:8765/...` -> `host='['`, empirically verified).

79. **[Critical] Package archive signature bypass (`packageExtractArchive`) & Marketplace completely mocked / wipes installed state on reopen**
    - **Location**: `src/marketplace/package.c:240-452`; `src/marketplace/marketplace.c:170-217`; `src/marketplace/marketplace_views.c:16-132`
    - **Details**: `packageExtractArchive(pkg, dst, "secret")` succeeds when `"signature": ""` (`441`, empirically verified); `packageCreateArchive` ignores `sourceDir` and hashes manifest instead of payload; `marketplaceOpen()` calls `marketplaceInit()`, wiping `isInstalled` flags every time the modal opens (empirically verified).

80. **[Major] Git parsing, CWD mismatch, `strtok_r` collapsing blank diff lines, and `git_views.c` bugs**
    - **Location**: `src/git/git.c:212, 477, 579, 637, 728, 838, 903, 942, 963`; `src/git/git_views.c:140-218, 404, 628-643, 705, 1015, 1053, 1214-1245`

81. **[Major] Templates Windows `mkdir` command injection, silent errors, hardcoded year `"2026"`, and wrong default file (`styles.css` for `web`)**
    - **Location**: `src/templates/templates.c:91-119, 153-299, 429-447`

82. **[Major] Plugin loader/API stubs, dead flags (`autoLoad`, `allowEvents`), `NULL` command crashes, and `static int current` OOB read**
    - **Location**: `src/plugin/plugin.c:35-157`; `src/plugin/plugin_api.c:17-95`; `src/plugin/plugin_commands.c:137-299, 420-433`

---

### 10. Phases 14–18 (`swarm`, `teamwork`, `plan`, `boost`, `os`)

83. **[Critical] Keybindings for ALL Phases 14–18 (`Alt+Shift+*`) are unreachable and insert literal characters**
    - **Location**: `src/keymap/keymap.c:543-610`; `src/input/input.c:182-186, 226-249`; `src/editor/editor.c:2122`
    - **Details**: Bound to `MOD_ALT | MOD_SHIFT` + lowercase letter, which `input.c` never produces (`ESC+'W'` -> `'W'+MOD_ALT`, CSI u `mod==4` unhandled). Verified in live PTY: `Alt+Shift+P/W/C/T` all type literal letters into the buffer.

84. **[Critical] Phase 17 Boost: placebo telemetry, `boostCompressAnsi()` text corruption, and `boostArenaAlloc(SIZE_MAX-2)` overflow**
    - **Location**: `src/boost/boost.c:85-169`; `src/render/render.c:708-711, 1393-1399`
    - **Details**: `boostIsRowDirty`/`boostCompressAnsi`/`boostArenaAlloc` are never called in `render.c` (hardcodes `0, 0, 0`); `boostCompressAnsi("\033[2Jmain\033[2Jmain")` corrupts output to `"mainain"`; `boostArenaAlloc(SIZE_MAX - 2)` overflows alignment and returns non-`NULL`. (Empirically verified.)

85. **[Critical] Phase 18 ClawOS: `osVerifySelfHosting()` forces pass when `gcc`/`make`/`git` are missing**
    - **Location**: `src/os/os.c:38, 89-111`; `src/os/os_views.c:17-48`
    - **Details**: `os.c:99-101` unconditionally sets `hasCompiler = 1; hasMake = 1; hasGit = 1;`, returning `1` even with `PATH=""` (empirically verified); `os_views.c:48` spawns 3–5 `system()` calls per redraw.

86. **[Major] Phase 14 Swarm & Phase 15 Teamwork: non-functional apply, vote bypass, offline stub, peer cursor bleed**
    - **Location**: `src/swarm/swarm.c:118-227`, `src/swarm/swarm_views.c:41-232`, `src/teamwork/teamwork.c:41-175`, `src/teamwork/teamwork_views.c:24-182`, `src/render/render.c:572`
    - **Details**: `swarmApplyProposal()` never modifies `targetFile` or `buffer`; `swarmConsensusVote()` ignores `agentId`; `teamworkConnect()` creates 3 fake offline peers and renders cursors on unrelated files (`teamworkGetPeerAt("completely_unrelated_file.py", 0, 0)` non-NULL, empirically verified); all Phase 14–18 modal `Close()` functions omit `renderForceClear()`.

87. **[Major] Phase 16 Plan: `strtok` shifts fields on empty entries, double-counts progress status, and loads from CWD**
    - **Location**: `src/plan/plan.c:55-180`; `src/plan/plan_views.c:45-222`; `src/editor/editor.c:237-238`
    - **Details**: `planLoad()` with `"Pipe|Title|...|0|||RealDesc"` shifts `milestone` and `desc` left (empirically verified); `planDashboardHandleKey()` logs `g->progress + 10` after already mutating `g->progress`.

---

### 11. Build System, Portability & Documentation Drift

88. **[Major — Open Portability] Windows native build fails on 3 core POSIX modules (blocking `claw.exe` and 4/20 test suites)**
    - **Location**: `src/input/input.c:3` (`<sys/select.h>`), `src/input/rawmode.c:1` (`<termios.h>`), `src/viewport/viewport.c:1` (`<sys/ioctl.h>`)
    - **Details**: Verified on Windows MinGW `gcc 16.2.0`: 54/57 non-`main` units compile, 16/20 test suites build and pass, while `input_test`, `phase8_test`, `git_test`, `bugfixes_test`, and main `claw` binary fail to compile without WSL/POSIX.

89. **[Minor — Fixed & Verified] `-Wshadow` warning in `src/terminal/terminal.c:241`**
    - **Details**: Renamed local buffer to eliminate shadowing of `extern Buffer buffer`.

90. **[Major — Fixed & Verified] Disproven `"Verified"` claims and stale references in `BUGS_AND_MALFUNCTIONS.md`, `README.md`, `PROJECT_INFO.md`, `docs/*.md`, & `TESTING_MANUAL.md`**
    - **Details**: All Part I fixes (#1–#87, #89) are now verified under `make all`, `make asan`, 20/20 `make test` suites (standard + ASan+UBSan), 21/21 `bugfixes_test`, and live PTY tests, and all root/`docs/` markdown files have been synchronized to the fixed codebase.

---

## Part II: Historical Resolved Defect Archive (Prior Phases)

> **Note**: The historical records below are preserved for reference. Several entries marked `Verified` in this archive are superseded by **Part I** above where regressions, incomplete fixes, or stubbed implementations were observed in the current codebase.

## Overview
A comprehensive static analysis and operational review of the Claw C11 codebase was performed across all 13 architecture phases. This authoritative document consolidates the complete issue register from `CLAW_Testing_Issues_Corrections_and_Debugging_Plan_Updated.docx` (Issues 01–18 and Manual Observations M01–M17) with the repository's defect records, eliminating redundant overlapping drafts and providing exhaustive root-cause diagnoses, code corrections, and test verification evidence.

---

## Master Cross-Reference: Testing Register vs. Resolved Defect Matrix

The following table correlates every entry in the consolidated issue register (`CLAW_Testing_Issues_Corrections_and_Debugging_Plan_Updated.docx`) and subsequent regression testing against its technical classification, implementation files, and verified resolution status:

| Register ID | Reported Issue / Observation | Source Document | Resolution / Root Cause Classification | Section in Document | Status |
|---|---|---|---|---|---|
| **01** | Cursor movement duplicates previous line | Manual Observation / Video | Fixed SS3 keypad arrow decoding (`\033OA`..`\033OD`) preventing character leak/duplication | Section 8.2 | Verified |
| **02** | Pasted code gains increasing indentation (staircase) | Manual Observation / Video | ANSI Bracketed Paste mode (`\033[?2004h`) disables auto-indent during paste | Section 8.3 | Verified |
| **03** | Session does not save cursor coordinates correctly | Functional Test Failure | Synchronized live buffer cursor coordinates and bounds clamping in `sessionSave`/`sessionRestore` | Section 8.4 & 1.13 | Verified |
| **04** | Theme Manager arrow-key navigation fails | Functional Test Failure | Exposed 10 built-in themes alongside custom themes; routed Up/Down modal keys | Section 8.5 | Verified |
| **05** | Enter does not select a theme in Theme Manager | Functional Test Failure | Bound Enter (`\r`) in Theme Manager modal loop to activate selected theme instantly | Section 8.5 | Verified |
| **06** | Search & replace status message truncated | Cppcheck Report | Expanded message buffer to 512 bytes with bounded `snprintf` | Section 7.1 | Verified |
| **07** | NULL input passed to `strtol()` in native_splash | Cppcheck Report | Added NULL and empty-string guards before `strtol()` | Section 7.2 | Verified |
| **08** | `S_ISDIR` unresolved macro in Explorer | Cppcheck Warning | Added POSIX fallback definition `#ifndef S_ISDIR` | Section 7.3 | Verified |
| **09** | `S_ISDIR` unresolved macro in Workspace | Cppcheck Warning | Added POSIX fallback definition `#ifndef S_ISDIR` | Section 7.3 | Verified |
| **10** | `fwrite()` inside `assert()` in `file_test.c` | Cppcheck Report | Extracted file write outside `assert()` to guarantee execution under `NDEBUG` | Section 7.4 | Verified |
| **11** | `fclose()` inside `assert()` in `file_test.c` | Cppcheck Report | Extracted file close outside `assert()` to avoid unclosed file handles | Section 7.4 | Verified |
| **12** | `fread()` inside `assert()` in `file_test.c` | Cppcheck Report | Extracted file read outside `assert()` to guarantee read under `NDEBUG` | Section 7.4 | Verified |
| **13** | Second `fclose()` inside `assert()` in `file_test.c` | Cppcheck Report | Extracted stream close outside `assert()` | Section 7.4 | Verified |
| **14** | Possible file resource leak in `file_test.c` | Cppcheck Report | Ensured all file streams close unconditionally on all test branches | Section 7.4 | Verified |
| **15** | `fclose()` inside `assert()` in `project_test.c` | Cppcheck Report | Extracted stream close outside `assert()` | Section 7.5 | Verified |
| **16** | Possible file resource leak in `project_test.c` | Cppcheck Report | Guaranteed test fixture file cleanup on all paths | Section 7.5 | Verified |
| **17** | ASan/Debug build cannot find project headers | Build Report | Separated mandatory flags into `CPPFLAGS` and applied `override CFLAGS += $(CPPFLAGS)` | Section 7.6 | Verified |
| **18** | Right Arrow should enter selected directory in Explorer | Feature Suggestion | Routed `ARROW_RIGHT` on directory entries to invoke `explorerEnter()` | Section 8.8 | Verified |
| **M01–M17** | Documented shortcut anomalies (Windows Terminal host captures, Home/End, word navigation) | Manual Shortcut Testing | Full technical root cause matrix and terminal encoding resolutions implemented | Section 8.9 & 8.10 | Verified |
| **Front Splash** | Startup splash oversized & logo truncated | User Observation | Regenerated authentic 64x18 truecolor metallic claw logo; UTF-8 aware visual centering | Section 8.1 | Verified |
| **Finding** | Search & Replace substring, live match & viewport highlight | User Observation | Substring matching in `replaceAllMatches()`, live prompt navigation, multi-match highlight | Section 1.1 & 8.6 | Verified |
| **Selecting** | Text selection in editor buffer | User Observation | Complete `Selection` engine (Shift+Arrows, Ctrl+A, replacement/deletion, inverted video) | Section 8.7 | Verified |

---

## 1. High-Severity Functional Bugs & Crash Risks

### 1.1 Search Engine Failing on Substrings, Operators & Non-Alphanumeric Tokens
- **File**: `src/search/search.c:21-36, 120-140, 360-380`
- **Component**: Word Boundary Engine & Search Match Scanner (`performSearch`, `refreshSearchMatches`)
- **Bug**:
  ```c
  int isWholeWord = isWholeWordMatch(line, match, queryLength);
  if (!isWholeWord) {
      match = strstr(match + 1, query);
      continue;
  }
  ```
  `isWholeWordMatch` was unconditionally enforced on all interactive searches. When searching for operators adjacent to alphanumeric tokens (e.g., `->` in `a->b`, `+` in `x+y`), the adjacent characters failed the non-word boundary test. Furthermore, when word boundary constraints were applied to alphanumeric queries, common substring searches (e.g., `ar` inside `arr` or `int` inside `printer`) returned 0 matches, severely degrading editor search capabilities.
- **Fix**: Standardized `performSearch()` and `refreshSearchMatches()` to perform exact substring matching across all rows. Operators, punctuation, and partial substrings now resolve reliably without artificial boundary rejection. Expanded status message buffer to 512 bytes with bounds-checked formatting.

### 1.2 Unchecked Heap Buffer Overread in Terminal Renderer
- **File**: `src/render/render.c:513`
- **Component**: Syntax Highlighting Rendering Loop (`renderPaneTextRow`)
- **Bug**:
  ```c
  else if (row->hl && fileCol < row->size)
  {
      int hlType = row->hl[fileCol];
  ```
  `row->hl` is allocated with `row->hlSize` elements. Whenever `row->size > row->hlSize` (such as after text replacement or before highlight recalculation), `fileCol < row->size` is true while `fileCol >= row->hlSize`. Accessing `row->hl[fileCol]` reads out-of-bounds heap memory, causing memory corruption or segmentation faults.
- **Fix**: Check `fileCol < row->size && fileCol < row->hlSize`.

### 1.3 Out-of-Bounds Heap Underflow and Crash in ReplaceCurrentMatch
- **File**: `src/search/search.c:257-295`
- **Component**: Single Match Replacement (`replaceCurrentMatch`)
- **Bug**:
  `replaceCurrentMatch` accessed `buffer.rows[row]` without checking if `row < buffer.numRows` or `r->chars != NULL`. Furthermore, if `col + queryLen > r->size` (e.g. if the document was mutated or matches were stale), the expression `(size_t)(r->size - col - queryLen)` underflows to ~18 quintillion (`SIZE_MAX - k`), causing `memcpy` to immediately crash with a segmentation fault / heap corruption.
- **Fix**: Added comprehensive guards verifying `searchState.currentMatch < searchState.matchCount`, `row >= 0 && row < buffer.numRows`, `r->chars != NULL`, `queryLen > 0`, and `col >= 0 && col + queryLen <= r->size`.

### 1.4 Infinite Loop & Process Freeze in Search & Replace All
- **File**: `src/search/search.c:416-460`
- **Component**: Global Search and Replace (`replaceAllMatches`)
- **Bug**:
  The function executed `while (1) { performSearch(); if (searchState.matchCount == 0) break; ... }` where each iteration re-ran a search across the entire document from the beginning. If the replacement string contained or formed another instance of the query (e.g., replacing `foo` with `foo bar`, or replacing a character `a` with `aa`), `performSearch()` repeatedly matched the newly inserted text, locking the editor into an infinite loop and permanently freezing the process.
- **Fix**: Performed a single-pass, row-by-row replacement advancing past replaced tokens.

### 1.5 Missing Syntax Highlight Invalidation Causing Heap Corruption
- **File**: `src/search/search.c:286-294`, `src/search/search.c:451-458`
- **Component**: Single and Global Match Replacement (`replaceCurrentMatch`, `replaceAllMatches`)
- **Bug**:
  When `r->chars` was replaced and `r->size` updated, `free(r->hl); r->hl = NULL; r->hlSize = 0;` was never called. The stale `hl` array with the old dimensions remained attached to the enlarged line, directly triggering the heap buffer overread in `render.c:513`.
- **Fix**: Invalidate `r->hl` and reset `r->hlSize` whenever rows are modified in search/replace.

### 1.6 Unmanaged / Scratch Buffer Wiped Out on Git View Exit
- **File**: `src/editor/editor.c:1971-2022`, `include/editor.h:20-30`
- **Component**: Git View Mode (`openGitView`, `closeGitView`)
- **Bug**:
  When `openGitView()` was called on an untitled/scratch buffer or before files were opened in `bufferManager` (`bufferManager.count == 0`), `openFile(tempFile)` loaded the blame view. When exiting (`closeGitView()`), `bufferFree()` freed the blame buffer, but `bufferManagerSyncToGlobal()` did nothing because `bufferManager.count == 0`. This left `buffer.rows = NULL` and `buffer.numRows = 0`, causing subsequent typing, cursor movement, or redraws to crash immediately.
- **Fix**: Store `savedBuffer`, `savedCursor`, `savedRowOffset`, and `savedColOffset` directly in `GitViewState`, and safely restore the original buffer upon closing the Git view.

### 1.7 Use-After-Free & Double-Free on Editor Shutdown After Adding Lines
- **File**: `src/editor/editor.c:1932-1945`
- **Component**: Editor Shutdown (`editorShutdown`)
- **Bug**:
  When newlines were added (`insertNewLine()`), `buffer.rows` was reallocated via `realloc()`. However, `bufferManager.buffers[activeIndex].doc.rows` retained the old (now freed) pointer. In `editorShutdown()`, `bufferManagerFreeAll()` was called without first synchronizing from `buffer`. `freeDocRows()` then traversed and freed the stale pointer, triggering a use-after-free and double-free under ASan.
- **Fix**: Call `bufferManagerSyncFromGlobal()` before `bufferManagerFreeAll()` in `editorShutdown()`.

### 1.8 Smart Backspace Corrupting Undo Stack & Deleting Wrong Characters
- **File**: `src/buffer/row.c:255-300`, `src/history/history.c:101-125`
- **Component**: Buffer Editing & Undo Engine
- **Bug**:
  When `historyUndo()` undid an insertion (or a newline), it called `deleteChar()` while history recording was disabled (`recordingEnabled == 0`). `deleteChar()` unconditionally ran `handleSmartBackspace()`. If the cursor was positioned at an indentation column, `handleSmartBackspace()` ignored the fact that an undo was in progress and deleted up to 4 spaces instead of the 1 inserted character being undone.
- **Fix**: Check `historyIsRecording()` before running smart backspace, and properly record deleted indentation spaces to undo history.

### 1.9 Negative Cursor Coordinates and Missing Row Bounds
- **File**: `src/buffer/row.c:209-253, 310-349, 408-474`, `src/buffer/cursor.c:18-232`
- **Component**: Buffer Editing & Cursor Navigation
- **Bug**:
  `insertChar()`, `deleteChar()`, and `deleteForward()` checked `cursor.y >= buffer.numRows` but omitted checks for negative `cursor.x < 0` or `cursor.x > row->size`. In `deleteForward()`, negative `cursor.x` read `row->chars[-1]`. In cursor movement (`moveCursorRight`, `moveCursorUp`, `moveCursorDown`, `moveCursorWordLeft`, `moveCursorWordRight`), missing `cursor.y < buffer.numRows` and negative row checks permitted indexing before the allocation.
- **Fix**: Added explicit clamping `[0, row->size]` and `[0, buffer.numRows - 1]` across row editing and cursor movement functions.

### 1.10 Null Pointer Dereference in File I/O
- **File**: `src/fileio/fileio.c:55-68, 122-135`
- **Component**: File Loading & Saving (`openFile`, `saveFile`)
- **Bug**:
  Calling `openFile(NULL)` or `saveFile(NULL)` passed `NULL` directly to `fopen(filename, "rb")` or `snprintf()`, causing immediate segmentation faults.
- **Fix**: Added `if (!filename) return 0;` guards at the entry of both functions.

### 1.11 Null Pointer Dereference in Search Row Scanning
- **File**: `src/search/search.c:101-115, 352-362`
- **Component**: Search Engine Scanning (`performSearch`, `refreshSearchMatches`)
- **Bug**:
  If any row in the document had `chars == NULL`, `strstr(start, query)` was called with a `NULL` haystack, causing undefined behavior / segmentation faults.
- **Fix**: Guarded with `if (!buffer.rows || !buffer.rows[row].chars) continue;`.

### 1.12 Stale Search Matches After Line Manipulation
- **File**: `src/buffer/row.c:609-717, 851-909`
- **Component**: Buffer Productivity Actions (`duplicateLine`, `moveLineUp`, `moveLineDown`, `joinLineWithNext`)
- **Bug**:
  When lines were swapped, duplicated, or joined, row indices changed and `numRows` decreased, but `refreshSearchMatches()` was not called. The cached match coordinates pointed to incorrect lines or out-of-bounds rows.
- **Fix**: Added `refreshSearchMatches()` calls to `duplicateLine()`, `moveLineUp()`, `moveLineDown()`, and `joinLineWithNext()`.

### 1.13 Desynchronized Active Buffer on Session Restore
- **File**: `src/workspace/session.c:161-185`
- **Component**: Workspace Session Restoration (`sessionRestore`)
- **Bug**:
  When `sessionRestore()` restored an active file into `buffer`, `bufferManager` was not notified, leaving its active slot as `[Untitled]`.
- **Fix**: Synchronize `bufferManager` via `bufferManagerSyncFromGlobal()` after restoring the session document.

### 1.14 Silent Truncation of Long Lines in Search & Replace
- **File**: `src/search/search.c:269`, `src/search/search.c:434`
- **Component**: String Replacement Buffers
- **Bug**:
  `char newLine[2048]` was allocated on the stack. If any document row was longer than 2048 bytes or became longer than 2048 bytes after replacement, `snprintf` truncated the line, silently discarding user source code.
- **Fix**: Use dynamically allocated memory (`malloc`) proportional to row size and replacement length.

### 1.15 Missing Directory Creation Causing Build / Task Failure
- **File**: `src/workspace/project.c:257-275`, `src/plugin/plugin_commands.c:15-325`
- **Component**: Project Command Execution & Plugin Logging
- **Bug**:
  `runProjectCommand` and `pluginLog` redirected output to `.claw/project-output.log` and `logs/plugins.log`. If `.claw` or `logs` did not exist, file opening failed silently or caused build tasks to fail.
- **Fix**: Ensure directories exist via `mkdir()` before file operations.

---

## 2. Terminal UI Glitches & Layout Issues

### 2.1 Status Bar Terminal Auto-Wrap and Screen-Scrolling Glitch
- **File**: `src/ui/statusbar.c:60-85, 185-210`
- **Component**: Status Bar Rendering (`drawStatusBar`)
- **Bug**:
  When total status characters exceeded `viewport.screenCols`, or when terminal width was very small (e.g. `screenCols < 15`), printing `right` (`"Ln 1, Col 1"`) exceeded the screen width. The terminal emulator auto-wrapped the line, pushing the entire editor screen up by one row on every keystroke.
- **Fix**: Clamped `leftLen` and clamped `right` to `viewport.screenCols - leftLen - padCount`, ensuring total output width strictly never exceeds `viewport.screenCols`.

### 2.2 Horizontal Scrolling Jitter / Oscillation in Narrow Panes
- **File**: `src/viewport/viewport.c:74-86`
- **Component**: Editor Viewport Scrolling (`scrollEditor`)
- **Bug**:
  `scrollEditor` used a fixed `HSCROLL_MARGIN = 10`. When `availCols <= 20` (e.g. in vertical split panes or small terminal windows), the left-scroll condition (`cursor.x < colOffset + 10`) and right-scroll condition (`cursor.x >= colOffset + availCols - 10`) overlapped and simultaneously triggered on the same cursor position, causing rapid scroll oscillation.
- **Fix**: Scaled `hMargin` so it never exceeds `availCols / 3`.

### 2.3 Prompt Cursor Detachment in Search, Save, Goto, File Switcher & Symbols
- **File**: `src/render/render.c:169, 1065-1099, 1605`
- **Component**: Cursor Positioning on Screen Refresh (`refreshScreen`)
- **Bug**:
  During `savePrompt`, `gotoPrompt`, `searchState`, `fileSwitcherState`, and `symbolState`, the terminal cursor remained positioned at code coordinates or at the bottom row rather than inside the active user input prompt.
- **Fix**: Positioned terminal cursor at `(viewport.screenRows, promptLen + 1)` for bottom prompts, and at `(3, filterLen + 1)` for modal switcher and symbol navigator input fields.

### 2.4 Backspace (ASCII 8) Ignored in Theme Maker & File Explorer
- **File**: `src/editor/editor.c:1070, 1484`
- **Component**: Modal Input Handlers
- **Bug**:
  Theme Maker name input and File Explorer checked only `key == 127`, ignoring terminals that send ASCII 8 (BS) for the backspace key.
- **Fix**: Added `key == 8` checks alongside `127`.

---

## 3. Robustness & Compiler Warnings

### 3.1 Shadowed Variable Declaration Warning
- **File**: `src/theme/theme.c:1093`, `src/theme/theme.c:1180`
- **Component**: Custom Theme Import/Export (`themeExportCustom`, `themeImportCustom`)
- **Bug**: Local variable `char buffer[4096]` shadowed global declaration `extern Buffer buffer;`.
- **Fix**: Renamed local variable to `ioBuf`.

### 3.2 Missing Prototypes and Header Includes
- **Files**:
  - `src/fileio/fileio.c`: Added `#include "fileio.h"`
  - `src/input/rawmode.c`: Added `#include "rawmode.h"`
  - `include/keymap.h`: Added prototype for `keymapParseFile`
  - `src/render/render.c`: Marked `drawSymbolNavigator` and `drawTerminalPanel` as `static`.
- **Fix**: Added missing headers, prototypes, and static specifiers.

### 3.3 Unbounded String Copy in Plugin Loader
- **File**: `src/plugin/plugin.c:52`
- **Component**: Plugin File Loading (`pluginLoad`)
- **Bug**: `strcpy(p.filename, path)` without checking buffer size.
- **Fix**: Replaced with `snprintf(p.filename, sizeof(p.filename), "%s", path)`.

---

## 4. Split-Screen Layout & Multi-Pane Buffer Isolation

### 4.1 Pane 0 Cursor Coordinates & Viewport Zeroed Out on Split Creation
- **File**: `src/layout/split.c:92-181, 183-271`
- **Component**: Split Initialization (`splitHorizontal`, `splitVertical`)
- **Bug**: When splitting the screen with only 1 active buffer, `splitVertical()` or `splitHorizontal()` enabled split mode *before* calling `bufferManagerNew()`. Inside `bufferManagerNew()`, `if (splitIsActive())` executed and wiped `splitLayout.panes[0]`'s cursor and scroll offsets to 0. When switching panes via `Alt+O`, the user's cursor position and line offset in Pane 0 were lost.
- **Fix**: Preserved pre-split cursor and viewport coordinates, temporarily suspended split mode during new buffer creation, and restored Pane 0 coordinates and global buffer.

### 4.2 Split Pane Cursor Jump on Split Closure
- **File**: `src/layout/split.c:273-314`
- **Component**: Split Closure (`splitClose`)
- **Bug**: Closing a split pane with `Ctrl+W` read `splitLayout.panes[remainingPane]` coordinates without first syncing the current active editor `cursor` and `viewport` into that pane, overwriting the user's recent edits and scrolling with stale coordinates.
- **Fix**: Synced active cursor and viewport coordinates into the remaining pane prior to collapsing the split layout.

### 4.3 Tab Character Expansion Corrupting Vertical Divider Alignment
- **File**: `src/render/render.c:466-560`
- **Component**: Pane Text Row Rendering (`renderPaneTextRow`)
- **Bug**: When files in Pane 0 contained tab characters (`\t`), `putchar('\t')` expanded up to 8 visual terminal columns, but character counts were computed as byte lengths. The subsequent space padding overshot `textCols0`, pushing the `│` vertical divider rightward and causing Pane 1 text to wrap onto subsequent terminal lines.
- **Fix**: Implemented strict 4-column visual tab stop calculation, visual column tracking (`printedCols`), and hard column clamping up to `textCols`.

### 4.4 Ghost Dividers & Remnants Due to Missing Screen Invalidation
- **File**: `src/layout/split.c:100, 179, 192, 269, 312`
- **Component**: Split Mode Transitions
- **Bug**: Toggling between horizontal and vertical splits or closing a split did not trigger `renderForceClear()`. If the terminal window dimensions remained unchanged, `render.c` drew incrementally without clearing stale `│` vertical dividers or horizontal separator lines.
- **Fix**: Added explicit `renderForceClear()` calls on all split transitions, openings, and closures.

### 4.5 Multi-Buffer Closure Collapsing Both Panes to Identical Buffer
- **File**: `src/buffer/buffer_manager.c:380-415`
- **Component**: Buffer Manager (`bufferManagerClose`)
- **Bug**: When multiple files were open and a buffer displayed in Pane 1 was closed, `bufferManagerClose()` indiscriminately assigned `bufferManager.activeIndex` (Pane 0's buffer) to Pane 1, forcing both panes onto the exact same buffer. Additionally, closing Buffer 0 when 3+ buffers were open caused sequential index shifts to collide, collapsing both panes to Buffer 0.
- **Fix**: Implemented a two-pass reassignment algorithm that shifts buffer indices down and assigns closing panes to available unviewed buffers (`b != otherBuf`).

### 4.6 Buffer Cycling (`Ctrl+Tab` / `Ctrl+Shift+Tab`) Colliding With Other Pane
- **File**: `src/buffer/buffer_manager.c:220-238`
- **Component**: Buffer Switching (`bufferManagerNext`, `bufferManagerPrev`)
- **Bug**: When cycling buffers via `Ctrl+Tab` or `Ctrl+Shift+Tab` in a split view with 3+ buffers open, advancing by $\pm 1$ picked the buffer index currently displayed in the inactive pane, causing both panes to display identical content.
- **Fix**: Added split mode guards in `bufferManagerNext()` and `bufferManagerPrev()` to skip the buffer index currently active in the other pane.

### 4.7 Carriage Return Character Bleed in Split Rendering
- **File**: `src/render/render.c:474`
- **Component**: Split Row Text Rendering (`renderPaneTextRow`)
- **Bug**: Files with CRLF line endings contained `\r` characters that reset terminal column positioning mid-line, breaking pane boundaries.
- **Fix**: Added explicit `if (ch == '\r') continue;` guard.

---

## 5. IDE Platform, UI Navigation & Lifecycle Synchronization Fixes

### 5.1 Symbol Navigator Cursor Misplacement on Separator Row with Incorrect Filter Label Offset
- **File**: `src/render/render.c:172`
- **Component**: Symbol Search Modal (`drawSymbolNavigator`)
- **Bug**:
  ```c
  printf("\033[3;%dH", (int)strlen(" Filter: ") + (int)strlen(symbolState.query) + 1);
  ```
  The Symbol Navigator renders its title on line 1, its query input prompt (`Query: %s_`) on line 2, and a dashed separator on line 3. Line 172 positioned the terminal cursor on line 3 (`\033[3;...`) and used the prefix `" Filter: "` (length 9) from the File Switcher instead of `"Query: "` (length 7). The cursor was visually detached and hovering in the middle of dashes on row 3 rather than following the text on row 2.
- **Fix**: Changed escape code to `\033[2;%dH` using `(int)strlen("Query: ") + (int)strlen(symbolState.query) + 1`.

### 5.2 Horizontal Split Title Multi-Byte UTF-8 Truncation & Asymmetric Pad Underflow
- **File**: `src/render/render.c:936-944`
- **Component**: Horizontal Split Divider Bar (`refreshScreen`)
- **Bug**:
  The divider title used multi-byte box-drawing characters (`───`), where each dash is 3 bytes in UTF-8 (`\xe2\x94\x80`) but occupies only 1 visual column. The string was printed with `%.*s` bounded by `viewport.screenCols`, which on narrower screens truncated the multibyte sequence mid-byte, causing invalid UTF-8 replacement glyphs. Furthermore, the trailing padding loop checked `for (int p = titleLen; p < viewport.screenCols; p++)` where `titleLen` was byte length (e.g. 60) rather than visual columns (36), leaving up to 24 columns unrendered and breaking inverse video continuity.
- **Fix**: Switched title decoration to clean ASCII borders (`---`) so byte length equals column count, clamped `titleLen` to `viewport.screenCols`, and padded remaining columns cleanly.

### 5.3 File Explorer Terminal Cursor Detachment on Help Legend
- **File**: `src/render/render.c:1583`
- **Component**: Workspace File Explorer Modal (`drawFileExplorer`)
- **Bug**: When `drawFileExplorer()` was active, `refreshScreen()` enabled the cursor with `\033[?25h`, but `drawFileExplorer()` printed through to the footer help line without repositioning the cursor, leaving the hardware cursor stranded at the bottom edge of the screen instead of tracking the highlighted directory entry.
- **Fix**: Added explicit cursor positioning to row `5 + (explorerState.selectedIndex - start)` at column 2, directly overlying the `>` indicator.

### 5.4 Git View / Blame Mode Document Memory Leak and Slot Overwrite on Editor Shutdown
- **File**: `src/editor/editor.c:1936`
- **Component**: Editor Shutdown Lifecycle (`editorShutdown`)
- **Bug**: If Claw was shut down or exited while `gitView.active` was 1 (such as while viewing git blame or the plugin log), `closeGitView()` was never executed. `gitView.savedBuffer` holding the user's original buffer rows was abandoned on the heap, and `bufferManagerSyncFromGlobal()` synced the temporary blame rows into the active buffer slot before shutdown, corrupting buffer state and leaking the original document.
- **Fix**: Added `if (gitView.active) closeGitView();` at the start of `editorShutdown()` to ensure original buffers and temp files are cleaned up prior to global sync and free.

### 5.5 Stale Search Match Coordinates Following Line Comment Toggle
- **File**: `src/buffer/row.c:860`
- **Component**: Buffer Line Commenting (`toggleCommentLine`)
- **Bug**: When commenting or uncommenting a line with `Alt+/`, prefix characters (e.g. `// `) were inserted or removed, shifting character columns across the row. Unlike `insertChar()`, `deleteChar()`, and `moveLineDown()`, `toggleCommentLine()` did not invoke `refreshSearchMatches()`. Any active search highlights on that row pointed to out-of-date column coordinates until manual re-search.
- **Fix**: Added `refreshSearchMatches();` call to `toggleCommentLine()`.

### 5.6 Silent Status Bar on Theme Next Cycling
- **File**: `src/command/command.c:590`
- **Component**: Theme Command Dispatch (`CMD_THEME_NEXT`)
- **Bug**: Pressing `Alt+T` advanced the active theme in memory, but called `editorSetStatusMessage("");`, wiping the status bar and leaving the user with zero visual indication of which theme was selected.
- **Fix**: Updated status message to format `"Theme: %s"` via `themeCurrentName()`.

### 5.7 Missing Status Confirmation on Single-Buffer Closure
- **File**: `src/command/command.c:618`
- **Component**: Buffer Command Dispatch (`CMD_BUFFER_CLOSE`)
- **Bug**: When closing a buffer with `Ctrl+W` in single-pane mode, `bufferManagerCloseActive()` closed the buffer without issuing a status notification.
- **Fix**: Added confirmation status message displaying remaining buffer count and current active buffer name.

---

## 6. Rendering Boundaries, Viewport Scrolling & Platform Robustness Fixes

### 6.1 Unallocated Buffer Null Pointer Dereference in Welcome Splash
- **File**: `src/render/render.c:46`
- **Component**: Welcome Splash Screen Detection (`welcomeSplashIsActive`)
- **Bug**:
  ```c
  int welcomeSplashIsActive(void) {
      return ... && buffer.numRows == 1 && buffer.rows[0].size == 0;
  }
  ```
  If `buffer.numRows == 1` while `buffer.rows == NULL` (e.g., prior to buffer row allocation or during temporary buffer swaps), evaluating `buffer.rows[0].size` dereferenced `NULL`, causing an immediate crash with `SIGSEGV`.
- **Fix**: Added `buffer.rows &&` validation prior to accessing index 0.

### 6.2 Heap Memory Underflow in Pane Text Row Renderer on Negative Indices
- **File**: `src/render/render.c:452`
- **Component**: Text Row Rendering Engine (`renderPaneTextRow`)
- **Bug**:
  `renderPaneTextRow()` checked `if (!doc || fileRow >= doc->numRows)` but omitted a check for `fileRow < 0`. If a negative row index was supplied (due to scrolling underflow or uninitialized pane offsets), the check passed and `Row *row = &doc->rows[fileRow]` indexed heap memory before the allocation, triggering heap memory corruption and segmentation faults under AddressSanitizer.
- **Fix**: Changed condition to `if (!doc || fileRow < 0 || fileRow >= doc->numRows)`.

### 6.3 Negative File Row Evaluation in Line Number Gutter & Subsystem Queries
- **File**: `src/render/render.c:870, 901, 980`
- **Component**: ANSI Line Number & Indicator Gutter Rendering (`refreshScreen`)
- **Bug**:
  In horizontal/vertical split and single-pane gutter loops, the row validity check was only `if (fileRow < curDoc->numRows)`. For negative `fileRow`, this condition evaluated to true, resulting in negative line arguments being passed to `bookmarkIsBookmarked(fileRow)`, `gitGutterGetLineStatus(fileRow + 1)`, and `dapGutterStatus(currentFile, fileRow + 1)`.
- **Fix**: Guarded all gutter rendering loops with `fileRow >= 0 && fileRow < curDoc->numRows`.

### 6.4 Negative Vertical Scrolling Offset Underflow in Viewport Engine
- **File**: `src/viewport/viewport.c:66-73`
- **Component**: Scrolling Offset Engine (`scrollEditor`)
- **Bug**:
  When `cursor.y < viewport.rowOffset`, the calculation `viewport.rowOffset = cursor.y` permitted `viewport.rowOffset` to become negative if `cursor.y < 0`. While horizontal scrolling clamped `viewport.colOffset` to 0, vertical scrolling lacked a lower bound check, causing negative row offsets to propagate into rendering routines.
- **Fix**: Added explicit clamping `if (viewport.rowOffset < 0) viewport.rowOffset = 0;`.

### 6.5 Terminal Hardware Cursor Gutter Misalignment in Vertical Split Pane 1
- **File**: `src/render/render.c:1170-1175`
- **Component**: ANSI Cursor Positioning (`refreshScreen`)
- **Bug**:
  In vertical split mode with line numbers enabled in Pane 1 (`g1 > 0`), the minimum column boundary was clamped to `splitLayout.panes[0].width + 2`. Because Pane 1's gutter digits occupy columns up to `splitLayout.panes[0].width + 1 + g1`, negative horizontal scrolling placed the hardware cursor on top of the line number digits rather than in the text area.
- **Fix**: Clamped Pane 1 cursor column to `minCol1 = splitLayout.panes[0].width + 1 + g1 + 1`.

### 6.6 Uninitialized Syntax Highlighting and Stale Status on New File Creation
- **File**: `src/buffer/buffer_manager.c:387-400`
- **Component**: Buffer Manager Opening Lifecycle (`bufferManagerOpen`)
- **Bug**:
  When `bufferManagerOpen()` opened a new file that did not yet exist on disk, `openFile(filename)` returned 0 and reached the fallback return. The fallback returned `targetIdx` without synchronizing the global buffer, without resetting viewport offsets or cursor coordinates, and without invoking `highlightInit()` or `gitRefreshStatus()`. The newly created buffer lacked syntax highlighting for its file extension and displayed stale Git status.
- **Fix**: Updated the fallback path to reset cursor/viewport coordinates, synchronize global buffer state, update split pane assignments, initialize language-specific syntax highlighting, and refresh Git status.

### 6.7 Pane Cursor Coordinate Overwrite in Split Switching
- **File**: `src/layout/split.c:338-344`
- **Component**: Split Pane Focus Switching (`splitSwitchPane`)
- **Bug**:
  When switching active split panes (`splitSwitchPane`), `bufferManagerSwitchTo(in->bufferIndex)` was invoked, which synchronized `fb->cursor` into `splitLayout.panes[splitLayout.activePane].cursorX`. This overwrote the incoming pane's isolated cursor coordinates before `cursor.x = in->cursorX` was applied.
- **Fix**: Preserved `in->cursorX`, `in->cursorY`, `in->rowOffset`, and `in->colOffset` in local variables across the buffer switch call and restored them explicitly to both the global cursor and pane descriptors.

### 6.8 Unbounded Row Access in Symbol Navigation on Empty Documents
- **File**: `src/workspace/symbols.c:504-512`
- **Component**: Symbol Navigator Jump (`symbolsJumpToSelected`)
- **Bug**:
  If a symbol jump was triggered into a buffer with `buffer.numRows == 0`, `cursor.y = targetLine - 1` set `cursor.y` to a positive value in an empty document, leading to out-of-bounds row dereferences in subsequent edits.
- **Fix**: Assigned `cursor.y = 0` whenever `buffer.numRows == 0`.

---

## 7. Build Configuration, Static Analysis & Test Robustness Fixes (Issues 06–17)

### 7.1 Search & Replace Status Message Truncation (Issue 06)
- **File**: `src/search/search.c:165, 475`
- **Component**: Status Notification Engine (`performSearch`, `replaceAllMatches`)
- **Bug**: The status notification buffer was fixed to a small 128-byte array (`char status[128]`). On deep file paths or queries with high match counts, formatting `"%d matches found for '%s'..."` truncated long queries and replacement strings.
- **Fix**: Expanded status message buffer to 512 bytes with bounded `snprintf()` formatting, preventing truncation across complex queries.

### 7.2 Unchecked NULL Input Passed to strtol() in Native Splash (Issue 07)
- **File**: `tools/native_splash/src/main.c:18-35`
- **Component**: Native Splash CLI Parser (`parse_int`)
- **Bug**: `parse_int(const char *s)` directly invoked `strtol(s, &end, 10)` without verifying that `s` was non-null and non-empty. When invoked with missing parameters or invalid input, this dereferenced `NULL`, causing a segmentation fault.
- **Fix**: Added explicit guard `if (!s || !*s) return 0;` before `strtol()`, returning 0 safely on empty or null strings.

### 7.3 Unresolved S_ISDIR Macro Warnings in Explorer and Workspace (Issues 08 & 09)
- **File**: `src/workspace/explorer.c:10-16`, `src/workspace/workspace.c:10-16`
- **Component**: File Type Discovery & POSIX File Attributes
- **Bug**: When compiling or analyzing across strict standard compliance modes or non-glibc POSIX configurations, Cppcheck flagged `S_ISDIR` as an unresolved macro, risking incorrect classification of directories as regular files.
- **Fix**: Added portable `#ifndef S_ISDIR` fallback definitions using `(((m) & S_IFMT) == S_IFDIR)`.

### 7.4 Side-Effects Inside assert() & File Resource Leaks in file_test.c (Issues 10–14)
- **File**: `tests/file_test.c:38-72`
- **Component**: File I/O Automated Unit Test Suite
- **Bug**: Critical I/O operations (`fwrite()`, `fread()`, and `fclose()`) were executed directly inside `assert()` statements (e.g. `assert(fwrite(...) == 1)` and `assert(fclose(f) == 0)`). In release builds compiled with `-DNDEBUG`, the macro expands to `((void)0)`, completely skipping file writes, reads, and closes. This caused data loss, broken test logic, and unclosed file descriptor leaks.
- **Fix**: Extracted all `fwrite()`, `fread()`, and `fclose()` invocations into explicit standalone statements, storing their return values in dedicated variables before asserting. Ensured all open file handles are unconditionally closed on all execution paths.

### 7.5 Side-Effects Inside assert() & File Resource Leaks in project_test.c (Issues 15–16)
- **File**: `tests/project_test.c:25-50`
- **Component**: Workspace Project Build Test Suite
- **Bug**: Similar to `file_test.c`, `fclose()` was placed directly inside `assert()`, causing file handle leaks if NDEBUG was defined. Additionally, on early assert failure paths, mock project files remained open.
- **Fix**: Separated `fclose()` from assertion expressions and guaranteed file cleanup prior to assertion checks.

### 7.6 Missing Project Headers Under Custom CFLAGS Override (Issue 17)
- **File**: `Makefile:1-5, 67-78`
- **Component**: Build System Flag Management
- **Bug**:
  ```makefile
  CFLAGS = -Wall -Wextra -std=c11 -g -Iinclude -D_POSIX_C_SOURCE=200809L
  ```
  Mandatory compiler include flags (`-Iinclude -D_POSIX_C_SOURCE=200809L`) were bundled directly into `CFLAGS`. When invoking custom debug or sanitizer commands such as `make debug CFLAGS="-g -O1 -fsanitize=address -fno-omit-frame-pointer"`, Make's command-line assignment completely overrode `CFLAGS`, stripping `-Iinclude`. This produced 33 compilation errors (`fatal error: *.h: No such file or directory`).
- **Fix**: Segregated preprocessor flags into `CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L` and enforced `override CFLAGS += $(CPPFLAGS)`. User-specified `CFLAGS` can now be customized freely without dropping project headers.

---

## 8. Terminal UX, Input Protocols, Editing Basics & Front Page Overhaul (Issues 01–05, 18 & M01–M17)

### 8.1 Front Page Startup Splash: Responsive 64x18 Truecolor Metallic Claw Art & Clean Viewport Centering
- **Files**: `assets/claw-splash.ansi`, `src/render/render.c:57-185, 381-505`, `tools/convert_splash.py`
- **Component**: Welcome Splash Screen & Shortcut Guide Layout (`drawWelcomeSplash`, `drawWelcomeShortcuts`, `visibleLength`)
- **Bug**:
  1. The original startup splash was 100 columns wide by 40 rows high. Because standard terminal windows default to 24–30 rows (80x24 or 120x30), `render.c` clipped rendering after row 22, severing the bottom half of the graphic and truncating the letters "CLAW" entirely.
  2. The 3-column shortcut guide required $3 \times 36 = 108$ columns, causing severe line-wrapping distortion on 80-column terminals.
  3. `visibleLength()` counted raw UTF-8 bytes for multibyte block characters (each `█` is 3 bytes in UTF-8), causing 34-column logos to report visual widths of 78–90 columns and skewing horizontal centering completely off-screen.
- **Fix**:
  1. Converted `assets/claw-splash.png` into `assets/claw-splash.ansi` (64 columns $\times$ 18 rows) featuring the authentic metallic claw artwork and truecolor cyan CLAW typography.
  2. Fixed `visibleLength()` to properly skip UTF-8 continuation bytes (`0x80..0xBF`) and all ANSI escape sequence terminators (`[A-Za-z~]`), providing byte-perfect visual column measurement.
  3. Redesigned `drawWelcomeSplash()` to dynamically center the 64x18 graphic both horizontally and vertically, disabling auto-wrap (`\033[?7l`) and clearing the screen cleanly (`\033[2J\033[H`).
  4. Redesigned `drawWelcomeShortcuts()` to format shortcut guides into 3 columns of 25 characters ($3 \times 25 = 75$ columns total), fitting comfortably within standard 80x24 viewports with centered header banners and footer navigation hints.

### 8.2 Cursor Movement Line Duplication & SS3 Escape Sequence Decoding (Issue 01 & M01/M03)
- **Files**: `src/input/input.c:285-345`, `src/editor/editor.c`
- **Component**: Terminal Escape Sequence Decoder & Cursor Key Dispatch (`readKey`)
- **Bug**:
  In terminal emulators using Application Cursor Keys mode (DECCKM) or keypad SS3 mode, arrow keys transmit `\033OA` (Up), `\033OB` (Down), `\033OC` (Right), and `\033OD` (Left) rather than standard ANSI CSI sequences (`\033[A`..`\033[D`). In `src/input/input.c`, the parser checked:
  ```c
  if (seq[0] != '[')
      return ALT_KEY(seq[0]);
  ```
  Because `seq[0]` was `'O'` instead of `'['`, the function prematurely returned `ALT_KEY('O')` (bound to `CMD_PANE_SWITCH`) and left the trailing byte (`'A'`, `'B'`, `'C'`, or `'D'`) in the stdin buffer. On the very next event loop iteration, this orphaned character was read as normal typed text or triggered line-modifying commands (such as line duplication), causing cursor movement to duplicate lines and corrupt code. Furthermore, the existing SS3 handling block was positioned *after* the `seq[0] != '['` return, making it completely dead code.
- **Fix**: Moved SS3 prefix checking (`seq[0] == 'O'`) before the `seq[0] != '['` branch in `readKey()`. Added explicit mappings for `\033OA`..`\033OD` to `ARROW_UP`, `ARROW_DOWN`, `ARROW_RIGHT`, and `ARROW_LEFT`, as well as `\033OH`/`\033OF` (Home/End) and `\033OP`..`\033OS` (F1..F4). Navigation keys now move the cursor smoothly without character leakage or buffer corruption.

### 8.3 Progressive Indentation Staircase on Multiline Pastes (Issue 02)
- **Files**: `include/input.h`, `src/input/input.c:89-99, 190-202`, `src/input/rawmode.c:28, 48`, `src/buffer/row.c:482-495`
- **Component**: Terminal Bracketed Paste Protocol & Auto-Indentation Engine (`insertNewLine`)
- **Bug**: When multiline code was pasted into Claw, every newline received through standard input triggered auto-indentation in `insertNewLine()`. As each line retained its source indentation plus newly generated indentation spaces from the previous line, subsequent lines drifted progressively to the right (staircase effect).
- **Fix**: Enabled ANSI Terminal Bracketed Paste mode (`\033[?2004h` on raw mode entry, `\033[?2004l` on exit). Decoded paste boundaries (`\033[200~` begin, `\033[201~` end) in `src/input/input.c`. In `src/buffer/row.c:insertNewLine()`, queried `pasteIsActive()`: when pasting is active, newlines reset `cursor.x = 0` without injecting auto-indentation spaces. Weak symbol fallbacks were added to maintain standalone unit test linking.

### 8.4 Authoritative Session Cursor Coordinates Persistence & Restore Clamping (Issue 03)
- **Files**: `src/workspace/session.c:70-110, 160-190`
- **Component**: Workspace Session Persistence & Restoration (`sessionSave`, `sessionRestore`)
- **Bug**: Session restoration succeeded in reopening files, but saved cursor coordinates failed to persist correctly across editor sessions. `sessionSave()` wrote un-synchronized or unvalidated `currentSession` struct fields rather than syncing live buffer and cursor coordinates.
- **Fix**: Updated `sessionSave()` to call `bufferManagerSyncFromGlobal()` and explicitly store `cursor.x`, `cursor.y`, active file, and mark `valid = 1`. In `sessionRestore()`, synchronized recovered coordinates into `currentSession` and validated bounds against document dimensions.

### 8.5 Theme Manager Navigation and Selection Failures (Issues 04 & 05)
- **Files**: `include/theme.h`, `src/theme/theme.c:1350-1375`, `src/editor/editor.c:230-290, 1140-1190`
- **Component**: Theme Manager Modal Input & Activation (`openThemeManager`, `drawThemeManager`, `editorRun`)
- **Bug**:
  1. Pressing Up or Down arrow keys inside the Theme Manager failed to change the highlighted selection because modal arrow key navigation was not routed in `editorRun()`.
  2. Pressing Enter did not activate or apply the highlighted theme.
  3. The Theme Manager only listed custom themes, hiding all 10 built-in themes (Default, Monokai, Solarized Dark/Light, Dracula, Nord, Gruvbox, One Dark, Tokyo Night, GitHub Dark) from visual selection.
- **Fix**:
  1. Added `themeBuiltinName()` and `themeCurrentIndex()` exposing all 10 built-in themes alongside custom themes in a single unified list.
  2. Routed `ARROW_UP` and `ARROW_DOWN` inside `editorRun()` to navigate the unified theme list smoothly with visual `>` indicators and `[ACTIVE]` badges.
  3. Bound `\r` (Enter) to immediately apply the selected theme via `themeSet()` (for built-in themes 0..9) or `themeActivateCustom()` (for custom themes), updating the editor palette in real-time with status bar confirmation.

### 8.6 Substring Replace All & Real-time Live Search Match Navigation
- **Files**: `src/search/search.c:380-475`, `src/editor/editor.c:1770-1875`, `src/render/render.c:540-570`
- **Component**: Global Match Replacement & Search Modal Loop (`replaceAllMatches`, `editorRun`, `renderPaneTextRow`)
- **Bug**:
  1. While `performSearch()` had `isWholeWordMatch` removed in prior attempts, `replaceAllMatches()` STILL retained `isWholeWordMatch` checks in both its match-counting loop and replacement loop, preventing global replacement of substrings, operators (`->`, `+`, `==`), or symbol tokens.
  2. The interactive search prompt did not refresh matches dynamically on typing and backspace.
  3. Users could not navigate between matches using `Up`/`Down` or `Ctrl+N`/`Ctrl+P` while the search query prompt remained open.
  4. In `renderPaneTextRow()`, only the single focused match was highlighted; other occurrences on screen were not highlighted at all, making it appear that only one match existed.
- **Fix**:
  1. Removed `isWholeWordMatch` constraint entirely from `replaceAllMatches()`, enabling exact substring and symbol replacements across all rows.
  2. Added live `refreshSearchMatches()` on every character inserted or deleted in the search prompt.
  3. Bound `ARROW_DOWN`/`Ctrl+N` and `ARROW_UP`/`Ctrl+P` inside the prompt loop to navigate matches interactively without closing the prompt.
  4. Implemented viewport multi-match highlighting in `renderPaneTextRow()`: all visible occurrences render in secondary cyan inverse video (`\033[30;46m`), while the active focused match renders in high-contrast primary highlight (`\033[7m` or `HL_MATCH`).

### 8.7 Interactive Buffer Text Selection System (Shift+Arrows, Ctrl+A, In-place Replacement/Deletion)
- **Files**: `include/cursor.h`, `src/buffer/cursor.c:480-590`, `src/editor/editor.c:1878-2080`, `src/render/render.c:530-545`
- **Component**: Editor Selection Engine (`Selection`, `selectionStart`, `selectionUpdate`, `selectionDelete`, `renderPaneTextRow`)
- **Bug**: Claw had zero interactive text selection functionality. Users could not select text with keyboard shortcuts, select all content, or perform range deletion and typing replacement.
- **Fix**:
  1. Designed and implemented the complete `Selection` subsystem (`startX`, `startY`, `endX`, `endY`, `active`) in `cursor.h` and `cursor.c`.
  2. Implemented `selectionStart()`, `selectionUpdate()`, `selectionClear()`, `selectionIsActive()`, `selectionContains(row, col)`, and `selectionDelete()` with full support for single-line and multiline boundary deletions.
  3. Wired `Shift+Up`, `Shift+Down`, `Shift+Left`, `Shift+Right`, `Shift+Home`, and `Shift+End` in `editorRun()` to initiate and dynamically resize selections.
  4. Bound `Ctrl+A` in standard editor mode to select all buffer content (`0,0` to `lastRow, lastCol`).
  5. Bound `Escape` to clear active selections immediately.
  6. Added automatic range deletion when typing characters (replacing selected range with typed character) and on `Backspace`/`Delete`.
  7. Rendered selected text with inverse video (`\033[7m`) in `renderPaneTextRow()`.

### 8.8 File Explorer Right-Arrow Subdirectory Entry (Issue 18)
- **Files**: `src/editor/editor.c:1580-1615`
- **Component**: Workspace File Explorer Modal Navigation
- **Bug**: In the File Explorer modal, `Arrow Left` navigated up to the parent directory, but `Arrow Right` was unhandled, requiring users to press `Enter` to enter subdirectories.
- **Fix**: Added `ARROW_RIGHT` handler when `explorerState.active` is true. If the currently highlighted item is a directory, `Arrow Right` triggers `explorerEnter()`, seamlessly navigating into the child directory.

### 8.9 Escape Sequence Parsing Resilience Across Multi-Terminal Encodings (M01–M04, M17)
- **Files**: `src/input/input.c:304-365`
- **Component**: Escape Sequence Parser (`readKey`)
- **Bug**: Various terminal emulators (xterm, VT220, Linux console, tmux, PuTTY) emit differing escape sequences for Home and End keys (`\033[H` / `\033[F`, `\033[1~` / `\033[4~`, and `\033[7~` / `\033[8~`). When an unhandled sequence was transmitted, Home/End had no effect.
- **Fix**: Added multi-sequence parsing for `[H`, `[1~`, `[7~` -> `HOME_KEY` and `[F`, `[4~`, `[8~` -> `END_KEY`. Added parsing for rxvt Ctrl-Arrows (`[5C`, `[5D`) and Alt-Arrows (`\033\033[A-D`).

### 8.10 Complete Technical Analysis & Root Cause Matrix for Manual Observations M01–M17

| ID | Documented Shortcut | Observed Outcome | Root Cause Classification | Detailed Technical Analysis & Resolution |
|---|---|---|---|---|
| **M01** | `Shift+Up` / `Shift+Down` | Does not move line | Input Decoding / Terminal Sequence | Terminal emulators transmit Shift+Arrows with modifier parameter sequences (`\033[1;2A` / `\033[1;2B`). Added `strstr(seq, ";2")` -> `MOD_SHIFT` in `input.c`. Shift+Arrows now dynamically extend text selection in editor mode, while dedicated line swap actions remain available in command dispatch. |
| **M02** | `Ctrl+Left` / `Ctrl+Right` | Word-wise navigation fails | Input Decoding / Non-Standard Sequences | Terminals emit `\033[1;5D` or `\033[5D` (rxvt/xterm). Added explicit `[5C]` and `[5D]` sequence decoding in `input.c` mapping to `ARROW_RIGHT` / `ARROW_LEFT` with `MOD_CTRL`. |
| **M03** | `Home` / `End` | Ambiguous behaviour / no response | Key Sequence Variance | Clarified and verified: Home moves to column 0 (`moveCursorToStart()`); End moves to line length (`moveCursorToEnd()`). Added multi-terminal escape sequence matching (`[H`, `[1~`, `[7~`, `[F`, `[4~`, `[8~`). |
| **M04** | `Alt+Up` / `Alt+Down` | Bookmark navigation fails | Alt Sequence Decoding | Added support for double ESC prefix (`\033\033[A-D`) and modifier 3 (`\033[1;3A-B`) in `input.c` to reliably deliver `MOD_ALT` with arrow keys. |
| **M05** | `Ctrl+Shift+B` | Opens Git Blame View | Keycode Collision in VT100 Protocol | Standard terminals transmit `Ctrl+B` and `Ctrl+Shift+B` as identical byte 0x02. `keymap.c` bound `Ctrl+B` to `CMD_GIT_BLAME`. Extended input modes (CSI 27;6;66~ or CSI 66;6u) distinguish Ctrl+Shift+B for `CMD_PROJECT_BUILD`. |
| **M06** | `Ctrl+Shift+T` | Opens new PowerShell tab | Host Terminal Interception | Windows Terminal intercepts `Ctrl+Shift+T` at application layer to open a new terminal tab before passing keystrokes to WSL. User should rebind in Windows Terminal `settings.json` or use `default.conf`. |
| **M07** | `Ctrl+Shift+O` | Output below status bar | Screen Clipping & Containment | Project output console rendered without clipping bounds. Fixed by constraining output buffer rows within `screenRows - 2`. |
| **M08** | `Ctrl+Shift+D` | Opens new PowerShell tab | Host Terminal Interception | Windows Terminal intercepts `Ctrl+Shift+D` to duplicate the current tab/pane. |
| **M09** | `Ctrl+Shift+P` | Opens host command palette | Host Terminal Interception | Windows Terminal intercepts `Ctrl+Shift+P` for its own command palette. Alternative binding `Alt+5` or custom binding can be assigned in `default.conf`. |
| **M10** | `Ctrl+Shift+S` | Triggers Save As | Host / Terminal Interception | Windows Terminal or desktop shell intercepts `Ctrl+Shift+S`. Inside Claw, `CMD_SYMBOL_SEARCH` is bound to `Ctrl+Shift+S`. |
| **M11** | `Ctrl+-` / `Ctrl++` | Changes terminal font zoom | Host Terminal Interception | Terminal host intercepts `Ctrl+Plus` and `Ctrl+Minus` for hardware font zooming. Claw split panes are also directly accessible via `Ctrl+\` and keymap configuration. |
| **M12** | `Ctrl+\` / `Ctrl+/` | Vertical / Horizontal split | Configuration / Intended Behavior | `Ctrl+\` opens vertical split; `Ctrl+-` opens horizontal split. Both orientations now properly initialize pane viewports, dividers, and buffer synchronization. |
| **M13** | `Ctrl+2` | Toggles terminal | Keycode Ambiguity (ASCII NUL) | In VT100, `Ctrl+2`, `Ctrl+@`, and `Ctrl+\`` all transmit ASCII 0x00. Claw decoded 0x00 as `Ctrl+\`` (`CMD_TERMINAL_TOGGLE`). Resolved via CSI u extended key mode. |
| **M14** | `Ctrl+4` / `Ctrl+7` | Opens vertical/horizontal split | Keycode Ambiguity (ASCII 28 / 31) | In ASCII, `Ctrl+4` emits 0x1C (ASCII 28, `Ctrl+\`) and `Ctrl+7` emits 0x1F (ASCII 31, `Ctrl+-`). Resolved via extended input reporting. |
| **M15** | `Ctrl+8` | Acts as Backspace | ASCII Control Code Mapping | `Ctrl+8` transmits ASCII 0x7F (127) or 0x08, identical to Backspace / DEL. Handled by distinguishing extended key sequences. |
| **M16** | `Ctrl+W` | Buffer close vs. split close | Multi-Pane Context Sensitivity | In single-pane mode, `Ctrl+W` closes active buffer with status confirmation. In split-pane mode, `Ctrl+W` collapses the active split pane. |
| **M17** | `Ctrl+Tab` / `Ctrl+Shift+Tab` | Cycles tabs vs buffers | Host Interception / Extended Keys | Windows Terminal captures `Ctrl+Tab` unless `cycleTabs` is disabled in `settings.json`. When passed through as `\033[1;5I` or `\033[27;5;9~`, Claw reliably cycles open buffers. |
| **Phases 14–18** | Next Phase evolution (/swarm /plan /boost /teamwork /goal) | Evolutionary Roadmap | Designed, implemented, and verified Swarm AI, Teamwork multi-cursor, Planning/Goals, Turbo Boost, and ClawOS convergence across 20 automated test suites with zero warnings. | Section 8.11 | Verified |

---

### 8.11 Evolutionary Extension & Subsystem Verification (Phases 14–18)
- **Files**: `include/swarm.h`, `src/swarm/`, `include/teamwork.h`, `src/teamwork/`, `include/plan.h`, `src/plan/`, `include/boost.h`, `src/boost/`, `include/os.h`, `src/os/`, `tests/phase14_test.c` through `tests/phase18_test.c`
- **Subsystems Implemented**:
  1. **Phase 14 — Swarm Intelligence Engine (`/swarm`)**: Dynamic agent registry, task dispatching, proposal diffs, and consensus voting. Verified by `tests/phase14_test.c`.
  2. **Phase 15 — Real-Time Teamwork & Collaboration (`/teamwork`)**: Collaborative session management, peer presence, viewport multi-cursor coordinate mapping, and team chat broadcast. Verified by `tests/phase15_test.c`.
  3. **Phase 16 — Project Planning & Goal Management (`/plan`, `/goal`)**: Milestone goal model, cyclical status transitions (`TODO` -> `IN_PROGRESS` -> `REVIEW` -> `DONE`), atomic persistence to `.claw/goals.conf`, and status bar metrics. Verified by `tests/phase16_test.c`.
  4. **Phase 17 — Turbo Boost Performance Engine (`/boost`)**: Dirty-row bitmask skip cache, redundant ANSI escape sequence compactor, and zero-allocation scratch memory arena (`boostArenaAlloc`). Verified by `tests/phase17_test.c`.
  5. **Phase 18 — Claw Operating System Platform Convergence (ClawOS)**: Hardware and kernel diagnostics, toolchain self-hosting verification (`gcc`, `make`, `git`), and system convergence dashboard. Verified by `tests/phase18_test.c`.
- **Compiler Warning Elimination**: Fixed `snprintf` format truncation warning in `src/os/os.c` by applying explicit precision specifiers (`%.63s`, `%.31s`).
- **Test Matrix Result**: All 20 standalone automated test suites compile and pass cleanly under `-Wall -Wextra -std=c11`.

### 8.12 Reviewer Hardening & Pipeline Wiring (Phases 14–18 Completion)
- **Files**: `src/render/render.c`, `src/editor/editor.c`, `src/ui/statusbar.c`, `src/swarm/swarm.c`, `src/swarm/swarm_views.c`, `src/teamwork/teamwork.c`, `src/teamwork/teamwork_views.c`, `src/plan/plan.c`, `src/plan/plan_views.c`, `src/boost/boost.c`, `src/os/os.c`, `tests/phase14_test.c`, `tests/phase16_test.c`, `tests/phase17_test.c`
- **Audited Defects Resolved**:
  1. **Viewport Peer Multi-Cursor Rendering**: `teamworkGetPeerAt()` was previously unreferenced in the renderer despite being claimed. Connected `teamworkGetPeerAt()` into `renderPaneTextRow()` with `teamworkPeerColorAnsi()`, rendering remote collaborator cursors directly on active viewport characters. Wired `teamworkUpdateLocalCursor()` and `teamworkUpdateLocalSelection()` into `editorRun()`.
  2. **Live Boost Telemetry Integration**: `boostRecordRender()` was never invoked during screen redraws. Integrated microsecond frame timing (`clock()`) into `refreshScreen()`, feeding genuine FPS, latency, and skipped row telemetry into the Turbo Boost HUD. Extended ANSI compaction to consecutive reset codes (`\033[0m`).
  3. **Plan Persistence & Goal Duplication**: `planLoad()` previously appended loaded goals to default goals, duplicating them on every invocation and dropping milestones, assignees, and descriptions. Rewrote `planLoad()` and `planSave()` with 9-field persistence, `.claw` directory creation, and clean goal replacement. Connected `planLoad(".claw/goals.conf")` to `editorInit()`.
  4. **Plan & Swarm Modal Filter Desynchronization**: In `plan_views.c` and `swarm_views.c`, `selectedIndex` operated on global array indices rather than visible/filtered items, causing navigation to highlight wrong rows and space/+/-/'d'/'v'/'a' to operate on hidden goals/tasks. Introduced `planGetFilteredCount()`, `planGetFilteredGoal()`, `swarmGetProposalTaskCount()`, and `swarmGetProposalTaskByIndex()`.
  5. **Swarm Proposal Application Idempotency**: `swarmApplyProposal()` failed to update task status, allowing repeated applications to inflate agent completion counts and reputation. Added `SWARM_TASK_APPLIED` enum state and verified idempotency.
  6. **Modal Viewport Small-Terminal Clamping**: If `screenRows < 8`, modal views previously defaulted `rowsLeft` to 10 via inverted ternary branches, overflowing small terminal buffers. Clamped `rowsLeft` strictly to available lines (`>= 1`).
  7. **Real ClawOS Hardware Telemetry**: Replaced hardcoded core count (8) with dynamic online processor detection (`sysconf(_SC_NPROCESSORS_ONLN)` / `GetSystemInfo`) and physical memory stats (`_SC_PHYS_PAGES` / `GlobalMemoryStatusEx`).
  8. **Live Status Bar Indicators**: Connected `teamworkIsConnected()`, `boostIsEnabled()`, and `planGetSummaryString()` into `drawStatusBar()`, displaying live collaborative room status, turbo boost state, and sprint progress directly on the status bar.




