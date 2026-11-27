# Claw Architecture: Complete Technical & Subsystem Design (Phases 1–18)

## 1. System Overview & Core Philosophy
Claw is a modular, high-performance, terminal-first developer platform written in pure C11 with POSIX.1-2008 extensions. It operates on zero third-party GUI or ncurses dependencies, driving terminal output through raw ANSI/VT100 escape sequences, double-buffered rendering, and differential row composition.

### Foundational Invariants
1. **Memory Safety & Determinism**: All dynamic buffers are strictly bounded and bounds-checked. Clean compilation under `-Wall -Wextra -std=c11` with AddressSanitizer and UndefinedBehaviorSanitizer verification.
2. **Phase-Modular Decoupling**: Each of the 18 architectural subsystems exposes clear C headers, well-defined lifecycle methods (`*Init`, `*Shutdown`), and independent automated test suites (20 suites in `Makefile`).
3. **Pure Terminal Portability**: Zero dependencies on X11, Wayland, or NCurses; compatible with standard VT100/xterm terminal emulators.

---

## 2. Global Data Flow Pipeline

```
Terminal Input Stream (stdin)
      │
      ▼
[src/input/rawmode.c] ──── Raw mode (termios: -ECHO, -ICANON, VMIN=1, VTIME=0),
      │                    modifyOtherKeys (\033[>4;2m), SIGWINCH & fatal signal cleanup
      ▼
[src/input/input.c] ────── select() timeout escape parser, CSI/UTF-8 & modifier decoder (KeyEvent)
      │
      ▼
[src/keymap/keymap.c] ──── Key-to-action resolution (EditorAction enum)
      │
      ▼
[src/command/command.c] ── Centralized action dispatch router
      │
      ├──> [src/buffer/] ──────── Row array mutation & cursor coordinate clamping
      ├──> [src/history/] ─────── Per-buffer Transactional Delta Undo/Redo recording
      ├──> [src/search/] ──────── Substring match scanner & in-place replacement
      ├──> [src/layout/split.c] ─ Multi-pane coordinate & viewport isolation
      ├──> [src/swarm/] ───────── Multi-agent task distribution & voting
      ├──> [src/teamwork/] ────── Peer presence & multi-cursor synchronization
      └──> [src/plan/] ────────── Milestone goal tracking & status updates
      │
      ▼
[src/boost/boost.c] ────── Dirty-row bitmask evaluation & ANSI compaction
      │
      ▼
[src/render/render.c] ──── Double-buffered ANSI screen refresh to stdout
```

---

## 3. Subsystem Architecture

### 3.1 Terminal Raw Mode & Input Decoding (`src/input/rawmode.c`, `src/input/input.c`)
- **Raw Mode & Signal Safety (`rawmode.c`)**: `enableRawMode()` is guarded against re-entrancy and registers a single `atexit(disableRawMode)` handler. It enables bracketed paste (`\033[?2004h`) and xterm `modifyOtherKeys` level 2 (`\033[>4;2m`). A `SIGWINCH` handler (installed without `SA_RESTART`) sets a pending resize flag queried by `rawModeResizePending()` so `read()`/`select()` wakes immediately on terminal resize. Fatal signal handlers (`SIGTERM`, `SIGHUP`, `SIGINT`, `SIGSEGV`, `SIGABRT`) restore cooked terminal state, show the cursor (`\033[?25h`), and disable bracketed paste (`\033[?2004l`) and `modifyOtherKeys` (`\033[>4;0m`) before re-raising.
- **Non-Blocking Escape Parsing (`input.c`)**: `readByteWithTimeout()` uses `select()` with `EINTR` handling after `\033` so standalone `Esc` presses never block waiting for a trailing sequence. Top-level `readKey()` returns `{-1, 0}` on EOF/error and `{0, 0}` on `EINTR`. CSI sequences (`27;mod;code~`, `code;mod u`, `1;mod A..D/H/F/P..S`, tilde keys) validate exact terminators, decode `;2`..`;8` modifier bitmasks, and drain X10/SGR mouse, OSC, and oversized CSI sequences cleanly.

### 3.2 Text Buffer & Document Model (`src/buffer/`)
- **Row Architecture (`Row`)**: Dynamic UTF-8 character string (`chars`), size in bytes (`size`), syntax highlight array (`hl`), and highlight length (`hlSize`). Out-of-bounds reads are guarded by dual checks (`fileCol < row->size && fileCol < row->hlSize`).
- **Buffer (`Buffer`)**: Collection of rows (`rows`), total row count (`numRows`), modified dirty flag (`modified`), and trailing newline indicator (`endsWithNewline`).
- **Cursor (`Cursor`)**: Zero-indexed `(x, y)` coordinate tracking document column and row, plus `desiredX` for sticky column preservation during vertical navigation. Clamped to `[0, row->size]` and `[0, numRows - 1]` with UTF-8 codepoint-aware horizontal movement.
- **Selection & Internal Clipboard (`Selection`)**: Bounded text selection range (`startX, startY` to `endX, endY`) supporting `Shift+Arrow`/`Home`/`End`/`PageUp`/`PageDown` extensions, `Ctrl+A` select-all, OOM-safe range deletion with Undo recording, and an internal clipboard (`clipboardCopy`, `clipboardCut`, `clipboardPaste`).

### 3.3 Per-Buffer Transactional History Engine (`src/history/`)
- Isolates undo/redo stacks per open buffer ID (`historyInitAll`, `historySelectBuffer`, `historyRemoveBuffer`).
- Records editing operations (`ACTION_INSERT`, `ACTION_DELETE`, `ACTION_NEWLINE`, `ACTION_JOIN`) with row index, column index, and character delta up to `HISTORY_MAX` (1000) entries, evicting the oldest entry when full.
- Supports atomic smart-backspace grouping, multi-line join undo, and clean-state `buffer.modified = 0` restoration when undoing back to the saved state.

### 3.4 Multi-Buffer Manager, Split Layout & Weak Linking (`src/buffer/buffer_manager.c`, `src/layout/split.c`)
- **Buffer Registry (`BufferManager`)**: Manages up to 64 active document buffers (`FileBuffer`), with lexical path normalization, directory rejection, and safe `bufferManagerFreeAll()` synchronization.
- **Split Panes**: Supports `SPLIT_NONE`, `SPLIT_VERTICAL`, and `SPLIT_HORIZONTAL`. Each pane tracks its own active buffer index, cursor coordinates, and viewport scrolling offsets.
- **Weak Fallback Linking for Standalone Tests**: `src/layout/split.c` provides `__attribute__((weak))` fallbacks for `renderForceClear()` and `layoutIsStatusBarVisible()` (defaulting to `1`), allowing standalone unit test binaries (`phase8_test`, `git_test`) to link cleanly without pulling in `render.c` or `layout.c`.

### 3.5 Visual Column, Tab & UTF-8 Rendering (`src/viewport/viewport.c`, `src/render/render.c`)
- `viewportVisualCol()` converts raw byte offsets to 0-based visual display columns using `configTabWidth()` tab stops and UTF-8 codepoint widths, keeping horizontal scrolling, cursor placement, split-pane dividers, and status bar truncation aligned.
- `refreshScreen()` guards `buffer.rows != NULL` (for the welcome splash state), and `renderPaneTextRow()` preserves syntax highlighting colors across search match highlights, active selections, and remote peer cursors.

### 3.6 Language Ecosystem & Syntax Highlighting (`src/highlight/`)
- Lexical highlighting engine supporting C, Python, JavaScript, TypeScript, Rust, Go, HTML, Markdown, and JSON.
- Highlighting cache stores token arrays per row, propagating multi-line state (`hlOpenState`) across downstream rows on edits.

### 3.7 Swarm Intelligence Protocol (`src/swarm/`)
- Multi-agent registry tracking specialized autonomous agents (Reviewer, Refactor, Security, Tester, Architect).
- Task lifecycle management: pending creation, dispatch to idle agents, proposal generation, consensus voting thresholds, and verified application.

### 3.8 Teamwork & Real-Time Collaboration (`src/teamwork/`)
- Peer presence registry tracking remote developers, active document files, and live cursor coordinates.
- Multi-cursor viewport compositor: Remote peer cursors render directly inside document rows using distinct ANSI color badges and usernames.
- Real-time team broadcast chat modal with timestamps and sender identification.

### 3.9 Project Planning & Goal Engine (`src/plan/`)
- Goal management model (`PlanGoal`) with category breakdown, priority scaling, progress percentages (0–100%), and milestone allocations.
- Atomic persistence to `.claw/goals.conf` and real-time status bar metric updates (`Goals: 85% (12/14)`).

### 3.10 Turbo Boost Performance Pipeline (`src/boost/`)
- Dirty-row bitmask (`dirtyBitmap`) caching clean rows to skip redundant re-rendering.
- Redundant ANSI sequence compactor (`boostCompressAnsi`) eliminating duplicate adjacent SGR escape codes while preserving non-SGR CSI sequences.
- Pre-allocated 64KB aligned scratch memory arena (`boostArenaAlloc`) with overflow-guarded allocation.

### 3.11 Operating System Platform Convergence (`src/os/`)
- System diagnostics querying native kernel release, architecture, CPU cores, and RAM capacity.
- Toolchain self-hosting verification (`osVerifySelfHosting`) confirming local compiler (`gcc`/`clang`), `make`, and `git` availability.
