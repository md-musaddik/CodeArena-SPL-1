# Complete Implementation Plan
## CodeArena — A CLI-Based Programming & Instructor-Controlled Assessment Platform in C++17

---

### Document Control

| Field | Details |
| :--- | :--- |
| **Project** | CodeArena (`SWE 4304 — Software Project Lab I`, Team 18) |
| **Supervisor** | Md Atiqur Rahman |
| **Companion Spec** | [SRS.md](./SRS.md) |
| **Target Architecture** | C++17 Client-Server (`codearena_server`, `student_cli`, `teacher_cli`), MongoDB Atlas (`mongocxx`), TCP Sockets (POSIX + Windows PAL), Custom Raw ANSI Terminal |
| **Immediate Milestone** | **January 6 Progress Presentation** — Module 0 (Foundation) + Module 1 (Authentication & User Management) + Module 2 (Problem & Contest Management) |

---

## Table of Contents

1. [Team Structure & Verifiable Workload Distribution (45% / 30% / 25%)](#1-team-structure--verifiable-workload-distribution-45--30--25)
2. [Feature-by-Feature Roadmap (Reconciling Both Proposal Timelines)](#2-feature-by-feature-roadmap-reconciling-both-proposal-timelines)
3. [End-to-End Engineering Workflow & Team Collaboration Model](#3-end-to-end-engineering-workflow--team-collaboration-model)
4. [Complete Git & GitHub Workflow](#4-complete-git--github-workflow)
5. [Exact Order of Coding (Parallel Dependency-Driven Build Sequence)](#5-exact-order-of-coding-parallel-dependency-driven-build-sequence)
6. [Complete Project Directory Structure](#6-complete-project-directory-structure)
7. [Technology Stack & Complete C++ Libraries Reference](#7-technology-stack--complete-c-libraries-reference)
8. [Complete Master Inventory of C++ Files (`.hpp` & `.cpp`)](#8-complete-master-inventory-of-c-files-hpp--cpp)
9. [Cross-Platform Development Guide (macOS + Windows → Ubuntu Linux)](#9-cross-platform-development-guide-macos--windows--ubuntu-linux)
10. [Comprehensive Testing & Verification Strategy](#10-comprehensive-testing--verification-strategy)
11. [Agentic AI Collaboration & Repository Context Files](#11-agentic-ai-collaboration--repository-context-files)
12. [Critical Engineering Pitfalls & January 6 Live Demo Playbook](#12-critical-engineering-pitfalls--january-6-live-demo-playbook)

---

## 1. Team Structure & Verifiable Workload Distribution (45% / 30% / 25%)

Your target ranges are **45–50%** (Musaddik), **30–40%** (Sabbir), and **25–35%** (Alhadji). The exact normalized allocation **`45% + 30% + 25% = 100%`** falls cleanly inside every member's requested range while concentrating the highest-risk architectural and systems work under the Team Leader.

### 1.1 Team Roles & Ownership Boundaries

| Member | Student ID | Role | Share | Core Technical Ownership |
| :--- | :--- | :--- | :---: | :--- |
| **Md Musaddik Ibna Solimullah** | `240042102` | **Team Leader & Lead Systems Architect** | **45%** | System architecture, CMake & `vcpkg` setup, Platform Socket PAL, TCP framing protocol (`TCPServer`/`TCPClient`), `ApplicationServer` & router, `DatabaseManager` (`mongocxx::pool`) & MongoDB Atlas indexes, Auth/Crypto/RBAC core, `JudgeEngine` core (`g++` + Linux POSIX `fork`/`exec`/`setrlimit`), PR code reviews, final integration. |
| **Iftakha Al Sabbir** | `240042147` | **Core Feature & Backend/Editor Engineer** | **30%** | Problem & Test Case service/repository, Contest Lifecycle service/repository, `teacher_cli` workflows (Auth, User Mgmt, Problem/Contest/Monitor screens), Integrated Raw ANSI Code Editor buffer & viewport core, Judge output comparator, Teacher result inspection, Dynamic Leaderboard (stretch). |
| **Mouhamadou Alhadji Ibrahima Baba** | `240042160` | **Client UI, Platform Console & QA Lead** | **25%** | `student_cli` workflows (Registration/Login, Profile, Contest Browse/Join, Problem Viewer, Submission History), Cross-Platform Console/ANSI UI utilities (tables, banners, password masking, Win32 VT & POSIX `termios` helpers, paste-restriction UX), `GoogleTest` unit & loopback integration test suites, Database seed/demo scripts, Ubuntu verification scripts & documentation. |

### 1.2 Quantitative Effort Ledger (100 Points Total)

| Module | Milestone | Total Pts | Musaddik (45) | Sabbir (30) | Alhadji (25) |
| :--- | :--- | :---: | :---: | :---: | :---: |
| **Module 0**: Foundation (Repo, CMake, PAL, TCP Framing, Atlas, CLI Shell) | Jan 6 Demo | 15 | 9 | 3 | 3 |
| **Module 1**: Authentication & User Management (Student + Teacher) | Jan 6 Demo | 15 | 8 | 3 | 4 |
| **Module 2**: Problem & Contest Management | Jan 6 Demo | 18 | 4 | 9 | 5 |
| **Module 3**: Integrated CLI Editor, Timer, Paste Deterrence & Auto-Save | Core MVP | 14 | 3 | 7 | 4 |
| **Module 4**: Solution Submission & Deadline Enforcement | Core MVP | 6 | 3 | 1 | 2 |
| **Module 5**: Automated C++17 Judging Engine (`g++` + POSIX) | Core MVP | 14 | 10 | 3 | 1 |
| **Module 6**: Submission History & Basic Instructor Monitoring | Core MVP | 8 | 2 | 3 | 3 |
| **Module 7**: Stretch Goals (Leaderboard, Similarity, CSV Export) | Post-MVP | 5 | 3 | 1 | 1 |
| **Module 8**: Ubuntu Verification, Stress Testing & Final Polish | Final Demo | 5 | 3 | 0 | 2 |
| **TOTAL** | — | **100** | **45 (45%)** | **30 (30%)** | **25 (25%)** |

> **Why this split works without bottlenecks**: Musaddik builds the reusable infrastructure once (`DatabaseManager`, `TCPServer`, `RequestRouter`, `AuthMiddleware`), enabling Sabbir to own Teacher/Problem/Contest/Editor logic end-to-end and Alhadji to own Student CLI + ANSI UI + Automated Testing in parallel with minimal file overlap.

---

## 2. Feature-by-Feature Roadmap (Reconciling Both Proposal Timelines)

The proposal presentation outlined a 10-week schedule while the proposal report outlined a 14-week schedule. Instead of tracking by calendar weeks, CodeArena will execute as **9 sequential, dependency-driven modules (Modules 0–8)** organized into **4 clear release milestones**. You never advance to the next module until the current module's **Definition of Done (DoD)** passes end-to-end tests.

```mermaid
flowchart TD
    M0["Module 0: Foundation\nCMake • PAL • TCP Protocol • MongoDB Atlas • CLI Shell"]
    M1["Module 1: Auth & User Management\nStudent/Teacher Auth • PBKDF2 • Sessions • RBAC • User Admin"]
    M2["Module 2: Problem & Contest Management\nProblem Bank • Hidden Tests • Contests • Enrollment"]
    G1{{"MILESTONE 1\nJAN 6 PROGRESS DEMO\nTag: v0.1-progress-demo"}}
    M3["Module 3: Integrated CLI Editor & Auto-Save\nRaw ANSI Editor • Timer • Paste Block • Draft Recovery"]
    M4["Module 4: Submission Pipeline & Deadline Gate\nSubmit Flow • Server Clock Check • Pending Queue"]
    M5["Module 5: Automated C++17 Judging Engine\ng++ Compile • POSIX fork/exec/setrlimit • Verdicts"]
    M6["Module 6: History & Basic Instructor Monitoring\nSubmission History • Disconnect Logs • Teacher Monitor"]
    G2{{"MILESTONE 2\nCORE MVP COMPLETE\nTag: v1.0-mvp"}}
    M7["Module 7: Stretch Goals (Contingent)\nDynamic Leaderboard • Token Similarity • Export"]
    M8["Module 8: Ubuntu Verification & Final Hardening\nLinux Judge Stress Test • Concurrency • Final Demo"]
    G3{{"MILESTONE 3\nFINAL SUBMISSION\nTag: v1.1-final"}}

    M0 --> M1 --> M2 --> G1 --> M3 --> M4 --> M5 --> M6 --> G2 --> M7 --> M8 --> G3
```

---

### Milestone 1 — January 6 Progress Presentation (`v0.1-progress-demo`)

#### Module 0: Project Foundation & Cross-Platform Infrastructure
*Prerequisite: None*
- **Tasks**:
  - `[Musaddik]` Initialize GitHub repo, `.gitignore`, `.env.example`, CMake multi-target build (`codearena_common`, `codearena_server`, `student_cli`, `teacher_cli`, `codearena_tests`) with `-DBUILD_SERVER=ON/OFF`, and `vcpkg.json`.
  - `[Musaddik]` Provision shared **MongoDB Atlas M0 cluster** (`codearena_dev`, `codearena_demo`, `codearena_test`), implement `EnvConfig`, `Logger`, `DatabaseManager` (`mongocxx::instance` + `mongocxx::pool` + startup index creation).
  - `[Musaddik]` Implement Platform Socket PAL (`SocketUtils`), length-prefixed JSON wire protocol (`Packet`, `ProtocolCodec`), `TCPServer` (multi-threaded client handler), `TCPClient`, and `ApplicationServer` request dispatch loop with `PING` health check.
  - `[Sabbir]` Define shared domain model headers (`User.hpp`, `Problem.hpp`, `Contest.hpp`, `Submission.hpp`) + JSON serialization (`to_json`/`from_json`) and `teacher_cli` skeleton menu connected to `PING`.
  - `[Alhadji]` Implement Platform Terminal PAL (`TerminalControl` for POSIX `termios` + Win32 VT Console, password masking, terminal size query), ANSI UI helper kit (`ConsoleUI` banners, colored status messages, aligned tables), `student_cli` skeleton connected to `PING`, and `GoogleTest` harness.
- **Definition of Done (DoD)**:
  - All 3 teammates build cleanly on their own Mac/Windows machines.
  - `codearena_server` connects to MongoDB Atlas and creates all collection indexes on startup.
  - Both `student_cli` and `teacher_cli` connect over TCP and receive `200 OK` from `PING`.

#### Module 1: Authentication & User Management (Student + Teacher)
*Prerequisite: Module 0*
- **Tasks**:
  - `[Musaddik]` Implement `PasswordHasher` (OpenSSL `RAND_bytes` + `PKCS5_PBKDF2_HMAC` SHA-256, constant-time verify), `SessionRepository` (MongoDB `sessions` with TTL index), `UserRepository` (MongoDB `users`), `AuthService` (Student self-registration, invite-code Teacher registration, role-checked login, logout, session validation, RBAC guard), `UserService` (profile update, change password, list/search, instructor create, suspend/reactivate + revoke sessions, reset password), and `--seed` admin bootstrap mode.
  - `[Sabbir]` Build `teacher_cli` Authentication screens (Teacher Register with Invite Code, Teacher Login with masked password, Logout) and User Management menu (List/Filter Students & Teachers, Create Student Account, Suspend/Reactivate User, Reset Student Password, Update Own Profile / Change Password).
  - `[Alhadji]` Build `student_cli` Authentication screens (Student Self-Register with `studentId`, Student Login with masked password, Logout) and Profile menu (View Profile, Update Full Name, Change Password). Write unit tests (`test_crypto.cpp`, `test_auth_service.cpp`) + CLI auth integration test checklist + `scripts/seed_demo.py` (or `--seed` verification).
- **Definition of Done (DoD)**:
  - Student can self-register, log in to `student_cli`, view/edit profile, change password, and log out.
  - Student credentials are **rejected** by `teacher_cli` (`403`) and Teacher credentials are **rejected** by `student_cli` (`403`).
  - Teacher registration fails with wrong invite code (`403`) and succeeds with valid invite code (`201`).
  - Instructor can list users, suspend a student (immediately invalidating their active session), reactivate them, and reset passwords.
  - Passwords in MongoDB Atlas are verified to be salted PBKDF2 hashes (zero plaintext).

#### Module 2: Problem & Contest Management
*Prerequisite: Module 1*
- **Tasks**:
  - `[Sabbir]` Implement `ProblemRepository` (MongoDB `problems` + embedded `testCases`), `ProblemService` (CRUD, validation, test-case add/list/delete, **strict hidden-test stripping for `STUDENT` role**), `ContestRepository` (MongoDB `contests`), `ContestService` (create/edit/delete, attach/remove problems, lifecycle status `DRAFT`/`PUBLISHED`/`ENDED`, server-clock live phase computation `UPCOMING`/`RUNNING`/`ENDED`, student enrollment, time-gated problem access).
  - `[Sabbir]` Build `teacher_cli` Problem Bank screens (Create/Edit/Delete Problem, Add Public/Hidden Test Cases interactively or from `.in`/`.out` files, List/Filter Problems) and Contest Management screens (Create/Edit/Delete Contest, Attach/Remove Problems, Publish/End Contest, View Contest Overview & Enrolled Students).
  - `[Musaddik]` Wire `ProblemHandler` and `ContestHandler` into `ApplicationServer` with strict RBAC checks, verify MongoDB query indexes & edge cases (deleting problem attached to active contest, duplicate enrollment, timezone UTC handling), review all Module 2 PRs.
  - `[Alhadji]` Build `student_cli` Contest & Problem screens (List Published/Ended Contests with server-computed phase & countdown, Join/Enroll Contest, View Contest Problems when `RUNNING`/`ENDED`, View Formatted Problem Statement + Public Sample Test Cases Only). Write unit & integration tests (`test_problem_contest.cpp`, hidden-test-leak security test) and prepare the Jan 6 Demo Seed Dataset (2–3 realistic C++ problems with public & hidden test cases + 1 upcoming & 1 running contest).
- **Definition of Done (DoD)**:
  - Instructor creates problems with public + hidden test cases, creates a contest, attaches problems, and publishes it.
  - Student lists contests, joins a running contest, and views the problem statement and **only public sample test cases** (verified via raw JSON inspection that hidden tests are never transmitted).
  - Accessing problems in an `UPCOMING` contest before `startTime` is rejected by the server (`403`).
  - Full live demo flows cleanly from clean DB seed across `codearena_server`, `teacher_cli`, and `student_cli` against MongoDB Atlas.
  - **Tag `v0.1-progress-demo` on `main` for the January 6 Progress Presentation!**

---

### Milestone 2 — Core Coding, Submission, Judging & Monitoring MVP (`v1.0-mvp`)

#### Module 3: Integrated CLI Code Editor, Timer, Paste Deterrence & Auto-Save
*Prerequisite: Module 2*
- **Tasks**:
  - `[Musaddik]` Implement `DraftRepository` (MongoDB `drafts` upsert with `{userId, contestId, problemId}` unique index), `DraftService` (`DRAFT_SAVE`, `DRAFT_LOAD`), `CONTEST_HEARTBEAT` endpoint (returns server remaining seconds + updates `sessions.lastActiveAt`), and `ACTIVITY_LOG_EVENT` endpoint.
  - `[Sabbir]` Implement `CodeEditor` core (`TextBuffer` gap/line-vector editing, cursor math, vertical/horizontal scroll, auto-indent, undo/dirty tracking, periodic 30s auto-save timer thread/poll, problem overlay toggle `Ctrl+P`, `:save` / `:submit` / `:quit` command prompt).
  - `[Alhadji]` Implement raw-mode key parser (arrow keys, Home/End, PageUp/PageDown, Ctrl combos on both POSIX `termios` and Win32 VT), bracketed-paste interception (`\x1b[200~ ... \x1b[201~`) + burst-paste detector logging `PASTE_ATTEMPT`, signal handler restoring terminal safely on `SIGINT`, and editor usability/crash-recovery tests.
- **Definition of Done (DoD)**:
  - Student opens a problem in `student_cli`, writes C++17 code with line numbers & live server timer, sees `● Auto-Save: Saved` update automatically, closes terminal forcefully, logs back in, and recovers the exact saved draft.
  - Pasting text inside the editor is blocked with a warning and recorded as `PASTE_ATTEMPT` in `activity_logs`.

#### Module 4: Solution Submission Pipeline & Deadline Enforcement
*Prerequisite: Module 3*
- **Tasks**:
  - `[Musaddik]` Implement `SubmissionRepository` (MongoDB `submissions`), `SubmissionService` (validates enrollment, problem membership, source size ≤ 256 KiB, and authoritative server clock `startTime <= now <= endTime`), thread-safe `JudgeQueue` worker dispatcher.
  - `[Sabbir]` Integrate `Ctrl+U` / `:submit` trigger inside `CodeEditor` (auto-flushes draft before submitting, displays live verdict banner on return).
  - `[Alhadji]` Build Student Submission confirmation/status view and unit tests for deadline boundary conditions (`now == endTime`, `now == endTime + 1`, late submission rejected `422`, unenrolled student rejected `403`).
- **Definition of Done (DoD)**:
  - Valid in-time submission saves with `PENDING`, transitions to `JUDGING`, and returns structured submission ID; expired contest submission returns `422` without executing compiler.

#### Module 5: Automated C++17 Judging Engine (`g++` + POSIX Isolation)
*Prerequisite: Module 4*
- **Tasks**:
  - `[Musaddik]` Implement `JudgeWorkspace` (RAII temp directory creator/cleaner), `CompilerRunner` (`execvp("g++", {"g++", "-std=c++17", "-O2", "-pipe", ...})` with compile timeout & stderr capture), `ProcessRunnerLinux` (`fork`, `pipe`, `dup2`, `execv`, `setrlimit` for `RLIMIT_CPU`/`RLIMIT_AS`/`RLIMIT_FSIZE`/`RLIMIT_CORE`, wall-clock watchdog `SIGKILL`, `wait4`/`rusage` peak memory measurement), `ProcessRunnerWindows` (dev-only `CreateProcessA` fallback for local Windows smoke checks), and `JudgeEngine::evaluate()` orchestrating verdict precedence (`CE` → `TLE` → `MLE` → `RE` → `WA` → `AC`).
  - `[Sabbir]` Implement `OutputComparator` (normalized line/trailing-whitespace comparison, bounded stdout reader preventing output bombs) and `SubmissionHandler` result persistence (`passedTestCases`, `totalTestCases`, per-test results with hidden-test redaction for students).
  - `[Alhadji]` Author the **Adversarial Judge Test Suite** (7 reference C++17 programs: `ac.cpp`, `wa.cpp`, `ce.cpp`, `tle_loop.cpp`, `tle_sleep.cpp`, `mle_alloc.cpp`, `re_segfault.cpp`, `re_divzero.cpp`) and verify every verdict on Ubuntu Linux.
- **Definition of Done (DoD)**:
  - All 6 verdicts (`AC`, `WA`, `CE`, `TLE`, `MLE`, `RE`) produce deterministic, accurate results on Ubuntu Linux; temp directories are always removed; hidden test I/O never leaks to student responses.

#### Module 6: Submission History & Basic Instructor Monitoring
*Prerequisite: Module 5*
- **Tasks**:
  - `[Musaddik]` Add TCP socket disconnect detection in `TCPServer` to automatically write `UNEXPECTED_DISCONNECT` to `activity_logs` when a logged-in student drops without `AUTH_LOGOUT`; implement `ActivityLogRepository` & `MonitorService` (`MONITOR_CONTEST_SUMMARY`, `MONITOR_ACTIVE_PARTICIPANTS`, `MONITOR_ACTIVITY_LOGS`).
  - `[Sabbir]` Build `teacher_cli` Result Inspection screens (list contest submissions with filters, inspect student source code & per-test breakdown) and Basic Monitoring Dashboard (active/idle/disconnected roster, paste warning counts, activity log viewer).
  - `[Alhadji]` Build `student_cli` Personal Submission History screen (list own submissions per contest/problem, inspect own `CE` compiler diagnostics) and full End-to-End integration walkthrough tests (UC-01 through UC-05).
- **Definition of Done (DoD)**:
  - Full **Core MVP** (`v1.0-mvp`) passes all 5 Proposal Use Cases end-to-end on Ubuntu Linux.

---

### Milestone 3 — Post-MVP Stretch Goals & Final Hardening (`v1.1-final`)

#### Module 7: Stretch Goals (Attempt Only After Module 6 Passes Verification)
*Prerequisite: Module 6*
- **Tasks**:
  - `[Sabbir]` Implement `LeaderboardService` (ICPC solved-count + penalty time calculation), `LEADERBOARD_GET` handler, live auto-refreshing mode in `teacher_cli` Monitor, and CSV/TXT result export.
  - `[Musaddik]` Implement `SimilarityAnalyzer` (C++ lexical tokenizer stripping comments/whitespace & normalizing identifiers + k-gram Jaccard similarity scoring + configurable flag threshold ≥ 80%) and `SIMILARITY_RUN_CHECK` handler.
  - `[Alhadji]` Build Leaderboard display in `student_cli`/`teacher_cli`, Similarity Flag review table in `teacher_cli`, and unit tests for leaderboard tie-breakers and tokenizer equivalence (renamed variables / reformatted whitespace detected).

#### Module 8: Ubuntu Linux Final Verification, Concurrency Stress Testing & Polish
*Prerequisite: Module 6 (and Module 7 if completed)*
- **Tasks**:
  - `[Musaddik]` Run multi-client concurrency stress test (30 simulated student connections submitting simultaneously to Ubuntu server + `mongocxx::pool` load check + memory/FD leak check with Valgrind/ASan), finalize `SIGINT` graceful shutdown.
  - `[Alhadji]` Execute complete regression test matrix on clean Ubuntu 22.04/24.04 VM/machine, verify local `mongod` offline fallback URI, finalize `README.md`, user manual, and final demo dataset.
- **Definition of Done (DoD)**:
  - Zero server crashes under 30 concurrent clients, all automated tests green on Ubuntu Linux, tag `v1.1-final`.

---

## 3. End-to-End Engineering Workflow & Team Collaboration Model

Because 3 developers are working on different operating systems (macOS & Windows) with tight deadlines, follow a **Contract-First Vertical Slice Workflow**:

### 3.1 The 7-Step Feature Lifecycle
1. **Contract Freeze First**: Before anyone writes `.cpp` code for a module, Musaddik updates `docs/PROTOCOL.md` and the shared struct/action enums in `include/common/` and merges them into `develop`. Once merged, Server code and CLI code have an exact agreed JSON schema—nobody is blocked waiting on anyone else!
2. **Issue Assignment**: Every task in the module has a GitHub Issue assigned to exactly one owner (`owner:musaddik`, `owner:sabbir`, or `owner:alhadji`).
3. **Isolated Branching**: Each member branches from the latest `develop` (`feature/m1-student-auth-cli`).
4. **File-Ownership Separation**:
   - **Musaddik** owns `src/server/`, `src/network/`, `src/database/DatabaseManager.*`, `src/database/UserRepository.*`, `src/database/SessionRepository.*`, `src/judge/CompilerRunner.*`, `src/judge/ProcessRunner*.*`.
   - **Sabbir** owns `src/database/ProblemRepository.*`, `src/database/ContestRepository.*`, `src/server/services/ProblemService.*`, `src/server/services/ContestService.*`, `src/teacher_cli/`, `src/student_cli/editor/CodeEditor.*`.
   - **Alhadji** owns `src/student_cli/` (except `CodeEditor.cpp`), `src/platform/TerminalControl*.*`, `src/common/ConsoleUI.*`, `tests/`, `scripts/`.
   - *Rule*: Never silently edit another member's owned file in a feature PR—if a shared header needs a change, open a tiny 10-line PR or coordinate in team chat first.
5. **Local Build + Test**: Compile locally (`cmake --build build`), run `ctest --test-dir build`, and perform a quick manual CLI run against `codearena_dev` on MongoDB Atlas.
6. **Pull Request & Code Review**: Open a PR targeting `develop`. GitHub Actions runs an automated Ubuntu Linux GCC build + unit test check. Musaddik reviews architecture/security/protocol conformance (and Sabbir reviews Musaddik's PRs so no code goes unreviewed!).
7. **Merge & Update State**: Squash-merge into `develop`, delete the feature branch, and update `PROGRESS.md`.

### 3.2 Daily Collaboration Cadence
- **10-Minute Daily Sync (Discord/WhatsApp/Meet)**: Each member answers strictly 3 lines:
  1. *Merged/Completed since yesterday*
  2. *Exact branch & files I am touching today*
  3. *Any contract/API blocker needing another member*
- **Database Isolation Rule**:
  - Everyday coding/experiments use `CODEARENA_DB_NAME=codearena_dev` (or personal `codearena_dev_musaddik` if doing destructive schema tests).
  - Automated tests ALWAYS use `CODEARENA_DB_NAME=codearena_test` (wiped between runs).
  - Live demo data lives exclusively in `CODEARENA_DB_NAME=codearena_demo` (seeded via script; never used for random debugging!).

---

## 4. Complete Git & GitHub Workflow

### 4.1 Branching Model (Simplified GitFlow)
| Branch | Purpose | Who Can Push Directly? |
| :--- | :--- | :--- |
| `main` | Always demo-ready, stable milestone snapshots (`v0.1-progress-demo`, `v1.0-mvp`) | **Nobody** — PR from `develop` only (requires review + green CI) |
| `develop` | Main active integration branch where completed features meet | **Nobody** — PR from `feature/*` or `fix/*` only (requires 1 approval + green CI) |
| `feature/m<N>-<slug>` | Individual feature work (e.g., `feature/m1-auth-server`, `feature/m2-contest-cli`) | Branch owner |
| `fix/<slug>` | Bug fixes (e.g., `fix/tcp-partial-read`, `fix/win32-ansi-echo`) | Branch owner |
| `chore/<slug>` | Docs, CMake, CI, AI context updates | Branch owner |

### 4.2 Commit Message Convention (Conventional Commits)
Format: `<type>(<scope>): <imperative short description>`
- Allowed types: `feat`, `fix`, `refactor`, `test`, `docs`, `build`, `ci`, `chore`
- Allowed scopes: `pal`, `tcp`, `db`, `auth`, `user`, `problem`, `contest`, `editor`, `submit`, `judge`, `monitor`, `student-cli`, `teacher-cli`, `cmake`, `ai-docs`
- Good examples:
  - `feat(auth): implement PBKDF2-HMAC-SHA256 password hashing and verification`
  - `feat(contest): enforce server-clock access gate for upcoming contests`
  - `fix(pal): enable ENABLE_VIRTUAL_TERMINAL_INPUT on Windows 11 console`
  - `test(problem): verify hidden test cases are stripped from student responses`

### 4.3 Step-by-Step Daily Git Commands

```bash
# 1. Start a new feature (always sync develop first)
git checkout develop
git pull origin develop
git checkout -b feature/m1-student-auth-cli

# 2. Check changes & commit cleanly in small logical units
git status
git add include/student_cli/AuthMenu.hpp src/student_cli/AuthMenu.cpp
git commit -m "feat(student-cli): add student self-registration and masked login screens"

# 3. Before opening a PR, pull latest develop into your branch to resolve conflicts locally
git fetch origin
git rebase origin/develop   # or: git merge origin/develop
# Resolve any conflict -> test compile & ctest -> push:
git push -u origin feature/m1-student-auth-cli

# 4. After PR is approved & squash-merged on GitHub, clean up locally
git checkout develop
git pull origin develop
git branch -d feature/m1-student-auth-cli
```

### 4.4 Milestone Tagging & Release Procedure (For Jan 6 & Final Demo)
```bash
# After all Jan 6 demo tests pass on develop:
# Open PR: develop -> main, get all 3 teammates' sign-off, merge, then tag:
git checkout main
git pull origin main
git tag -a v0.1-progress-demo -m "Jan 6 Progress Presentation: Auth, User Mgmt, Problem & Contest Mgmt"
git push origin v0.1-progress-demo
```

### 4.5 GitHub Repository Configuration Checklist (Musaddik Does Once in Module 0)
1. **Branch Protection Rules** (Settings → Branches):
   - Protect `main` and `develop`: require Pull Request before merging, require 1 approval, require status check `Ubuntu GCC Build & Unit Tests` to pass, block force pushes.
2. **Labels**:
   - Priority: `P0-jan6-demo`, `P1-core-mvp`, `P2-stretch`
   - Modules: `M0-foundation`, `M1-auth`, `M2-problem-contest`, `M3-editor`, `M4-submit`, `M5-judge`, `M6-monitor`, `M7-stretch`, `M8-qa`
   - Owners: `owner:musaddik`, `owner:sabbir`, `owner:alhadji`
   - OS: `os:windows`, `os:macos`, `os:ubuntu`
3. **GitHub Milestones**:
   - `Milestone 1: Jan 6 Progress Presentation (M0–M2)`
   - `Milestone 2: Core MVP (M3–M6)`
   - `Milestone 3: Stretch & Final Demo (M7–M8)`
4. **GitHub Projects Board** (Kanban Columns): `Backlog` → `Ready (Contract Frozen)` → `In Progress` → `In PR / Review` → `Verified on Atlas` → `Done`.
5. **Mandatory `.gitignore` entries**:
   - `.env`, `build/`, `cmake-build-*/`, `out/`, `vcpkg_installed/`, `.vscode/settings.json` (machine paths), `.DS_Store`, `Thumbs.db`, `*.exe`, `*.o`, `*.out`, `tmp_judge/`.

---

## 5. Exact Order of Coding (Parallel Dependency-Driven Build Sequence)

Follow this exact bottom-up sequence. Each **Wave** unlocks parallel work across all 3 teammates so nobody sits idle waiting for another teammate.

### Milestone 1 Coding Order (Jan 6 Target — Modules 0, 1, 2)

| Wave | Musaddik (45%) — Core / Server / DB | Sabbir (30%) — Problems / Contests / Teacher CLI | Alhadji (25%) — Student CLI / UI / Tests |
| :---: | :--- | :--- | :--- |
| **Wave 1** *(Foundation & Contracts)* | 1. Root `CMakeLists.txt`, `vcpkg.json`, `.env.example`, `.gitignore`, GitHub CI.<br>2. `EnvConfig`, `Logger`, `TimeUtils`, `IdGenerator`.<br>3. `ProtocolTypes.hpp`, `Packet.hpp`, `ProtocolCodec.*`. | 1. Domain Models: `User.hpp`, `Problem.hpp`, `Contest.hpp`, `Submission.hpp`, `ActivityLog.hpp` (+ JSON serializers).<br>2. Review `docs/PROTOCOL.md` contracts for M1 & M2. | 1. `TerminalControl.hpp` + `TerminalControlPosix.cpp` + `TerminalControlWin.cpp` (raw mode, password mask, VT setup).<br>2. `ConsoleUI.*` (banners, prompts, colored alerts, formatted tables).<br>3. `GoogleTest` scaffold (`tests/CMakeLists.txt`). |
| **Wave 2** *(Transport & Atlas Connectivity)* | 4. `SocketUtils.hpp` + `SocketUtilsPosix.cpp` + `SocketUtilsWin.cpp`.<br>5. `TCPClient.*` & `TCPServer.*` (length-prefixed frame loop + multi-threaded sessions).<br>6. `DatabaseManager.*` (`mongocxx::pool`, Atlas URI connect, index creation).<br>7. `ApplicationServer.*` + `RequestRouter.*` + `PING` action. | 3. `teacher_cli/main.cpp` + `TeacherApp.*` skeleton (connects to server, runs `PING`, renders root menu). | 4. `student_cli/main.cpp` + `StudentApp.*` skeleton (connects to server, runs `PING`, renders root menu).<br>5. `test_protocol_codec.cpp` + `test_tcp_loopback.cpp`. |
| **Wave 3** *(Module 1: Auth & User Mgmt)* | 8. `PasswordHasher.*` (OpenSSL PBKDF2 + random salt + token generator).<br>9. `UserRepository.*`, `SessionRepository.*`, `ActivityLogRepository.*`.<br>10. `AuthService.*`, `UserService.*`, `AuthMiddleware.*`, `AuthHandler.*`, `UserHandler.*`.<br>11. `SeedRunner.*` (`codearena_server --seed`). | 4. `teacher_cli/AuthMenu.*` (Invite-code Register, Login, Logout).<br>5. `teacher_cli/UserMgmtMenu.*` (List/Search users, Create student, Suspend/Reactivate, Reset password, Own profile). | 6. `student_cli/AuthMenu.*` (Student self-register, Login, Logout).<br>7. `student_cli/ProfileMenu.*` (View/edit profile, Change password).<br>8. `test_crypto.cpp` + `test_auth_rbac.cpp` (verify RBAC & suspended-user rejection). |
| **Wave 4** *(Module 2: Problem & Contest Backend + UI)* | 12. Review & integrate `ProblemHandler` & `ContestHandler` into `RequestRouter`.<br>13. Verify MongoDB Atlas query latency, indexes, and role-based hidden-test stripping security audit. | 6. `ProblemRepository.*` & `ProblemService.*` (CRUD, public/hidden test cases, `.in`/`.out` import support, hidden-test filter).<br>7. `ContestRepository.*` & `ContestService.*` (CRUD, attach/remove problems, `DRAFT`/`PUBLISHED`/`ENDED`, server-clock live phase, join, time-gated access).<br>8. `ProblemHandler.*`, `ContestHandler.*`.<br>9. `teacher_cli/ProblemMenu.*` & `teacher_cli/ContestMenu.*`. | 9. `student_cli/ContestMenu.*` (List published/ended contests with server countdown, Join contest, List contest problems).<br>10. `student_cli/ProblemView.*` (Clean formatted problem statement, limits, public sample I/O only).<br>11. `test_problem_contest.cpp` (including hidden-test non-leak assertion & pre-start `403` assertion).<br>12. Demo seed dataset & Jan 6 dry-run verification! |

### Milestone 2 & 3 Coding Order (Post-Jan 6 — Modules 3 through 8)

| Wave | Musaddik (45%) | Sabbir (30%) | Alhadji (25%) |
| :---: | :--- | :--- | :--- |
| **Wave 5** *(Module 3: Editor & Auto-Save)* | 14. `DraftRepository.*`, `DraftService.*`, `DraftHandler.*`, `CONTEST_HEARTBEAT` & `ACTIVITY_LOG_EVENT` handlers. | 10. `TextBuffer.*` & `CodeEditor.*` (line buffer, scrolling, indentation, dirty state, 30s auto-save hook, `:save`/`:submit`/`:problem`). | 13. `KeyReader.*` (POSIX/Win32 arrow/Ctrl keys + bracketed-paste `\x1b[200~` blocker + burst detector + `SIGINT` restore) + `test_editor_buffer.cpp`. |
| **Wave 6** *(Module 4 & 5: Submit & Judge Engine)* | 15. `SubmissionRepository.*`, `SubmissionService.*` (deadline gate), `JudgeQueue.*`.<br>16. `JudgeWorkspace.*`, `CompilerRunner.*`, `ProcessRunnerLinux.*`, `ProcessRunnerWindows.*`, `JudgeEngine.*`. | 11. `OutputComparator.*` (whitespace-normalized diff + output cap).<br>12. Wire `:submit` / `Ctrl+U` in `CodeEditor` & verdict banner. | 14. `student_cli/SubmissionMenu.*` (submission status & personal history).<br>15. Adversarial C++ test programs (`tests/judge_fixtures/*.cpp`) + deadline/verdict tests (`test_judge_engine.cpp`). |
| **Wave 7** *(Module 6: Monitoring & Results)* | 17. Unexpected TCP disconnect detector in `TCPServer` → `activity_logs`; `MonitorService.*` & `MonitorHandler.*`. | 13. `teacher_cli/MonitorMenu.*` (active participants, paste flags, activity logs) & `teacher_cli/ResultsMenu.*` (submissions & code view). | 16. Full E2E integration test suite (`tests/e2e_mvp_flow.py` or C++ test driver covering UC-01..UC-05). |
| **Wave 8** *(Modules 7 & 8: Stretch + Ubuntu QA)* | 18. `SimilarityAnalyzer.*` (C++ tokenizer + Jaccard/Winnowing) + 30-client Ubuntu stress test + ASan/Valgrind leak audit. | 14. `LeaderboardService.*` (ICPC scoring) + live refresh monitor + CSV/TXT result exporter. | 17. Leaderboard & similarity CLI tables + clean Ubuntu 22.04/24.04 deployment verification + Final Documentation. |

---

## 6. Complete Project Directory Structure

```text
CodeArena/
├── .env.example                          # Template for Atlas URI, port, invite code, admin seed
├── .gitignore                            # Ignores .env, build/, binaries, IDE local files
├── AGENTS.md                             # Master instructions for Agentic AI assistants
├── CONTEXT.md                            # Live architectural summary & module invariants for AI
├── PROGRESS.md                           # Live module/feature completion tracker
├── README.md                             # Quick-start build & run guide (Mac, Windows, Ubuntu)
├── SRS.md                                # Complete Software Requirements Specification
├── IMPLEMENTATION_PLAN.md                # This file
├── CMakeLists.txt                        # Root multi-target CMake build configuration
├── vcpkg.json                            # Manifest dependencies for Windows (and optional Mac)
│
├── .github/
│   ├── PULL_REQUEST_TEMPLATE.md          # Standard PR checklist (tests, PAL, secrets, protocol)
│   └── workflows/
│       └── ci.yml                        # Ubuntu Linux GCC build + GoogleTest CI on every PR
│
├── docs/
│   ├── PROTOCOL.md                       # Frozen JSON wire-protocol catalog (every action/payload)
│   ├── DB_SCHEMA.md                      # Exact MongoDB collections, field names & indexes
│   ├── CODING_STANDARDS.md               # C++17 RAII, naming, PAL & error handling rules
│   └── DEMO_GUIDE_JAN6.md                # Step-by-step Jan 6 live presentation runbook
│
├── include/
│   ├── platform/                         # OS-isolated Platform Abstraction Layer (PAL)
│   │   ├── PlatformDefs.hpp              # OS macros, WIN32_LEAN_AND_MEAN, NOMINMAX
│   │   ├── SocketUtils.hpp               # Cross-platform POSIX/Winsock2 RAII socket helpers
│   │   ├── TerminalControl.hpp           # Cross-platform raw mode, masked password, VT size
│   │   └── ProcessRunner.hpp             # Cross-platform process runner interface (Linux full)
│   │
│   ├── common/                           # Shared zero-DB models, protocol, validation & UI kit
│   │   ├── EnvConfig.hpp                 # .env & environment variable loader
│   │   ├── Logger.hpp                    # Thread-safe leveled logger (INFO/WARN/ERROR)
│   │   ├── TimeUtils.hpp                 # UTC epoch helpers & local formatted string display
│   │   ├── IdGenerator.hpp               # Formatted IDs (USR-, P101, C101, SUB-)
│   │   ├── Validators.hpp                # Username, studentId, password, limit, schedule checks
│   │   ├── ConsoleUI.hpp                 # ANSI headers, tables, prompts, colored banners
│   │   ├── ProtocolTypes.hpp             # Action strings, status codes, role/verdict enums
│   │   ├── Packet.hpp                    # Request & Response envelope structs
│   │   ├── ProtocolCodec.hpp             # 4-byte big-endian length-prefixed JSON codec
│   │   └── models/
│   │       ├── User.hpp                  # User, Student, Instructor, UserRole, UserStatus
│   │       ├── Session.hpp               # Session struct
│   │       ├── Problem.hpp               # Problem & TestCase structs
│   │       ├── Contest.hpp               # Contest, EnrolledStudent, ContestPhase
│   │       ├── Draft.hpp                 # Auto-saved code draft struct
│   │       ├── Submission.hpp            # Submission, Verdict, TestCaseResult
│   │       └── ActivityLog.hpp           # ActivityLog & ActivityEventType
│   │
│   ├── network/                          # Transport wrappers
│   │   ├── TCPClient.hpp                 # Client socket wrapper (connect, sendRequest)
│   │   └── TCPServer.hpp                 # Multi-threaded TCP listener & client session loop
│   │
│   ├── database/                         # Server-only MongoDB (mongocxx) persistence layer
│   │   ├── DatabaseManager.hpp           # mongocxx::instance + mongocxx::pool + ensureIndexes()
│   │   ├── UserRepository.hpp            # CRUD & search on `users`
│   │   ├── SessionRepository.hpp         # Create, validate, heartbeat, revoke on `sessions`
│   │   ├── ProblemRepository.hpp         # CRUD & embedded testCases on `problems`
│   │   ├── ContestRepository.hpp         # CRUD, problem attach, enrollment on `contests`
│   │   ├── DraftRepository.hpp           # Upsert & load on `drafts`
│   │   ├── SubmissionRepository.hpp      # Insert, update verdict, query on `submissions`
│   │   └── ActivityLogRepository.hpp     # Insert & filtered queries on `activity_logs`
│   │
│   ├── server/                           # Central C++17 Application Server
│   │   ├── ApplicationServer.hpp         # Top-level server lifecycle & dependency wiring
│   │   ├── RequestRouter.hpp             # Maps action string -> handler + AuthMiddleware
│   │   ├── AuthMiddleware.hpp            # Token validation, active-user & RBAC enforcement
│   │   ├── PasswordHasher.hpp            # OpenSSL PBKDF2-HMAC-SHA256 + random token generator
│   │   ├── SeedRunner.hpp                # Idempotent admin/demo DB bootstrap (`--seed`)
│   │   ├── services/
│   │   │   ├── AuthService.hpp
│   │   │   ├── UserService.hpp
│   │   │   ├── ProblemService.hpp
│   │   │   ├── ContestService.hpp
│   │   │   ├── DraftService.hpp
│   │   │   ├── SubmissionService.hpp
│   │   │   ├── MonitorService.hpp
│   │   │   ├── LeaderboardService.hpp    # P2 Stretch
│   │   │   └── SimilarityAnalyzer.hpp    # P2 Stretch
│   │   └── handlers/
│   │       ├── AuthHandler.hpp
│   │       ├── UserHandler.hpp
│   │       ├── ProblemHandler.hpp
│   │       ├── ContestHandler.hpp
│   │       ├── DraftHandler.hpp
│   │       ├── SubmissionHandler.hpp
│   │       └── MonitorHandler.hpp
│   │
│   ├── judge/                            # Automated C++17 Judging Engine (server-only)
│   │   ├── JudgeWorkspace.hpp            # RAII isolated temp directory
│   │   ├── CompilerRunner.hpp            # `g++ -std=c++17` runner + stderr capture
│   │   ├── OutputComparator.hpp          # Normalized stdout vs expectedOutput diff
│   │   ├── JudgeQueue.hpp                # Thread-safe submission worker queue
│   │   └── JudgeEngine.hpp               # End-to-end compile -> test loop -> verdict
│   │
│   ├── student_cli/                      # Dedicated Student Terminal Client (no DB deps)
│   │   ├── StudentApp.hpp                # Session state & top-level menu router
│   │   ├── AuthMenu.hpp                  # Student self-registration & login
│   │   ├── ProfileMenu.hpp               # View/update profile, change password
│   │   ├── ContestMenu.hpp               # Browse/join contests, view contest problems
│   │   ├── ProblemView.hpp               # Formatted statement + sample I/O display
│   │   ├── SubmissionMenu.hpp            # Personal submission history & CE diagnostics
│   │   └── editor/
│   │       ├── KeyReader.hpp             # Raw key decoding + bracketed-paste blocker
│   │       ├── TextBuffer.hpp            # Line buffer, cursor, scroll, indent
│   │       └── CodeEditor.hpp            # Full-screen ANSI editor + timer + auto-save
│   │
│   └── teacher_cli/                      # Dedicated Teacher Terminal Client (no DB deps)
│       ├── TeacherApp.hpp                # Session state & instructor menu router
│       ├── AuthMenu.hpp                  # Invite-code teacher registration & login
│       ├── UserMgmtMenu.hpp              # List/create/suspend/reset user accounts
│       ├── ProblemMenu.hpp               # Problem CRUD & public/hidden test case editor
│       ├── ContestMenu.hpp               # Contest CRUD, attach problems, publish/end
│       ├── ResultsMenu.hpp               # Contest submissions, code & verdict viewer
│       └── MonitorMenu.hpp               # Active participants, paste flags, activity logs, export
│
├── src/                                  # Mirrors `include/` 1:1 with `.cpp` files
│   ├── platform/
│   ├── common/
│   ├── network/
│   ├── database/
│   ├── server/
│   │   ├── main.cpp                      # Entry point for `codearena_server`
│   │   ├── services/
│   │   └── handlers/
│   ├── judge/
│   ├── student_cli/
│   │   ├── main.cpp                      # Entry point for `student_cli`
│   │   └── editor/
│   └── teacher_cli/
│       └── main.cpp                      # Entry point for `teacher_cli`
│
├── tests/                                # Automated GoogleTest + Judge fixture programs
│   ├── CMakeLists.txt
│   ├── unit/
│   │   ├── test_protocol_codec.cpp
│   │   ├── test_validators.cpp
│   │   ├── test_crypto.cpp
│   │   ├── test_output_comparator.cpp
│   │   ├── test_editor_buffer.cpp
│   │   └── test_leaderboard_similarity.cpp
│   ├── integration/
│   │   ├── test_tcp_loopback.cpp
│   │   ├── test_auth_rbac.cpp
│   │   ├── test_problem_contest.cpp
│   │   └── test_judge_engine.cpp
│   └── judge_fixtures/                   # Reference C++17 programs for verdict verification
│       ├── ac_two_sum.cpp
│       ├── wa_two_sum.cpp
│       ├── ce_syntax_error.cpp
│       ├── tle_infinite_loop.cpp
│       ├── tle_sleep.cpp
│       ├── mle_huge_vector.cpp
│       └── re_segfault.cpp
│
└── scripts/
    ├── seed_demo_data.sh                 # Runs `codearena_server --seed-demo` cleanly
    ├── setup_ubuntu.sh                   # One-shot Ubuntu 22.04/24.04 dependency installer
    ├── setup_macos.sh                    # One-shot Homebrew dependency installer
    └── test_concurrency.py               # Simulates 30 concurrent TCP students on Ubuntu
```

---

## 7. Technology Stack & Complete C++ Libraries Reference

### 7.1 Core Technologies (Aligned with Proposal + Decisions)

| Layer | Technology | Proposal Alignment & Justification |
| :--- | :--- | :--- |
| **Language** | **C++17** (ISO/IEC 14882:2017) | Directly from proposal (`<filesystem>`, `std::optional`, `std::string_view`, RAII). |
| **Compilers** | **GCC (`g++`)** on Ubuntu Linux (primary + judge); **Apple Clang / Homebrew GCC** on macOS; **MSVC (VS 2022)** on Windows | Native development on Mac & Windows; GCC (`g++ -std=c++17`) for production & student submission judging. |
| **Build System** | **CMake (≥ 3.20)** + **`vcpkg` (manifest mode on Windows)** | Directly from proposal; builds 3 executables + static common lib + tests cleanly. |
| **Database** | **MongoDB Atlas (Free M0 Cloud)** during dev & Jan 6 demo; switchable to local `mongod` via `.env` | Retains official **MongoDB** decision from Proposal Section 9 & 16 while letting all 3 teammates share one DB across Mac & Windows. |
| **Database Driver** | **Official MongoDB C++ Driver (`mongocxx` & `bsoncxx`)** | Directly from proposal; linked **ONLY** to `codearena_server` (clients have zero DB dependencies). |
| **Networking** | **POSIX TCP Sockets** (`sys/socket.h`) on Linux/macOS + **Winsock2** (`ws2_32`) behind `SocketUtils` PAL on Windows | Keeps pure POSIX TCP sockets as primary production transport while allowing native Windows builds. |
| **Terminal UI & Editor** | **Custom Raw Terminal + ANSI Escape Codes** (`termios.h` on POSIX; Win32 Console VT on Windows) | Zero external TUI libraries; direct control over masked password input and bracketed-paste restrictions (`\x1b[?2004h`). |
| **Version Control & CI** | **Git, GitHub & GitHub Actions (Ubuntu Runner)** | Directly from proposal; automated Ubuntu CI prevents Mac/Windows commits from silently breaking Linux builds. |

### 7.2 Complete C++ Libraries & Target Dependency Matrix

| Library | Type | Purpose in CodeArena | Linked By | How Installed |
| :--- | :--- | :--- | :--- | :--- |
| **C++17 Standard Library** | Built-in | `<filesystem>`, `<thread>`, `<mutex>`, `<condition_variable>`, `<atomic>`, `<chrono>`, `<optional>`, `<regex>`, `<queue>`, `<sstream>`, `<fstream>`, `<unordered_map>` | All targets | Built into GCC / Clang / MSVC |
| **`nlohmann/json`** | Header-only C++17 | Clean, type-safe JSON serialization for TCP wire protocol packets & domain models (`v3.11+`) | `codearena_common` (and therefore all targets) | `brew install nlohmann-json` / `vcpkg` / `apt install nlohmann-json3-dev` (or CMake `FetchContent` fallback!) |
| **`mongo-cxx-driver` (`mongocxx`, `bsoncxx`)** | Official C++ library | Server-only MongoDB Atlas CRUD, BSON builders, `mongocxx::pool`, index creation | **`codearena_server` ONLY** | Homebrew (`mongo-cxx-driver`), `vcpkg` (`mongo-cxx-driver`), or Ubuntu build script |
| **`OpenSSL::Crypto`** | System crypto lib | Cryptographic random salts & tokens (`RAND_bytes`), PBKDF2-HMAC-SHA256 (`PKCS5_PBKDF2_HMAC`), constant-time digest compare (`CRYPTO_memcmp`) | **`codearena_server` ONLY** | Already required by `libmongoc` for Atlas TLS! (`openssl@3` / `vcpkg openssl` / `libssl-dev`) |
| **POSIX Sockets & Process APIs** | OS System APIs (Linux/macOS) | `<sys/socket.h>`, `<netinet/in.h>`, `<arpa/inet.h>`, `<unistd.h>`, `<termios.h>`, `<sys/ioctl.h>`, `<sys/wait.h>`, `<sys/resource.h>`, `<signal.h>`, `<fcntl.h>` | `codearena_common`, `codearena_server` (Linux/macOS) | Built into Linux & macOS libc (`-lpthread`) |
| **Winsock2 & Win32 Console/Process APIs** | OS System APIs (Windows) | `<winsock2.h>`, `<ws2tcpip.h>` (`ws2_32.lib`), `<windows.h>` (Console VT raw mode, `CreateProcessA` dev fallback) | `codearena_common`, `codearena_server` (Windows) | Built into Windows SDK |
| **GoogleTest (`GTest::gtest_main`)** | Test framework | Automated unit & integration test suite (`ctest`) | **`codearena_tests` ONLY** | `brew install googletest` / `vcpkg` / `apt install libgtest-dev` (or CMake `FetchContent`) |

> **Speed Advantage for CLI Work**: Because `student_cli` and `teacher_cli` depend **ONLY** on `codearena_common` (`C++17 STL` + header-only `nlohmann/json` + OS socket/console headers), our root `CMakeLists.txt` exposes `-DBUILD_SERVER=ON/OFF`. Anyone iterating strictly on CLI screens can compile in ~2 seconds with `-DBUILD_SERVER=OFF`, even before `mongocxx` finishes installing!

---

## 8. Complete Master Inventory of C++ Files (`.hpp` & `.cpp`)

Every C++ source/header pair in the project is listed below with its exact responsibility, module, and owner.

### 8.1 Platform Abstraction Layer (`include/platform/`, `src/platform/`)
| Files | Key Classes / Functions | Module | Owner |
| :--- | :--- | :---: | :--- |
| `PlatformDefs.hpp` | OS macros (`CODEARENA_WIN`, `CODEARENA_MAC`, `CODEARENA_LINUX`), `WIN32_LEAN_AND_MEAN`, `NOMINMAX`, `SocketHandle` typedef | M0 | Musaddik |
| `SocketUtils.hpp`, `SocketUtilsPosix.cpp`, `SocketUtilsWin.cpp` | `SocketInitializer` (RAII WSAStartup), `createTcpSocket`, `closeSocket`, `sendAll`, `recvAll`, `setSocketTimeout`, `getLastSocketError` | M0 | Musaddik |
| `TerminalControl.hpp`, `TerminalControlPosix.cpp`, `TerminalControlWin.cpp` | `RawModeGuard` (RAII `termios`/Win32 VT), `readPasswordMasked()`, `getTerminalSize()`, `enableBracketedPaste()`, `setupUtf8Console()` | M0 / M3 | Alhadji |
| `ProcessRunner.hpp`, `ProcessRunnerLinux.cpp`, `ProcessRunnerWindows.cpp` | `ProcessSpec`, `ProcessResult`, `runSandboxedProcess()` (Linux `fork`/`execv`/`setrlimit`/watchdog; macOS POSIX; Windows dev `CreateProcessA`) | M5 | Musaddik |

### 8.2 Shared Common Library (`include/common/`, `src/common/`)
| Files | Key Classes / Functions | Module | Owner |
| :--- | :--- | :---: | :--- |
| `EnvConfig.hpp`, `EnvConfig.cpp` | Loads `.env` file + OS `getenv()`, holds `mongodbUri`, `dbName`, `port`, `teacherInviteCode`, `adminUsername`, `adminPassword`, `judgeWorkDir` | M0 | Musaddik |
| `Logger.hpp`, `Logger.cpp` | Thread-safe timestamped `LOG_INFO`, `LOG_WARN`, `LOG_ERROR` | M0 | Musaddik |
| `TimeUtils.hpp`, `TimeUtils.cpp` | `nowUtcEpoch()`, `formatLocalTime()`, `parseDateTimeInput()`, `formatCountdown(seconds)` | M0 | Musaddik |
| `IdGenerator.hpp`, `IdGenerator.cpp` | Generates readable unique IDs (`USR-...`, `P101`, `C101`, `TC-...`, `SUB-...`, `LOG-...`) | M0 | Musaddik |
| `Validators.hpp`, `Validators.cpp` | Validates username regex, password strength, studentId format, time/memory limits, `endTime > startTime` | M1 / M2 | Alhadji |
| `ConsoleUI.hpp`, `ConsoleUI.cpp` | ANSI color helpers, screen clear, header banners, boxed sections, dynamic padded ASCII tables, safe numeric/string/multiline prompts | M0 | Alhadji |
| `ProtocolTypes.hpp`, `Packet.hpp`, `ProtocolCodec.hpp`, `ProtocolCodec.cpp` | `Action` constants, `StatusCode`, `RequestPacket`, `ResponsePacket`, 4-byte length-prefixed framing (`encodeFrame`, `decodeFrame`) | M0 | Musaddik |
| `models/User.hpp`, `User.cpp` | `UserRole`, `UserStatus`, `User`, `Student`, `Instructor` + `nlohmann::json` serializers | M0 / M1 | Sabbir |
| `models/Session.hpp` | `Session` struct (`token`, `userId`, `role`, `clientType`, `expiresAt`, `isRevoked`) | M1 | Musaddik |
| `models/Problem.hpp`, `Problem.cpp` | `Difficulty`, `TestCase`, `Problem` (+ `toJson(bool includeHiddenTests)`) | M0 / M2 | Sabbir |
| `models/Contest.hpp`, `Contest.cpp` | `ContestStatus`, `ContestPhase`, `EnrolledStudent`, `Contest`, `computePhase(nowUtc)` | M0 / M2 | Sabbir |
| `models/Draft.hpp`, `models/Submission.hpp`, `Submission.cpp`, `models/ActivityLog.hpp` | `Draft`, `Verdict`, `TestCaseResult`, `Submission`, `ActivityEventType`, `ActivityLog` + JSON serializers | M3–M6 | Sabbir |

### 8.3 Network Layer (`include/network/`, `src/network/`)
| Files | Key Classes / Functions | Module | Owner |
| :--- | :--- | :---: | :--- |
| `TCPClient.hpp`, `TCPClient.cpp` | `TCPClient::connect()`, `disconnect()`, `sendRequest(RequestPacket)` → `ResponsePacket`, auto-reconnect helper | M0 | Musaddik |
| `TCPServer.hpp`, `TCPServer.cpp` | `TCPServer::start()`, `stop()`, accept loop, per-client worker thread, connection tracking, unexpected disconnect callback | M0 / M6 | Musaddik |

### 8.4 Database Persistence Layer (`include/database/`, `src/database/`) — *Server Only*
| Files | Key Classes / Functions | Module | Owner |
| :--- | :--- | :---: | :--- |
| `DatabaseManager.hpp`, `DatabaseManager.cpp` | Singleton `mongocxx::instance`, `mongocxx::pool`, `acquireClient()`, `ping()`, `ensureIndexes()` | M0 | Musaddik |
| `UserRepository.hpp`, `UserRepository.cpp` | `insert`, `findByUsername`, `findByUserId`, `findByStudentId`, `listUsers`, `updateProfile`, `updatePassword`, `updateStatus`, `addEnrolledContest`, `addManagedContest` | M1 | Musaddik |
| `SessionRepository.hpp`, `SessionRepository.cpp` | `createSession`, `findValidByToken`, `touchLastActive`, `revokeToken`, `revokeAllForUser` | M1 | Musaddik |
| `ProblemRepository.hpp`, `ProblemRepository.cpp` | `insert`, `update`, `remove`, `findById`, `listProblems`, `addTestCase`, `removeTestCase` | M2 | Sabbir |
| `ContestRepository.hpp`, `ContestRepository.cpp` | `insert`, `update`, `remove`, `findById`, `listContests`, `addProblem`, `removeProblem`, `enrollStudent`, `isProblemInActiveContest` | M2 | Sabbir |
| `DraftRepository.hpp`, `DraftRepository.cpp` | `upsertDraft`, `findDraft(userId, contestId, problemId)` | M3 | Musaddik |
| `SubmissionRepository.hpp`, `SubmissionRepository.cpp` | `insert`, `updateVerdict`, `findById`, `listByUser`, `listByContest`, `countByContest` | M4 | Musaddik |
| `ActivityLogRepository.hpp`, `ActivityLogRepository.cpp` | `appendLog`, `listByContest(filters)`, `countWarningsByUser` | M1 / M6 | Musaddik |

### 8.5 Central Application Server (`include/server/`, `src/server/`)
| Files | Key Classes / Functions | Module | Owner |
| :--- | :--- | :---: | :--- |
| `src/server/main.cpp` | Parses `--port`, `--env`, `--seed`, `--seed-demo`; installs `SIGINT`/`SIGTERM` handlers; boots `ApplicationServer` | M0 | Musaddik |
| `ApplicationServer.hpp`, `ApplicationServer.cpp` | Wires `DatabaseManager`, repositories, services, handlers, `JudgeQueue`, `RequestRouter`, and `TCPServer` | M0 | Musaddik |
| `RequestRouter.hpp`, `RequestRouter.cpp` | Action lookup table, top-level exception-to-JSON error guard, invokes `AuthMiddleware` | M0 / M1 | Musaddik |
| `AuthMiddleware.hpp`, `AuthMiddleware.cpp` | Extracts `token`, verifies active `Session` + `ACTIVE` user + allowed `UserRole` set | M1 | Musaddik |
| `PasswordHasher.hpp`, `PasswordHasher.cpp` | `generateSaltHex()`, `hashPasswordPbkdf2()`, `verifyPassword()`, `generateSessionToken()`, `constantTimeEquals()` | M1 | Musaddik |
| `SeedRunner.hpp`, `SeedRunner.cpp` | Idempotently seeds initial Admin/Instructor account (`--seed`) and sample demo dataset (`--seed-demo`) | M1 / M2 | Musaddik |
| `services/AuthService.*`, `handlers/AuthHandler.*` | Register student, register teacher (invite code), login, logout, validate session | M1 | Musaddik |
| `services/UserService.*`, `handlers/UserHandler.*` | Self profile/password, instructor list/search/create/suspend/reset | M1 | Musaddik |
| `services/ProblemService.*`, `handlers/ProblemHandler.*` | Problem CRUD, test case CRUD, hidden-test stripping for students | M2 | Sabbir |
| `services/ContestService.*`, `handlers/ContestHandler.*` | Contest CRUD, attach/remove problems, lifecycle transitions, join, time-gated problem list | M2 | Sabbir |
| `services/DraftService.*`, `handlers/DraftHandler.*` | Draft save/load, contest heartbeat, activity event intake | M3 | Musaddik |
| `services/SubmissionService.*`, `handlers/SubmissionHandler.*` | Deadline gate, source size check, enqueue judging, fetch history/results | M4 | Musaddik |
| `services/MonitorService.*`, `handlers/MonitorHandler.*` | Contest participation summary, online/idle/disconnected status, activity logs | M6 | Musaddik |
| `services/LeaderboardService.*` | ICPC solved + penalty ranking *(P2 Stretch)* | M7 | Sabbir |
| `services/SimilarityAnalyzer.*` | C++ lexical tokenizer + k-gram Jaccard scoring *(P2 Stretch)* | M7 | Musaddik |

### 8.6 Automated Judging Engine (`include/judge/`, `src/judge/`)
| Files | Key Classes / Functions | Module | Owner |
| :--- | :--- | :---: | :--- |
| `JudgeWorkspace.hpp`, `JudgeWorkspace.cpp` | Creates `/tmp/codearena_judge/<subId>/`, writes `solution.cpp`, RAII destructor removes directory unconditionally | M5 | Musaddik |
| `CompilerRunner.hpp`, `CompilerRunner.cpp` | Runs `g++ -std=c++17 -O2 -pipe -o solution.out solution.cpp` via `execvp`, captures stderr up to 16 KiB | M5 | Musaddik |
| `OutputComparator.hpp`, `OutputComparator.cpp` | Trims per-line trailing whitespace & EOF blank lines, deterministic match check | M5 | Sabbir |
| `JudgeQueue.hpp`, `JudgeQueue.cpp` | Bounded thread-safe FIFO queue with configurable worker thread(s) | M4 / M5 | Musaddik |
| `JudgeEngine.hpp`, `JudgeEngine.cpp` | Orchestrates compile → per-test `ProcessRunner` → `OutputComparator` → verdict precedence & persistence | M5 | Musaddik |

### 8.7 Student CLI (`include/student_cli/`, `src/student_cli/`) & Teacher CLI (`include/teacher_cli/`, `src/teacher_cli/`)
| Files | Key Classes / Functions | Module | Owner |
| :--- | :--- | :---: | :--- |
| `student_cli/main.cpp`, `StudentApp.*` | CLI arg parsing (`--host`, `--port`), TCP connect, session state, authenticated dashboard loop | M0 | Alhadji |
| `student_cli/AuthMenu.*`, `ProfileMenu.*` | Self-registration, masked login, logout, profile view/edit, change password | M1 | Alhadji |
| `student_cli/ContestMenu.*`, `ProblemView.*` | List published/ended contests with countdown, join contest, view problems & sample test cases only | M2 | Alhadji |
| `student_cli/editor/KeyReader.*` | Raw ANSI key sequence parser, bracketed-paste block (`\x1b[200~`), burst detector, `SIGINT` restore | M3 | Alhadji |
| `student_cli/editor/TextBuffer.*`, `CodeEditor.*` | Line-numbered editor viewport, scrolling, auto-indent, live server timer, 30s auto-save, `:save`/`:submit`/`:problem` | M3 | Sabbir |
| `student_cli/SubmissionMenu.*` | Personal submission history, verdicts, compiler diagnostics, stretch leaderboard view | M4 / M6 | Alhadji |
| `teacher_cli/main.cpp`, `TeacherApp.*` | CLI arg parsing, TCP connect, instructor dashboard loop | M0 | Sabbir |
| `teacher_cli/AuthMenu.*`, `UserMgmtMenu.*` | Invite-code teacher registration, login, list/search/create/suspend/reset users | M1 | Sabbir |
| `teacher_cli/ProblemMenu.*`, `ContestMenu.*` | Problem CRUD, interactive & file-based public/hidden test case management, contest CRUD/publish/end | M2 | Sabbir |
| `teacher_cli/ResultsMenu.*`, `MonitorMenu.*` | Contest submission browser, source code inspector, active roster, activity logs, stretch leaderboard/similarity/export | M6 / M7 | Sabbir |

---

## 9. Cross-Platform Development Guide (macOS + Windows → Ubuntu Linux)

### 9.1 Step 0: Shared MongoDB Atlas Setup (All 3 Teammates Share One Free Cluster)
1. **Musaddik** creates a free **MongoDB Atlas M0** cluster at `cloud.mongodb.com`.
2. Under **Database Access**, create a team development user (e.g., `codearena_dev_user`) with `readWriteAnyDatabase` (or readWrite on `codearena_dev`, `codearena_demo`, `codearena_test`).
3. Under **Network Access**, add `0.0.0.0/0` ("Allow Access from Anywhere") for development & university Wi-Fi demo convenience (keeping strong password credentials strictly in `.env`).
4. Copy the Driver connection string (`C++` driver option):
   `mongodb+srv://codearena_dev_user:<PASSWORD>@<cluster>.mongodb.net/?retryWrites=true&w=majority&appName=CodeArena`
5. Share the filled `.env` privately with Sabbir and Alhadji over direct message (**NEVER commit `.env` to GitHub**).
6. Each member places `.env` in the repo root following `.env.example`:
   ```env
   CODEARENA_SERVER_HOST=0.0.0.0
   CODEARENA_SERVER_PORT=8080
   CODEARENA_MONGODB_URI=mongodb+srv://<user>:<password>@<cluster>.mongodb.net/?retryWrites=true&w=majority
   CODEARENA_DB_NAME=codearena_dev
   CODEARENA_TEACHER_INVITE_CODE=SPL1-TEAM18-TEACHER-2026
   CODEARENA_ADMIN_USERNAME=admin
   CODEARENA_ADMIN_PASSWORD=ChangeMeAdmin123!
   CODEARENA_SESSION_TTL_HOURS=12
   CODEARENA_JUDGE_WORK_DIR=/tmp/codearena_judge
   CODEARENA_COMPILER_PATH=g++
   ```
   > **Switch to Offline Local MongoDB Later**: To run offline on an Ubuntu lab PC, simply change `CODEARENA_MONGODB_URI=mongodb://127.0.0.1:27017`—zero code changes!

---

### 9.2 Native macOS Development Setup
```bash
# 1. Install Xcode Command Line Tools & Homebrew packages
xcode-select --install
brew update
brew install cmake mongo-cxx-driver nlohmann-json openssl@3 googletest

# 2. Configure & build all targets (server + both CLIs + tests)
cmake -B build -DCMAKE_BUILD_TYPE=Debug \
      -DOPENSSL_ROOT_DIR=$(brew --prefix openssl@3)
cmake --build build -j$(sysctl -n hw.ncpu)

# 3. Run unit tests
ctest --test-dir build --output-on-failure

# 4. Run server & CLIs in separate terminal tabs
./build/codearena_server --seed
./build/codearena_server
./build/teacher_cli --host 127.0.0.1 --port 8080
./build/student_cli --host 127.0.0.1 --port 8080
```
*macOS Note*: Apple Clang compiles C++17 cleanly and works identically for Modules 0–4 and 6. When verifying `JudgeEngine` memory caps (`RLIMIT_AS`), macOS ignores strict virtual-address limits on Apple Silicon, so final `MLE` verification MUST be executed on Ubuntu Linux.

---

### 9.3 Native Windows Development Setup (Visual Studio 2022 + `vcpkg` Manifest Mode)
Using **`vcpkg` manifest mode (`vcpkg.json`) + MSVC (Visual Studio 2022 Build Tools)** is the cleanest, most reliable way to build `mongo-cxx-driver` with TLS/SRV support for MongoDB Atlas natively on Windows.

**Prerequisites**:
1. Install **Visual Studio 2022 Community** (or **Build Tools for Visual Studio 2022**) with the **"Desktop development with C++"** workload (includes MSVC, Windows SDK, CMake).
2. Install **Git for Windows** and **Windows Terminal** (built into Windows 11; free on Microsoft Store for Windows 10 — strongly recommended over legacy `cmd.exe` for full ANSI colors & bracketed paste).
3. Install **`vcpkg`** once:
   ```powershell
   cd C:\dev
   git clone https://github.com/microsoft/vcpkg.git
   .\vcpkg\bootstrap-vcpkg.bat
   setx VCPKG_ROOT "C:\dev\vcpkg"
   ```
4. The repo includes **`vcpkg.json`** at root:
   ```json
   {
     "name": "codearena",
     "version-string": "0.1.0",
     "dependencies": [
       "nlohmann-json",
       "mongo-cxx-driver",
       "openssl",
       "gtest"
     ]
   }
   ```
5. **Configure & Build** (from **"Developer PowerShell for VS 2022"**):
   ```powershell
   # Full build (Server + Student CLI + Teacher CLI + Tests)
   # First configure builds vcpkg deps (~10-15 min once, then cached permanently!)
   cmake -B build -G "Visual Studio 17 2022" -A x64 `
         -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
   cmake --build build --config Debug --parallel

   # FAST CLI-ONLY BUILD (if working only on student_cli or teacher_cli — skips mongocxx!)
   cmake -B build_cli -G "Visual Studio 17 2022" -A x64 -DBUILD_SERVER=OFF `
         -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
   cmake --build build_cli --config Debug --parallel

   # Run binaries
   .\build\Debug\codearena_server.exe --seed
   .\build\Debug\codearena_server.exe
   .\build\Debug\teacher_cli.exe --host 127.0.0.1 --port 8080
   .\build\Debug\student_cli.exe --host 127.0.0.1 --port 8080
   ```
*Critical Windows Porting Rules Baked into PAL*:
- Always include `include/platform/PlatformDefs.hpp` BEFORE any OS header: it defines `#define WIN32_LEAN_AND_MEAN` and `#define NOMINMAX` (preventing `<windows.h>` from breaking `std::min`/`std::max` and `<winsock2.h>` include ordering!).
- Call `SetConsoleOutputCP(CP_UTF8)` and enable `ENABLE_VIRTUAL_TERMINAL_PROCESSING | ENABLE_VIRTUAL_TERMINAL_INPUT` at CLI startup so Unicode box-drawing (`●`, `─`, `│`) and ANSI colors render identically to macOS and Ubuntu.
- Avoid POSIX-only functions (`sleep()`, `usleep()`, `strcasecmp()`, `localtime_r()`) in shared code—use C++17 `<thread>` `std::this_thread::sleep_for`, portable helpers in `TimeUtils`, and `<filesystem>`.

---

### 9.4 Ubuntu Linux Verification & Deployment Setup (Authoritative Target)
Run after completing every milestone (especially before Jan 6 and mandatory for Module 5 Judge verification and Final Demo):

```bash
# 1. Install build tools, GCC, OpenSSL, JSON, GoogleTest, and libmongoc build prerequisites
sudo apt update
sudo apt install -y build-essential g++ cmake pkg-config git \
    libssl-dev libsasl2-dev nlohmann-json3-dev libgtest-dev curl tar

# 2. Install mongo-c-driver & mongo-cxx-driver (packaged via scripts/setup_ubuntu.sh)
#    On Ubuntu 24.04+: check `apt install libmongocxx-dev libbsoncxx-dev` first;
#    if unavailable/older on 22.04, scripts/setup_ubuntu.sh compiles the official release tarball
#    to /usr/local with -DCMAKE_CXX_STANDARD=17 in ~3 minutes.

# 3. Build & test with GCC (g++)
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure

# 4. Run full JudgeEngine adversarial test suite (AC, WA, CE, TLE, MLE, RE)
./build/tests/codearena_tests --gtest_filter="JudgeEngine*"
```

### 9.5 Continuous Integration (GitHub Actions on Ubuntu Linux)
Add `.github/workflows/ci.yml` on Day 1 so **every PR pushed from macOS or Windows is automatically compiled with GCC on Ubuntu Linux**:
- Installs `g++`, `cmake`, `nlohmann-json3-dev`, `libgtest-dev`, `libssl-dev`, and cached `mongo-cxx-driver`.
- Builds all targets (`codearena_server`, `student_cli`, `teacher_cli`, `codearena_tests`) with `-Wall -Wextra -Werror=return-type`.
- Runs unit tests (`ctest`) that do not require secret Atlas credentials.
- Result: Zero "it worked on my Mac/Windows but failed to compile on Ubuntu" surprises before presentations!

---

## 10. Comprehensive Testing & Verification Strategy

Testing happens **continuously inside every module** across 5 layers:

### Layer 1: Unit Tests (`GoogleTest` — Fast, Zero Network/DB Needed)
| Test File | What It Verifies |
| :--- | :--- |
| `test_protocol_codec.cpp` | 4-byte length-prefix encoding/decoding, big-endian conversion, fragmented TCP buffers, oversized frame (> 4 MiB) rejection, malformed JSON error handling. |
| `test_validators.cpp` | Username regex, weak password rejection (< 8 chars), `studentId` rules, invalid time/memory limits, `endTime <= startTime` rejection. |
| `test_crypto.cpp` | PBKDF2-HMAC-SHA256 verification succeeds for valid password, fails for wrong password, unique random salts produce different hashes for identical passwords, constant-time compare. |
| `test_output_comparator.cpp` | Exact match (`AC`), trailing spaces/CRLF ignored (`AC`), internal space mismatch (`WA`), missing line (`WA`), empty output handling. |
| `test_editor_buffer.cpp` | Line insertion/split/join, backspace at column 0, auto-indent, bracketed paste sequence stripping. |
| `test_leaderboard_similarity.cpp` | ICPC tie-breaker math, C++ tokenizer detecting renamed variables/comments as high similarity. |

### Layer 2: Loopback TCP Integration Tests (`127.0.0.1`)
- Spawns `TCPServer` on an ephemeral localhost port and connects multiple `TCPClient` instances concurrently.
- Verifies partial packet delivery (sending 1 byte at a time), rapid back-to-back packets (sticky-packet framing check), abrupt client disconnect without crashing server, and clean shutdown.

### Layer 3: MongoDB Atlas Database Integration Tests (`codearena_test` DB)
- Runs strictly against `CODEARENA_DB_NAME=codearena_test` (drops collections in test fixture `SetUp`/`TearDown`).
- Tests full CRUD round-trips for `UserRepository`, `SessionRepository` (revocation + expiry), `ProblemRepository` (embedded test cases), `ContestRepository` (duplicate enrollment idempotency), `DraftRepository` (upsert version increments), and `SubmissionRepository`.

### Layer 4: Feature-by-Feature Manual & Scripted E2E Acceptance Matrix

#### January 6 Progress Presentation Test Checklist (Modules 0–2)
| Test ID | Scenario | Expected Result |
| :--- | :--- | :--- |
| **T-M1-01** | Student registers `musaddik_s` (`240042102`) in `student_cli` | `201 Created`; MongoDB `users` shows salted `passwordHash`, no plaintext password. |
| **T-M1-02** | Duplicate `username` or duplicate `studentId` registration | `409 Conflict` with clear message; no duplicate document created. |
| **T-M1-03** | Teacher registers with WRONG invite code in `teacher_cli` | `403 Forbidden`; account not created. |
| **T-M1-04** | Teacher registers with VALID invite code in `teacher_cli` | `201 Created`; can log into `teacher_cli`. |
| **T-M1-05** | Cross-role login check (Student tries `teacher_cli`; Teacher tries `student_cli`) | `403 Forbidden` ("Role not permitted for this client"). |
| **T-M1-06** | Instructor suspends Student while Student is logged in; Student attempts any action | Session revoked immediately; Student receives `401`/`403` ("Account suspended"). |
| **T-M1-07** | User changes password; old password fails login, new password succeeds | Old password returns `401`; new password returns `200`. |
| **T-M2-01** | Instructor creates Problem `P101` ("Two Sum") with 1 public + 3 hidden test cases | `201 Created`; Instructor view shows 4 test cases (1 Public, 3 Hidden). |
| **T-M2-02** | Instructor creates `DRAFT` contest, attaches `P101`, checks Student CLI | Student CLI does NOT see `DRAFT` contest. |
| **T-M2-03** | Instructor publishes contest starting in future (`UPCOMING`); Student joins & requests problems | Join succeeds (`200`), but `CONTEST_GET_PROBLEMS` returns `403` ("Contest has not started"). |
| **T-M2-04** | Contest becomes `RUNNING`; Student views `P101` | Statement & public sample test case shown; **hidden test cases are completely absent from TCP JSON response** (verified by test assertion!). |
| **T-M2-05** | Instructor tries to delete `P101` while attached to active contest | `409 Conflict` ("Detach problem from active contest first"). |

### Layer 5: Adversarial Judge & Stress Tests (Ubuntu Linux — Modules 5 & 8)
- Run all 7 fixture programs in `tests/judge_fixtures/`:
  1. `ac_two_sum.cpp` → `AC` (verify runtime & memory reported)
  2. `wa_two_sum.cpp` → `WA` (verify hidden expected output NOT leaked)
  3. `ce_syntax_error.cpp` → `CE` (verify `g++` diagnostic captured)
  4. `tle_infinite_loop.cpp` (`while(true){}`) → `TLE` (killed within `timeLimitMs + grace`)
  5. `tle_sleep.cpp` (`std::this_thread::sleep_for(10s)`) → `TLE` (proves wall-clock watchdog works, not just `RLIMIT_CPU`!)
  6. `mle_huge_vector.cpp` (allocates 512 MiB under 128 MiB limit) → `MLE`
  7. `re_segfault.cpp` (`int* p = nullptr; *p = 1;`) → `RE`
- Verify `/tmp/codearena_judge/` is **empty** after every test (RAII cleanup).
- Run `scripts/test_concurrency.py` simulating 30 students logging in, fetching problems, saving drafts, and submitting solutions concurrently.

---

## 11. Agentic AI Collaboration & Repository Context Files

Because all 3 teammates will use Agentic AI coding assistants (e.g., Antigravity, Cursor, Claude Code, Copilot) to accelerate implementation, **uncoordinated AI prompting is your #1 risk**: if one teammate's AI invents `problem_id` (snake_case) while another's uses `problemId` (camelCase), integration will break right before the demo!

### 11.1 Mandatory Context & Governance Files to Create in Module 0

Create and maintain these exact files in your repository root and `docs/`:

| File | Purpose | Who Updates | When Updated |
| :--- | :--- | :--- | :--- |
| **`AGENTS.md`** *(Repo Root)* | **Primary rulebook read automatically by Agentic AI tools.** Declares C++17 standard, project layout, PAL rules (never put `#include <sys/socket.h>` outside `platform/`), strict JSON camelCase convention, "never hardcode Atlas URI", "clients never link `mongocxx`", and tells the AI to read `CONTEXT.md`, `docs/PROTOCOL.md`, and `PROGRESS.md` before coding. | Musaddik | Module 0, and whenever a global architectural rule changes |
| **`CONTEXT.md`** *(Repo Root)* | **High-signal architectural snapshot** (~150 lines max so it stays crisp in AI context windows): lists all 3 executables, exact class/layer boundaries, MongoDB collection names, current active milestone, and who owns which directories. | Musaddik | At the start & end of each Module |
| **`PROGRESS.md`** *(Repo Root)* | **Live state tracker** ("Current State"): checked/unchecked tasks per module, merged PRs, known bugs, and what is currently runnable. Prevents AI from rewriting already-finished code or assuming unbuilt services exist. | Whoever merges a PR | Inside every merged PR (2-line update!) |
| **`docs/PROTOCOL.md`** | **Single source of truth for every TCP JSON action.** Exact request JSON, response JSON, status codes, and required role (`PUBLIC`, `STUDENT`, `INSTRUCTOR`, `ADMIN`) for every single action. | Musaddik + Sabbir | **Before** coding each module (Contract Freeze) |
| **`docs/DB_SCHEMA.md`** | **Single source of truth for MongoDB collections.** Exact BSON field names, types, unique/TTL indexes, and sample documents matching `SRS.md`. | Musaddik | Whenever any collection schema changes |
| **`docs/CODING_STANDARDS.md`** | Concrete C++17 rules: naming (`PascalCase` classes, `camelCase` methods/JSON keys, `m_member` or `member_` fields), RAII, header guards (`#pragma once`), error-handling conventions, no `using namespace std;` in headers. | Musaddik | Module 0 |
| **`README.md`** *(Repo Root)* | Human-friendly onboarding guide: project overview, prerequisites & 1-command build steps for macOS, Windows (`vcpkg`), and Ubuntu Linux, `.env` setup, and run commands. | Alhadji (maintained by all) | Module 0, before Jan 6 demo, and Final release |
| **`.env.example`** | Documents every required environment variable with safe placeholder values. | Musaddik | Whenever a new config variable is added |
| **`.github/PULL_REQUEST_TEMPLATE.md`** | Checklist forcing both humans and AI-generated PRs to confirm: builds cleanly, tests pass, no `.env`/secrets leaked, `docs/PROTOCOL.md` matches, `PROGRESS.md` updated. | Musaddik | Module 0 |

*(Optional editor-specific pointers: if a teammate uses Cursor or Claude Code, add a tiny 3-line `.cursorrules` or `CLAUDE.md` that simply says: `"Read and strictly follow AGENTS.md, CONTEXT.md, docs/PROTOCOL.md, and docs/CODING_STANDARDS.md."` — avoiding duplicated instructions!)*

### 11.2 Golden Rules for Working with Agentic AI on a 3-Person Team
1. **Always Ground Every Prompt**: Start every AI coding session with:
   > *"Read `AGENTS.md`, `CONTEXT.md`, `PROGRESS.md`, `docs/PROTOCOL.md`, and `docs/CODING_STANDARDS.md`. I am implementing [Task Name] on branch `feature/...`. Only modify files under `[my owned directories]`. Do not invent new JSON fields outside `docs/PROTOCOL.md`. Write unit tests for everything you add."*
2. **One Small Vertical Slice per Prompt**: Never ask AI to "build the entire Problem & Contest module in one shot." Break it into reviewable steps (e.g., Step 1: `ProblemRepository` + Atlas CRUD test → Step 2: `ProblemService` + hidden-test stripping unit test → Step 3: `teacher_cli/ProblemMenu`).
3. **Never Trust Uncompiled AI Code**: Every AI change MUST be compiled locally and exercised with `ctest` + a live run before committing.
4. **Never Let AI Touch `.env` or Paste Real Atlas Passwords into Prompts/Docs**: Always use `.env` loaded at runtime.
5. **Human Understanding Check**: Before any presentation (especially January 6!), every member must be able to explain every line in their own PRs to supervisor **Md Atiqur Rahman**—use AI to *explain* and *accelerate*, never to produce black-box code nobody understands!

---

## 12. Critical Engineering Pitfalls & January 6 Live Demo Playbook

### 12.1 Six Real-World C++ Pitfalls Already Addressed in This Plan
1. **`mongocxx::client` Is NOT Thread-Safe**: If two client threads share one `mongocxx::client`, `codearena_server` will segfault unpredictably during a live demo! **Fix**: `DatabaseManager` uses `mongocxx::pool`, and each handler thread acquires a scoped `auto client = db.acquireClient();` entry.
2. **TCP Is a Byte Stream, Not a Message Pipe**: A single `recv()` call can return half a JSON object or two JSON objects glued together. **Fix**: Strict 4-byte big-endian length-prefix framing (`ProtocolCodec`) with loop-based `sendAll()`/`recvAll()`.
3. **Crashing in Raw Terminal Mode Breaks the User's Shell**: If `student_cli` crashes or receives `Ctrl+C` while `termios` echo is off, the presenter's terminal appears frozen/invisible. **Fix**: `RawModeGuard` RAII destructor + `SIGINT`/`SIGTERM` signal handler restoring original terminal mode unconditionally.
4. **Timezone Bugs Across Laptops**: Mac and Windows laptops in different locales produce mismatched contest start/end checks if storing local strings. **Fix**: Store and compare all timestamps strictly in **UTC Unix epoch seconds (`int64_t`)** using the **server's clock**, formatting to local time only for display in CLI.
5. **Windows `<windows.h>` Macro Collisions**: `<windows.h>` defines `min`, `max`, and `ERROR` macros that break `nlohmann/json`, `mongocxx`, and enums. **Fix**: `PlatformDefs.hpp` sets `#define NOMINMAX`, `#define WIN32_LEAN_AND_MEAN`, and avoids naming any enum value `ERROR` (use `StatusCode::Error` or `ResponseStatus::Failure`).
6. **University Wi-Fi Blocking Atlas / Local Ports**: Some campus networks block outbound port `27017` (MongoDB Atlas) or client-to-client LAN traffic! **Fix**: Test MongoDB Atlas connectivity from the university network 24 hours before January 6; keep a backup mobile hotspot ready AND verify `127.0.0.1` single-machine multi-terminal demo mode + optional local `mongod` backup!

---

### 12.2 January 6 Progress Presentation — Live Demo Runbook (8–10 Minutes)

Presenters run 3 split terminals (or 3 laptops on hotspot/LAN) connected to the pre-verified `codearena_demo` database on MongoDB Atlas:

1. **Architecture & Progress Intro (1.5 min — Musaddik)**:
   - Show repository structure, GitHub PR/commit history across all 3 members, Ubuntu CI green badge, and start `codearena_server` showing live connection to **MongoDB Atlas** (`[INFO] Connected to MongoDB Atlas (codearena_demo) — Indexes verified`, `[INFO] Listening on 0.0.0.0:8080`).
2. **Live Demo Part A — Authentication & User Management (3 min — Musaddik & Alhadji)**:
   - **Alhadji** launches `student_cli`: self-registers a fresh student (`demo_student`, ID `240042199`, masked password), attempts duplicate registration (shows `409 Conflict`), logs in successfully, updates profile, and shows role isolation by failing to log into `teacher_cli` (`403 Forbidden`).
   - **Musaddik** briefly shows MongoDB Atlas web dashboard (Compass/Atlas UI) proving the newly registered user exists in `users` with a salted PBKDF2 hash (no plaintext) and active session in `sessions`.
   - **Sabbir** launches `teacher_cli`: demonstrates wrong invite code rejection (`403`), registers/logs in as Instructor, lists registered students, suspends `demo_student` (showing immediate session rejection on `student_cli`), then reactivates `demo_student`.
3. **Live Demo Part B — Problem & Contest Management (3.5 min — Sabbir & Alhadji)**:
   - **Sabbir** in `teacher_cli`: creates a new problem (`P103 — Maximum Subarray`) with time/memory limits, attaches 1 public sample test case and 2 hidden test cases, creates a contest (`C2026_DEMO`), attaches `P101` + `P103`, shows `DRAFT` is invisible to students, then switches status to `PUBLISHED` (`RUNNING`).
   - **Alhadji** in `student_cli`: lists active contests (showing server-synchronized countdown), joins `C2026_DEMO`, opens `P103`, displays clean formatted statement + **only the 1 public sample test case** (explicitly highlighting that the 2 hidden test cases remain server-side only), and demonstrates an `UPCOMING` contest rejecting early problem access (`403`).
4. **Automated Tests & Next Steps (1.5 min — Musaddik)**:
   - Run `ctest --output-on-failure` live showing all unit & security tests passing (PBKDF2, TCP framing, RBAC, hidden-test redaction).
   - Briefly present the upcoming modules from the roadmap: Module 3 (Integrated Raw ANSI Editor + Auto-Save) → Module 4 & 5 (Submission + Ubuntu POSIX `JudgeEngine`) → Module 6 (Instructor Monitoring).
