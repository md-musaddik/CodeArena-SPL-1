# AGENTS.md — Authoritative Rules for Agentic AI Assistants in CodeArena

Every Agentic AI coding assistant (Antigravity, Cursor, Claude Code, GitHub Copilot, etc.) working on this repository **MUST read and strictly follow** these rules before editing any file.

## 1. Mandatory Pre-Read Before Any Task
Before planning or writing code, read:
1. `CONTEXT.md` — active milestone, architectural boundaries, and team ownership zones.
2. `PROGRESS.md` — what is already implemented vs. pending (never rewrite finished modules).
3. `docs/PROTOCOL.md` — **frozen** TCP JSON request/response contract (never invent or rename JSON keys!).
4. `docs/DB_SCHEMA.md` — **frozen** MongoDB collection & BSON field schema.
5. `docs/CODING_STANDARDS.md` — C++17 RAII, naming, and error-handling conventions.

## 2. Hard Architectural Invariants (DO NOT VIOLATE)
1. **C++17 Strict Standard**: Write portable ISO C++17 only (`-std=c++17` / `/std:c++17`).
2. **Zero DB Dependencies in Clients**: `student_cli` and `teacher_cli` MUST NEVER `#include` or link `mongocxx`, `bsoncxx`, or `OpenSSL`. They communicate exclusively via `TCPClient` + `codearena_common`. Both CLIs MUST always build with `-DBUILD_SERVER=OFF`.
3. **Platform Abstraction Layer (PAL) Isolation**:
   - NEVER include `<sys/socket.h>`, `<winsock2.h>`, `<windows.h>`, `<termios.h>`, `<unistd.h>`, or `<sys/resource.h>` outside `include/platform/` and `src/platform/`.
   - Always include `platform/PlatformDefs.hpp` first whenever platform definitions are needed (sets `NOMINMAX` & `WIN32_LEAN_AND_MEAN` on Windows).
4. **Custom Raw ANSI Terminal Only**: Do NOT introduce `ncurses`, `FTXUI`, or any external TUI library. Use `platform/TerminalControl.hpp` and `common/ConsoleUI.hpp`.
5. **Thread-Safe MongoDB Access**: Never share a single `mongocxx::client` across threads. Always acquire a pooled client via `DatabaseManager::acquireClient()`.
6. **Security & Role Integrity**:
   - NEVER return `passwordHash` or `passwordSalt` in any JSON response.
   - NEVER return hidden test cases (`isHidden == true`) to a `STUDENT` session.
   - NEVER commit `.env` or hardcode MongoDB Atlas URIs, passwords, or invite codes.
   - NEVER execute compilers or student binaries via `system()` or `/bin/sh -c`; use `execvp`/`execv` in `ProcessRunner`.
   - Never name any enum enumerator `ERROR` (collides with Windows `<windows.h>` macro); use `Error` or `Failure`.
7. **Server-Authoritative UTC Time**: Store and compare all timestamps in UTC Unix epoch seconds (`int64_t`) from `TimeUtils::nowUtcEpoch()`. Format to local human time only in CLI display layers.

## 3. Team File Ownership Boundaries
When working for a specific team member, only edit files in their assigned directories unless coordinating a shared contract update:
- **Md Musaddik Ibna Solimullah (`240042102`, Lead 45%)**: `CMakeLists.txt`, `vcpkg.json`, `include/platform/SocketUtils*`, `include/platform/ProcessRunner*`, `src/platform/SocketUtils*`, `src/platform/ProcessRunner*`, `include/network/`, `src/network/`, `include/database/DatabaseManager*`, `UserRepository*`, `SessionRepository*`, `DraftRepository*`, `SubmissionRepository*`, `ActivityLogRepository*`, `include/server/` (except `ProblemService`/`ContestService`), `include/judge/` (except `OutputComparator`).
- **Iftakha Al Sabbir (`240042147`, 30%)**: `include/common/models/`, `include/database/ProblemRepository*`, `ContestRepository*`, `src/database/ProblemRepository*`, `ContestRepository*`, `include/server/services/ProblemService*`, `ContestService*`, `LeaderboardService*`, `include/server/handlers/ProblemHandler*`, `ContestHandler*`, `include/teacher_cli/`, `src/teacher_cli/`, `include/student_cli/editor/TextBuffer*`, `CodeEditor*`, `include/judge/OutputComparator*`.
- **Mouhamadou Alhadji Ibrahima Baba (`240042160`, 25%)**: `include/platform/TerminalControl*`, `src/platform/TerminalControl*`, `include/common/ConsoleUI*`, `Validators*`, `include/student_cli/` (except `TextBuffer`/`CodeEditor`), `src/student_cli/` (except `TextBuffer`/`CodeEditor`), `tests/`, `scripts/`, `README.md`.

## 4. Verification Before Finishing Any Change
1. Build locally (`cmake --build build`) with zero errors and minimal warnings.
2. Run unit tests (`ctest --test-dir build --output-on-failure`).
3. Ensure `docs/PROTOCOL.md` matches any added/changed JSON fields.
4. Update `PROGRESS.md` with completed items in the same PR.
