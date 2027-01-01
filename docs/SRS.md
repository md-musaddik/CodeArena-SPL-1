# Software Requirements Specification (SRS)
## CodeArena — A CLI-Based Programming & Instructor-Controlled Assessment Platform in C++17

---

### Document Control

| Field | Details |
| :--- | :--- |
| **Project Title** | CodeArena: A CLI-Based Programming & Instructor-Controlled Assessment Platform in C++17 |
| **Course** | SWE 4304 — Software Project Lab I (SPL I) |
| **Team** | Team 18 |
| **Team Members** | 1. **Md Musaddik Ibna Solimullah** (ID: `240042102`) — Team Leader<br>2. **Iftakha Al Sabbir** (ID: `240042147`)<br>3. **Mouhamadou Alhadji Ibrahima Baba** (ID: `240042160`) |
| **Project Supervisor** | Md Atiqur Rahman |
| **Document Version** | 1.0 (Implementation Baseline) |
| **Standard Alignment** | IEEE Std 830 / ISO/IEC/IEEE 29148 |
| **Immediate Milestone** | **January 6 Progress Presentation** — Modules 0, 1 (Authentication & User Management), and 2 (Problem & Contest Management) |

---

## Table of Contents

1. [Introduction](#1-introduction)
2. [Overall Description](#2-overall-description)
3. [System Architecture & External Interface Requirements](#3-system-architecture--external-interface-requirements)
4. [Data Requirements & MongoDB Schema Specification](#4-data-requirements--mongodb-schema-specification)
5. [Functional Requirements](#5-functional-requirements)
6. [Use-Case Specifications](#6-use-case-specifications)
7. [Non-Functional Requirements](#7-non-functional-requirements)
8. [Security, Sandboxing & Academic Integrity Boundaries](#8-security-sandboxing--academic-integrity-boundaries)
9. [Requirements Traceability Matrix (Module & Priority Mapping)](#9-requirements-traceability-matrix-module--priority-mapping)
10. [Appendices: Verdicts, Status Codes & Glossary](#10-appendices-verdicts-status-codes--glossary)

---

## 1. Introduction

### 1.1 Purpose
This Software Requirements Specification (SRS) defines the complete functional, non-functional, interface, data, security, and operational requirements for **CodeArena**, a native C++17 command-line programming practice and supervised university assessment platform. It reconciles the project proposal presentation and the SWE 4304 proposal report into a single authoritative engineering specification that guides implementation, team task division, automated/manual verification, and agentic AI-assisted coding.

### 1.2 Scope
CodeArena provides a lightweight, deterministic, terminal-native client-server environment tailored to university programming laboratories and local competitive programming assessments. It replaces heavyweight browser-based judges and manual grading workflows with:
- **Student CLI (`student_cli`)**: A role-specific terminal client for student registration/login, contest discovery and joining, problem reading, integrated C++17 code editing with automatic draft saving and paste deterrence, solution submission, and personal verdict/history inspection.
- **Teacher CLI (`teacher_cli`)**: A role-specific terminal client for instructor authentication, user management, problem bank authoring with public and hidden test cases, contest scheduling and lifecycle control, submission review, and participant activity monitoring.
- **Central C++17 Application Server (`codearena_server`)**: A multi-client TCP server enforcing authentication, role-based access control (RBAC), server-authoritative contest deadlines, draft persistence, activity logging, MongoDB Atlas persistence via `mongocxx`, and dispatching submissions to the Automated Judging Engine.
- **Automated C++17 Judging Engine (`JudgeEngine`)**: A server-side evaluation component that compiles C++17 source code via `g++ -std=c++17`, executes binaries against hidden test cases under OS resource limits (`fork()`, `exec()`, `setrlimit()` on Ubuntu Linux), compares outputs, and emits deterministic verdicts (`AC`, `WA`, `TLE`, `MLE`, `RE`, `CE`).

### 1.3 Product Release Scope Classification
To keep delivery predictable and aligned with academic milestones, every requirement is classified into one of three release tiers:
1. **Priority P0 — Progress Presentation Deliverable (Target: January 6)**:
   - Foundation: Cross-platform TCP transport, length-prefixed JSON protocol, MongoDB Atlas persistence via `mongocxx`, CLI menu/screen shell.
   - **Authentication & User Management (Student + Teacher)**: Student self-registration, invite-code-gated Teacher registration, initial Admin/Teacher seed utility, login/logout, salted PBKDF2 password hashing, session token validation, RBAC, profile management, and Instructor user listing/status control.
   - **Problem & Contest Management**: Problem CRUD, public & hidden test case management (hidden tests strictly masked from students), contest creation/scheduling/lifecycle transitions, attaching/removing problems, and student contest enrollment & viewing.
2. **Priority P1 — Core MVP Deliverable (Course Requirement)**:
   - Integrated raw-mode CLI code editor (`termios` / Win32 VT + ANSI escape codes) with contest countdown timer, in-editor bracketed-paste restriction, and periodic automatic draft saving & crash recovery.
   - End-to-end solution submission pipeline with server-side deadline enforcement.
   - Automated GCC C++17 Judging Engine with Linux POSIX process isolation (`fork`/`exec`/`setrlimit`) and verdicts (`AC`, `WA`, `TLE`, `MLE`, `RE`, `CE`).
   - Student submission history, Instructor result inspection, and basic Instructor contest monitoring (`activity_logs`).
3. **Priority P2 — Stretch Goals (Post-MVP Contingent Enhancements)**:
   - Live real-time Instructor monitoring view.
   - Dynamic contest leaderboard with ranking rules and tie-breakers.
   - Token-based C++ source-code similarity analysis to flag candidate pairs for manual instructor review.
   - Advanced session event analytics and exportable summary reports.

### 1.4 Definitions, Acronyms, and Abbreviations
| Term | Definition |
| :--- | :--- |
| **AC / WA / TLE / MLE / RE / CE** | Accepted / Wrong Answer / Time Limit Exceeded / Memory Limit Exceeded / Runtime Error / Compilation Error |
| **BSON** | Binary JSON format used internally by MongoDB and `bsoncxx` |
| **CLI** | Command-Line Interface |
| **CRUD** | Create, Read, Update, Delete |
| **MVP** | Minimum Viable Product |
| **PAL** | Platform Abstraction Layer (isolates OS-specific socket, console, and process calls) |
| **PBKDF2** | Password-Based Key Derivation Function 2 (HMAC-SHA256) |
| **POSIX** | Portable Operating System Interface (IEEE Std 1003.1) |
| **RBAC** | Role-Based Access Control (`STUDENT`, `INSTRUCTOR`, `ADMIN`) |
| **TCP** | Transmission Control Protocol |
| **TTL** | Time-To-Live (automatic MongoDB document expiration) |
| **VT** | Virtual Terminal (ANSI escape sequence mode supported on Linux, macOS, and Windows 10/11 Console) |

### 1.5 References
1. CodeArena Project Proposal Presentation (`CodeArena Project Proposal (3).pptx`, Team 18).
2. CodeArena SPL-I Project Proposal Report (`CodeArena SPL-I Project Proposal Report (2).pdf`, Team 18, SWE 4304).
3. ISO/IEC 14882:2017 — Information Technology — Programming Languages — C++17.
4. IEEE Std 1003.1-2017 — POSIX.1 Base Specifications.
5. MongoDB Server Manual & Official MongoDB C++ Driver (`mongocxx` / `bsoncxx`) Documentation.
6. GNU Compiler Collection (`g++`) Reference Manual.

---

## 2. Overall Description

### 2.1 Product Perspective
CodeArena is a standalone, self-contained three-executable client-server system backed by a shared MongoDB database:
- Only `codearena_server` communicates directly with MongoDB (`mongocxx`). Clients (`student_cli`, `teacher_cli`) **never** connect directly to MongoDB and **never** receive database credentials or hidden test cases.
- All client-server exchanges traverse TCP sockets using a strict length-prefixed UTF-8 JSON application protocol.
- During active team development and the January 6 progress demonstration, `codearena_server` connects to a **shared MongoDB Atlas free-tier cloud cluster** via a configurable `CODEARENA_MONGODB_URI` environment variable. For offline laboratory deployment or final Ubuntu verification, changing `CODEARENA_MONGODB_URI` to `mongodb://127.0.0.1:27017` switches seamlessly to a local `mongod` instance with zero code modifications.

### 2.2 User Classes and Characteristics
| Stakeholder / Role | Client Executable | Privileges & Responsibilities |
| :--- | :--- | :--- |
| **Student (`STUDENT`)** | `student_cli` | Self-registers using a unique username and institutional Student ID; logs in; browses/joins published or active contests; reads problem statements & public sample test cases; writes C++17 code in the integrated CLI editor with auto-save; submits solutions before server-enforced deadlines; views own submission history and verdicts. |
| **Instructor (`INSTRUCTOR`)** | `teacher_cli` | Registers via invite code or is created by an Admin/seed utility; authors/edits/deletes problems and public/hidden test cases; creates, schedules, publishes, and ends contests; attaches problems to contests; lists/inspects/manages student accounts; views all submissions, verdicts, activity logs, and monitoring reports. |
| **Administrator (`ADMIN`)** | `teacher_cli` + Seed Utility | Superset of `INSTRUCTOR` privileges; bootstrapped via initial seed command/script; can create/suspend/reactivate Instructor or Student accounts and reset user passwords. |
| **Course Evaluators / TAs** | `teacher_cli` (`INSTRUCTOR` role) | Reviews reproducible automated verdicts, submission timestamps, and audit trails for lab grading. |

### 2.3 Operating Environment & Cross-Platform Strategy
The team develops natively on **macOS** and **Windows** workstations while maintaining **Ubuntu Linux** as the authoritative target environment for POSIX judging and final deployment:
- **Production & Authoritative Judge Verification Target**: **Ubuntu Linux (22.04 / 24.04 LTS)** with GCC (`g++` ≥ 11, C++17), CMake (≥ 3.20), native POSIX sockets (`sys/socket.h`), POSIX `termios.h`, POSIX process controls (`fork`, `execvp`, `waitpid`, `setrlimit`), OpenSSL, and `mongocxx`.
- **Native macOS Development Environment**: macOS (Apple Silicon / Intel) with Clang or Homebrew GCC, CMake, Homebrew `mongo-cxx-driver` & `openssl`, POSIX sockets, POSIX `termios.h`, and POSIX `fork`/`exec` (with strict `RLIMIT_AS` MLE enforcement verified on Ubuntu Linux).
- **Native Windows Development Environment**: Windows 10/11 with MSVC (Visual Studio 2022) + `vcpkg` manifest dependencies (`mongo-cxx-driver`, `nlohmann-json`, `openssl`, `gtest`), Winsock2 (`ws2_32`) abstracted behind the Platform Abstraction Layer (PAL), Windows Console Virtual Terminal API (`SetConsoleMode` with `ENABLE_VIRTUAL_TERMINAL_PROCESSING` and `ENABLE_VIRTUAL_TERMINAL_INPUT`) for raw mode and ANSI rendering, and Windows Terminal recommended for full ANSI & bracketed-paste support. On Windows, the Judge Engine supports local compilation/smoke testing via a Windows process runner adapter, while full resource-limited POSIX judging (`setrlimit`) is verified on Ubuntu Linux.

### 2.4 Design and Implementation Constraints
1. **Language Standard**: Strict C++17 (`-std=c++17` / `/std:c++17`), avoiding non-standard compiler extensions outside the isolated `platform/` layer.
2. **Database Technology**: Retained **MongoDB via official `mongocxx` C++ driver** (per Proposal Report Section 9 & Section 16 supervisor feedback evaluation).
3. **Zero TUI Framework Dependency**: Custom terminal control using raw mode (`termios` on POSIX, Win32 Console VT on Windows) and ANSI escape codes—no `ncurses` or third-party TUI frameworks.
4. **Single-Language Judging**: Judging engine evaluates **C++17** submissions only (`g++ -std=c++17 -O2 -Wall`).
5. **Client Isolation**: `student_cli` and `teacher_cli` must compile cleanly without linking `mongocxx` or `bsoncxx`.
6. **Secret Hygiene**: MongoDB Atlas connection URIs and teacher registration invite codes must never be committed to Git; they are loaded exclusively from environment variables / `.env`.

### 2.5 Assumptions and Dependencies
- Reliable internet access is available during development and the January 6 progress demonstration to reach MongoDB Atlas (`mongodb+srv://`).
- For live multi-machine demonstrations over a local network, the server host machine exposes a configurable TCP port (default `8080`) reachable by client machines (or all three processes run on `127.0.0.1` for single-laptop demo).
- System clocks on client machines may drift; therefore, **the central server clock (UTC) is the single source of truth** for contest start times, end times, countdown deltas, and submission deadlines.
- On the judge host (Ubuntu Linux), `g++` is installed and accessible via `PATH` or `CODEARENA_COMPILER_PATH`.

---

## 3. System Architecture & External Interface Requirements

### 3.1 Logical Component Architecture

```mermaid
flowchart LR
    subgraph Clients["CLI Frontends (No DB Dependency)"]
        SCLI["student_cli\n(Menus, Raw ANSI Editor,\nAuto-Save, TCPClient)"]
        TCLI["teacher_cli\n(Admin/Contest/Problem\nMenus, Monitor, TCPClient)"]
    end

    subgraph Server["codearena_server (Central C++17 Application Server)"]
        TCPS["TCPServer\n(PAL: POSIX / Winsock2)"]
        ROUTER["RequestRouter &\nAuth/RBAC Middleware"]
        CTRL["Domain Services\n(Auth, User, Problem,\nContest, Draft, Submission,\nMonitor)"]
        JUDGE["JudgeEngine\n(g++ Compile + POSIX\nfork/exec/setrlimit)"]
        DBM["DatabaseManager\n(mongocxx::pool)"]
    end

    DB[("MongoDB Atlas / Local mongod\nusers | sessions | problems\ncontests | drafts\nsubmissions | activity_logs")]

    SCLI <-->|"Length-Prefixed JSON\nover TCP"| TCPS
    TCLI <-->|"Length-Prefixed JSON\nover TCP"| TCPS
    TCPS --> ROUTER --> CTRL
    CTRL --> DBM
    CTRL --> JUDGE
    DBM <-->|"mongocxx / TLS"| DB
```

### 3.2 User Interfaces (Terminal / CLI)
- **Layout Standards**:
  - Consistent ANSI-styled headers showing current application (`CodeArena Student CLI` / `CodeArena Teacher CLI`), logged-in username, role, connection status, and (during contests) remaining server-synchronized countdown timer (`[Timer: HH:MM:SS]`).
  - Clear numbered menus and prompt cues; invalid menu input never crashes the client and always re-prompts cleanly with a descriptive error.
  - Password entry **must mask characters** (echo disabled or `*` displayed) using the Platform Terminal Control layer.
  - Minimum supported terminal viewport: **80 columns × 24 rows**; gracefully adapts to larger terminal sizes.
- **Integrated CLI Editor UI (Student CLI — Module 3)**:
  - Top bar: Problem ID, Title, Time/Memory Limits, and Contest Timer `[Timer: HH:MM:SS]`.
  - Main viewport: Line-numbered source code editing buffer (`01 | #include <iostream>`) with cursor navigation (arrow keys, Home/End, PageUp/PageDown), insertion, Backspace/Delete, Enter with auto-indentation, and scrolling.
  - Bottom status bar: Auto-save indicator (`● Auto-Save: Saved (HH:MM:SS)` / `● Unsaved Changes`), cursor position (`Ln X, Col Y`), and command shortcuts (`Ctrl+S` Save Draft, `Ctrl+U` Submit Solution, `Ctrl+Q` Exit Editor with confirmation, `:save`, `:submit`, `:quit`).

### 3.3 Communications Interfaces (TCP Wire Protocol)
1. **Transport**: Stream-oriented TCP (IPv4, default port `8080`, configurable via CLI flag `--port` or `.env`).
2. **Message Framing**: Because TCP is a byte stream (not message-delimited), every packet MUST be framed to eliminate partial-read and sticky-packet corruption:
   - **Header (4 bytes)**: Unsigned 32-bit integer (`uint32_t`) in network byte order (big-endian via `htonl`/`ntohl`) representing the exact byte length $N$ of the UTF-8 JSON body.
   - **Body ($N$ bytes)**: UTF-8 encoded JSON object.
   - **Maximum Frame Size**: `4,194,304` bytes (4 MiB). Any frame declaring $N = 0$ or $N > 4\text{ MiB}$ MUST be rejected immediately and the offending connection safely closed.
3. **Request Envelope Schema**:
   ```json
   {
     "requestId": "req-1735689600-1",
     "action": "PROBLEM_CREATE",
     "token": "a9f8c1...",
     "payload": { }
   }
   ```
4. **Response Envelope Schema**:
   ```json
   {
     "requestId": "req-1735689600-1",
     "status": "OK",
     "code": 200,
     "message": "Problem created successfully.",
     "data": { }
   }
   ```
   - `status` is strictly `"OK"` or `"ERROR"`.
   - `code` follows HTTP-like semantics (`200` OK, `201` Created, `400` Bad Request / Validation Error, `401` Unauthorized / Invalid Token, `403` Forbidden / Role Denied, `404` Not Found, `409` Conflict / Duplicate, `422` Unprocessable / Deadline Expired, `500` Internal Server Error, `503` Service Unavailable).

### 3.4 Software & Hardware Interfaces
- **MongoDB Atlas / `mongocxx`**: `codearena_server` initializes exactly one `mongocxx::instance` at startup and manages thread-safe access via `mongocxx::pool`.
- **GCC Compiler Subprocess**: Invoked via direct argument array (`execvp("g++", argv)`)—**never** via `system()` or `/bin/sh -c`—eliminating shell command injection vectors.
- **File System Interface**: Uses C++17 `std::filesystem` for isolated per-submission judge directories (`/tmp/codearena_judge/<submissionId>/`) with guaranteed RAII cleanup after evaluation.

---

## 4. Data Requirements & MongoDB Schema Specification

The five core collections defined in the project proposal (`users`, `problems`, `contests`, `submissions`, `activity_logs`) are preserved and complemented by two dedicated operational collections (`sessions` for revocable TTL auth tokens, and `drafts` for high-frequency auto-saves).

### 4.1 `users` Collection
| Field | BSON Type | Constraints / Notes |
| :--- | :--- | :--- |
| `_id` | ObjectId | Primary key |
| `userId` | String | Unique UUID / formatted ID (e.g., `USR-0001`), **unique index** |
| `username` | String | Lowercase alphanumeric + `_`, 3–32 chars, **unique index** |
| `fullName` | String | 2–100 chars |
| `role` | String | Enum: `"STUDENT"`, `"INSTRUCTOR"`, `"ADMIN"` |
| `studentId` | String (optional) | Institutional ID (e.g., `240042102`), **unique sparse index** (required for `STUDENT`) |
| `department` | String (optional) | Department name (e.g., `"SWE"`, required for `INSTRUCTOR`) |
| `passwordHash` | String | Hex-encoded PBKDF2-HMAC-SHA256 digest (100,000 iterations) |
| `passwordSalt` | String | Hex-encoded 16-byte cryptographically random salt |
| `status` | String | Enum: `"ACTIVE"`, `"SUSPENDED"` (default `"ACTIVE"`) |
| `enrolledContests` | Array\<String\> | Contest IDs joined by student |
| `managedContests` | Array\<String\> | Contest IDs created/managed by instructor |
| `createdAt` | Int64 | UTC Unix timestamp (seconds) |
| `updatedAt` | Int64 | UTC Unix timestamp (seconds) |

### 4.2 `sessions` Collection
| Field | BSON Type | Constraints / Notes |
| :--- | :--- | :--- |
| `_id` | ObjectId | Primary key |
| `token` | String | 64-char hex cryptographically random token (32 bytes), **unique index** |
| `userId` | String | Reference to `users.userId`, **indexed** |
| `role` | String | Cached role at login (`"STUDENT"`, `"INSTRUCTOR"`, `"ADMIN"`) |
| `clientType` | String | `"STUDENT_CLI"` or `"TEACHER_CLI"` |
| `createdAt` | Date | UTC BSON Date |
| `lastActiveAt` | Date | Updated on requests/heartbeats |
| `expiresAt` | Date | **MongoDB TTL index** (`expireAfterSeconds: 0`) for automatic cleanup |
| `isRevoked` | Bool | Set to `true` on logout or account suspension |

### 4.3 `problems` Collection
| Field | BSON Type | Constraints / Notes |
| :--- | :--- | :--- |
| `_id` | ObjectId | Primary key |
| `problemId` | String | Unique readable ID (e.g., `P101`), **unique index** |
| `title` | String | 3–120 chars |
| `statement` | String | Plain-text problem description |
| `inputFormat` | String | Input specification |
| `outputFormat` | String | Output specification |
| `constraints` | String | Mathematical/data constraints text |
| `difficulty` | String | Enum: `"EASY"`, `"MEDIUM"`, `"HARD"` |
| `tags` | Array\<String\> | Topic labels (e.g., `["arrays", "dp"]`) |
| `timeLimitMs` | Int32 | Execution time limit in milliseconds (range: `100` – `10000`, default `1000`) |
| `memoryLimitKb` | Int32 | Memory limit in KiB (range: `16384` – `1048576`, default `262144` = 256 MiB) |
| `createdBy` | String | Instructor `userId`, **indexed** |
| `testCases` | Array\<Document\> | Embedded subdocuments: `{ testCaseId: String, inputData: String, expectedOutput: String, isHidden: Bool, order: Int32 }` |
| `createdAt` | Int64 | UTC Unix timestamp |
| `updatedAt` | Int64 | UTC Unix timestamp |

> **Critical Security Rule**: Whenever `PROBLEM_GET` or `CONTEST_GET_PROBLEMS` responds to a `STUDENT` session, the server **MUST filter out** every test case where `isHidden == true` before serializing JSON.

### 4.4 `contests` Collection
| Field | BSON Type | Constraints / Notes |
| :--- | :--- | :--- |
| `_id` | ObjectId | Primary key |
| `contestId` | String | Unique readable ID (e.g., `C101`), **unique index** |
| `title` | String | 3–120 chars |
| `description` | String | Contest instructions and rules |
| `createdBy` | String | Instructor `userId`, **indexed** |
| `startTime` | Int64 | UTC Unix timestamp (seconds), **indexed** |
| `endTime` | Int64 | UTC Unix timestamp (seconds), must satisfy `endTime > startTime` |
| `status` | String | Enum: `"DRAFT"`, `"PUBLISHED"`, `"ENDED"` (effective live state computed from `status` + server `now` vs `startTime`/`endTime`) |
| `problemIds` | Array\<String\> | Ordered list of attached `problems.problemId` |
| `enrolledStudents` | Array\<Document\> | `{ userId: String, studentId: String, username: String, joinedAt: Int64 }` |
| `allowLateSubmission` | Bool | Default `false` |
| `createdAt` | Int64 | UTC Unix timestamp |
| `updatedAt` | Int64 | UTC Unix timestamp |

### 4.5 `drafts` Collection
| Field | BSON Type | Constraints / Notes |
| :--- | :--- | :--- |
| `_id` | ObjectId | Primary key |
| `userId` | String | Student `userId` |
| `contestId` | String | Contest ID |
| `problemId` | String | Problem ID |
| `sourceCode` | String | Latest saved C++17 source buffer (max 256 KiB) |
| `savedAt` | Int64 | Server UTC timestamp |
| `version` | Int32 | Monotonically incremented draft counter |
| **Index** | Compound Unique | `{ userId: 1, contestId: 1, problemId: 1 }` |

### 4.6 `submissions` Collection
| Field | BSON Type | Constraints / Notes |
| :--- | :--- | :--- |
| `_id` | ObjectId | Primary key |
| `submissionId` | String | Unique ID (e.g., `SUB-20260106-0001`), **unique index** |
| `contestId` | String | Indexed with `submittedAt` |
| `problemId` | String | Indexed |
| `userId` | String | Student `userId`, indexed |
| `studentId` | String | Denormalized institutional student ID for fast grading views |
| `sourceCode` | String | Submitted C++17 code |
| `language` | String | `"cpp17"` |
| `submittedAt` | Int64 | Authoritative server UTC timestamp |
| `verdict` | String | `"PENDING"`, `"JUDGING"`, `"AC"`, `"WA"`, `"TLE"`, `"MLE"`, `"RE"`, `"CE"`, `"REJECTED_LATE"` |
| `compilerOutput` | String | Truncated `g++` stderr diagnostics (max 16 KiB) |
| `executionTimeMs` | Int32 | Max runtime across executed test cases |
| `memoryUsedKb` | Int32 | Peak memory usage across executed test cases |
| `passedTestCases` | Int32 | Count of passed test cases |
| `totalTestCases` | Int32 | Total evaluated test cases |
| `testCaseResults` | Array\<Document\> | `{ testCaseId: String, isHidden: Bool, verdict: String, timeMs: Int32, memoryKb: Int32 }` |

### 4.7 `activity_logs` Collection
| Field | BSON Type | Constraints / Notes |
| :--- | :--- | :--- |
| `_id` | ObjectId | Primary key |
| `logId` | String | Unique log identifier |
| `contestId` | String (optional) | Associated contest ID, **indexed** |
| `userId` | String | Associated user ID, **indexed** |
| `username` | String | Denormalized username |
| `eventType` | String | `"LOGIN"`, `"LOGOUT"`, `"CONTEST_JOIN"`, `"DRAFT_SAVED"`, `"SUBMISSION"`, `"PASTE_ATTEMPT"`, `"UNEXPECTED_DISCONNECT"`, `"RECONNECT"`, `"ADMIN_ACTION"` |
| `details` | String | Human-readable metadata (e.g., `"Blocked bracketed paste (142 chars) on P102"`) |
| `timestamp` | Int64 | Server UTC timestamp, **indexed descending** |

---

## 5. Functional Requirements

### 5.1 Module 1: Authentication & User Management (Priority: P0 — January 6 Target)

| ID | Requirement | Acceptance Criteria |
| :--- | :--- | :--- |
| **FR-AUTH-01** | **Student Self-Registration** | A user in `student_cli` can register with `username`, `fullName`, `studentId`, and `password` (min 8 chars). The server validates format and uniqueness of `username` and `studentId`, generates a random 16-byte salt, stores the PBKDF2-HMAC-SHA256 hash, assigns role `STUDENT`, and returns HTTP-style code `201`. Duplicate `username` or `studentId` returns `409`. |
| **FR-AUTH-02** | **Invite-Code-Gated Teacher Registration** | A user in `teacher_cli` can register with `username`, `fullName`, `department`, `password`, and `inviteCode`. The server compares `inviteCode` against `CODEARENA_TEACHER_INVITE_CODE` (constant-time comparison). Invalid invite code returns `403`. Valid invite code creates an `INSTRUCTOR` account and returns `201`. |
| **FR-AUTH-03** | **Initial Admin/Teacher Seeding** | Running `codearena_server --seed` (or the provided seed script) idempotently creates an initial `ADMIN` / `INSTRUCTOR` account defined in `.env` (`CODEARENA_ADMIN_USERNAME`, `CODEARENA_ADMIN_PASSWORD`) if it does not already exist. |
| **FR-AUTH-04** | **Role-Validated Login** | `AUTH_LOGIN` verifies `username`, `password`, `status == "ACTIVE"`, and `clientType` compatibility (`student_cli` accepts `STUDENT`; `teacher_cli` accepts `INSTRUCTOR` or `ADMIN`). On success, the server creates a 32-byte random hex token in `sessions` with a configurable expiry (default 12 hours), logs a `LOGIN` event in `activity_logs`, and returns the token and user profile (never returning `passwordHash` or `passwordSalt`). |
| **FR-AUTH-05** | **Suspended Account Rejection** | Attempting to log in or send requests with an account whose `status` is `"SUSPENDED"` is rejected with `403` and an explanatory message. |
| **FR-AUTH-06** | **Logout & Session Revocation** | `AUTH_LOGOUT` marks the active session `isRevoked = true`, logs a `LOGOUT` event, and clears the client's local session state. Subsequent requests using that token return `401`. |
| **FR-AUTH-07** | **Session Validation & RBAC Middleware** | Every protected action validates the request `token` against `sessions` (exists, `!isRevoked`, `expiresAt > now`) and verifies that the session's `role` is authorized for that action. Unauthorized calls return `401`; insufficient role calls return `403`. |
| **FR-USER-01** | **View Own Profile** | Authenticated Students and Instructors can view their profile (`userId`, `username`, `fullName`, `role`, `studentId`/`department`, `status`, enrolled/managed contests). |
| **FR-USER-02** | **Update Own Profile** | Authenticated users can update their `fullName` (and `department` for Instructors). Changing `role`, `username`, or `studentId` via self-update is disallowed. |
| **FR-USER-03** | **Change Own Password** | Authenticated users can change their password by supplying `currentPassword` and `newPassword` (min 8 chars). Server verifies `currentPassword`, generates a fresh salt + PBKDF2 hash, updates MongoDB, and optionally revokes other sessions. |
| **FR-USER-04** | **Instructor User Listing & Search** | Authenticated `INSTRUCTOR`/`ADMIN` users in `teacher_cli` can list all users with optional filters by `role` (`STUDENT`, `INSTRUCTOR`, `ALL`), `status`, or substring match on `username`/`studentId`/`fullName`. |
| **FR-USER-05** | **Instructor Direct Account Creation** | Authenticated `INSTRUCTOR`/`ADMIN` users can directly create a `STUDENT` account (and `ADMIN` can create an `INSTRUCTOR` account) from `teacher_cli` without needing self-registration. |
| **FR-USER-06** | **Account Suspension, Reactivation & Password Reset** | Authenticated `INSTRUCTOR`/`ADMIN` users can suspend or reactivate a `STUDENT` account (`USER_SET_STATUS`) and reset a student's password (`USER_RESET_PASSWORD`). Suspending an account immediately revokes all active sessions for that user. `ADMIN` can perform the same actions on `INSTRUCTOR` accounts. |

---

### 5.2 Module 2: Problem & Contest Management (Priority: P0 — January 6 Target)

| ID | Requirement | Acceptance Criteria |
| :--- | :--- | :--- |
| **FR-PROB-01** | **Create Problem** | Authenticated `INSTRUCTOR`/`ADMIN` can create a problem specifying `title`, `statement`, `inputFormat`, `outputFormat`, `constraints`, `difficulty` (`EASY`/`MEDIUM`/`HARD`), `tags`, `timeLimitMs` (100–10000), and `memoryLimitKb` (16384–1048576). Server generates a unique `problemId` (e.g., `P101`) and persists it in `problems`. |
| **FR-PROB-02** | **Edit Problem** | Problem creator (or `ADMIN`) can update problem metadata, statement, and execution limits. Validation rules identical to `FR-PROB-01` apply. |
| **FR-PROB-03** | **Delete Problem** | Problem creator (or `ADMIN`) can delete a problem only if it is not currently referenced by an active/published contest (or must detach it first); returns `409` with clear warning if attached to an active contest. |
| **FR-PROB-04** | **Attach Test Cases (Public & Hidden)** | Instructor can add one or more test cases (`inputData`, `expectedOutput`, `isHidden`) to a problem via interactive CLI input or by loading local `.in`/`.out` files from `teacher_cli` (which reads the files and sends their text inside the JSON payload). Each test case gets a unique `testCaseId`. |
| **FR-PROB-05** | **View & Delete Test Cases** | Instructor can list all public and hidden test cases for a problem and delete a test case by `testCaseId`. |
| **FR-PROB-06** | **Problem Bank Listing & Filtering** | Instructor can list all problems in the problem bank with filters by `difficulty`, `tag`, or `createdBy`, displaying ID, title, difficulty, limits, and public/hidden test-case counts. |
| **FR-PROB-07** | **Role-Filtered Problem Viewing** | When an Instructor fetches a problem (`PROBLEM_GET`), all details and test cases are returned. When a Student fetches a problem (only permitted if the problem belongs to an active/ended contest the student is enrolled in), **hidden test cases (`isHidden: true`) are strictly omitted** from the server response. |
| **FR-CONT-01** | **Create Contest** | Authenticated `INSTRUCTOR`/`ADMIN` can create a contest with `title`, `description`, `startTime`, `endTime` (validated `endTime > startTime`), initial `status` (`DRAFT` or `PUBLISHED`), and `allowLateSubmission` (default `false`). Server generates unique `contestId` (e.g., `C101`), persists in `contests`, and appends to the instructor's `managedContests`. |
| **FR-CONT-02** | **Update & Delete Contest** | Creator (or `ADMIN`) can edit contest title, description, and schedule. A contest with existing submissions cannot be hard-deleted (returns `409`). |
| **FR-CONT-03** | **Attach / Remove Problems in Contest** | Instructor can attach existing `problemId`s to a contest (validating existence and preventing duplicates) and remove problems before the contest starts. |
| **FR-CONT-04** | **Contest Lifecycle Transitions & Server Clock State** | Contests have explicit administrative status (`DRAFT`, `PUBLISHED`, `ENDED`) and server-computed live phase: `DRAFT` (hidden from students), `UPCOMING` (`PUBLISHED` & `now < startTime`), `RUNNING` (`PUBLISHED` & `startTime <= now <= endTime`), and `ENDED` (`status == ENDED` or `now > endTime`). Instructors can manually publish (`DRAFT` → `PUBLISHED`) or force-end (`PUBLISHED` → `ENDED`) a contest at any time. |
| **FR-CONT-05** | **List Contests (Role-Scoped)** | Instructors see all contests (including `DRAFT`). Students see only `PUBLISHED` and `ENDED` contests, with server-computed live phase and server remaining/countdown seconds. |
| **FR-CONT-06** | **Student Join / Enroll in Contest** | An authenticated `STUDENT` can join a `PUBLISHED` (`UPCOMING` or `RUNNING`) contest (`CONTEST_JOIN`). Joining is idempotent (re-joining returns success without duplicating enrollment). Enrollment updates `contests.enrolledStudents`, `users.enrolledContests`, and logs a `CONTEST_JOIN` event. |
| **FR-CONT-07** | **View Contest Problems (Student Access Control)** | A `STUDENT` requesting problems of a contest (`CONTEST_GET_PROBLEMS`) receives the ordered problem list **only if**: (a) the student is enrolled, and (b) server time satisfies `now >= startTime` (i.e., contest is `RUNNING` or `ENDED`). Requesting problems before `startTime` returns `403` ("Contest has not started yet"). |
| **FR-CONT-08** | **Instructor Contest Overview** | Instructor can inspect a contest's full configuration, attached problems (with test case counts), server clock status, and list of enrolled students. |

---

### 5.3 Module 3: Integrated CLI Code Editor & Auto-Save (Priority: P1 — Core MVP)

| ID | Requirement | Acceptance Criteria |
| :--- | :--- | :--- |
| **FR-EDIT-01** | **Raw-Mode Terminal Code Editor** | Within `student_cli`, selecting a problem inside a `RUNNING` contest opens an integrated full-screen terminal editor using custom raw mode (`termios` on Linux/macOS, Win32 Console VT on Windows) and ANSI rendering. |
| **FR-EDIT-02** | **Core Editing Operations** | Editor supports line numbers, vertical/horizontal scrolling, arrow/Home/End/PageUp/PageDown movement, character insertion, Backspace/Delete, Enter with indentation carry-over, Tab (4 spaces), and clean screen restoration on exit (including on `SIGINT`/`SIGTERM`). |
| **FR-EDIT-03** | **Server-Synchronized Contest Timer** | Editor header displays a live countdown timer `[Timer: HH:MM:SS]` seeded from the server's `remainingSeconds` and periodically synchronized via `CONTEST_HEARTBEAT`. When the timer hits `00:00:00`, the editor alerts the student and disables submission. |
| **FR-EDIT-04** | **Automatic Periodic Draft Saving** | While the editor buffer is dirty (modified since last save), the client automatically transmits `DRAFT_SAVE` to the server every **30 seconds** (configurable) and on explicit `Ctrl+S` / `:save`. The status bar displays `● Auto-Save: Saved (HH:MM:SS)` on acknowledgement or an offline warning if disconnected. |
| **FR-EDIT-05** | **Crash & Disconnect Draft Recovery** | Whenever a student opens a problem in the editor (including after unexpected terminal crash or reconnect), `student_cli` invokes `DRAFT_LOAD`. If a server draft exists, it restores the exact latest source code buffer; otherwise, it loads a default C++17 starter template (`#include <bits/stdc++.h>` / `#include <iostream>`). |
| **FR-EDIT-06** | **In-Editor Paste Restriction (Deterrence)** | Editor enables terminal bracketed-paste mode (`\x1b[?2004h`). Any text arriving inside `\x1b[200~ ... \x1b[201~` (or exceeding a rapid burst heuristic threshold, e.g. >15 chars in <20 ms) is blocked from insertion, shows a visible status warning ("Paste restricted during supervised contest"), and dispatches a `PASTE_ATTEMPT` event to `activity_logs`. |
| **FR-EDIT-07** | **Problem Statement Split/Toggle View** | From inside the editor, the student can toggle (`Ctrl+P` or `:problem`) a read-only overlay displaying the problem statement, constraints, and sample input/output without losing editor buffer state. |

---

### 5.4 Module 4: Solution Submission & Deadline Validation (Priority: P1 — Core MVP)

| ID | Requirement | Acceptance Criteria |
| :--- | :--- | :--- |
| **FR-SUB-01** | **Submit Solution from Editor or Menu** | Student triggers submission via `Ctrl+U` / `:submit` inside the editor (with confirmation prompt). The client saves the latest draft and sends `SUBMISSION_CREATE` containing `contestId`, `problemId`, and `sourceCode`. |
| **FR-SUB-02** | **Server-Authoritative Deadline Enforcement** | Upon receiving `SUBMISSION_CREATE`, the server checks: (1) valid student session, (2) student enrolled in `contestId`, (3) `problemId` belongs to `contestId`, (4) contest status is `PUBLISHED`, and (5) `startTime <= serverNow <= endTime` (unless `allowLateSubmission == true`). If expired, the server rejects with `422` ("Contest deadline expired"), optionally logs the late attempt, and does **not** invoke the judge. |
| **FR-SUB-03** | **Source Size & Sanity Validation** | Submissions with empty source code or exceeding `262,144` bytes (256 KiB) are rejected with `400`. |
| **FR-SUB-04** | **Persistent Submission Lifecycle** | Valid submissions are immediately persisted in `submissions` with `verdict: "PENDING"`, transitioned to `"JUDGING"` when picked up by `JudgeEngine`, and updated atomically upon completion with final verdict, runtime, memory, compiler diagnostics, and per-test results. |
| **FR-SUB-05** | **Immediate Verdict Delivery** | After judging completes, `SUBMISSION_CREATE` (or subsequent `SUBMISSION_GET` polling) returns the verdict summary (`verdict`, `executionTimeMs`, `memoryUsedKb`, `passedTestCases/totalTestCases`, and `compilerOutput` for `CE`) to `student_cli`. |

---

### 5.5 Module 5: Automated C++17 Judging Engine (Priority: P1 — Core MVP)

| ID | Requirement | Acceptance Criteria |
| :--- | :--- | :--- |
| **FR-JDG-01** | **Isolated Temporary Workspace** | For each submission, `JudgeEngine` creates a unique temporary directory `<judgeWorkDir>/<submissionId>/`, writes `solution.cpp`, compiles to `solution.out`, and guarantees complete directory deletion via RAII guard after evaluation (even on errors/exceptions). |
| **FR-JDG-02** | **GCC C++17 Compilation** | Compiles `solution.cpp` using `g++ -std=c++17 -O2 -pipe -o solution.out solution.cpp` invoked directly via `execvp` (no shell). Compilation itself is bounded by a compilation timeout (e.g., 15 seconds) and output cap. Non-zero compiler exit code yields verdict `CE` with captured stderr (truncated to 16 KiB). |
| **FR-JDG-03** | **Sequential Hidden & Public Test Execution** | Executes the compiled binary against every test case of the problem in order, feeding `inputData` to child `stdin` via pipe and capturing `stdout` via pipe (with bounded output size, e.g., 10 MiB, to prevent output-bomb DoS). |
| **FR-JDG-04** | **POSIX Resource Limits (Ubuntu Linux Production)** | Before `execv` in the forked child process on Linux, `JudgeEngine` applies `setrlimit`: `RLIMIT_CPU` (derived from `timeLimitMs`), `RLIMIT_AS` (`memoryLimitKb * 1024`), `RLIMIT_FSIZE` (output file cap), and `RLIMIT_CORE` (0, disable core dumps). The parent also enforces a wall-clock timeout guard (`timeLimitMs + graceMs`) sending `SIGKILL` to catch sleeping/blocked programs. |
| **FR-JDG-05** | **Deterministic Verdict Assignment** | For each test case, verdicts are assigned in strict precedence order: (1) Wall-clock or `SIGXCPU` exceeded → `TLE`; (2) `SIGKILL`/`SIGSEGV` due to memory cap or peak RSS > `memoryLimitKb` → `MLE`; (3) Non-zero exit code or unhandled termination signal (`SIGSEGV`, `SIGFPE`, `SIGABRT`) → `RE`; (4) Output comparison mismatch → `WA`; (5) Output matches → `AC`. Overall submission verdict is the first non-`AC` verdict encountered (short-circuit evaluation), or `AC` if all test cases pass. |
| **FR-JDG-06** | **Normalized Output Comparison** | Output comparison ignores trailing whitespace on each line and trailing blank lines at EOF (standard online-judge token/line normalization) while preserving internal spacing and case sensitivity. |
| **FR-JDG-07** | **Hidden Test Case Confidentiality** | Student-facing responses NEVER expose hidden test case `inputData`, `expectedOutput`, or actual program stdout on hidden tests—only the test index/count and verdict (`WA on test #4`). |
| **FR-JDG-08** | **Concurrency & Queue Safety** | Multiple concurrent student submissions are serialized or bounded by a configurable worker pool (default 1–2 judge workers) so simultaneous compilations/executions cannot exhaust server CPU/RAM. |

---

### 5.6 Module 6: Submission History & Basic Instructor Monitoring (Priority: P1 — Core MVP)

| ID | Requirement | Acceptance Criteria |
| :--- | :--- | :--- |
| **FR-MON-01** | **Student Submission History** | Authenticated Student can list their own submissions (filtered optionally by `contestId` or `problemId`), viewing `submissionId`, problem, timestamp, `verdict`, runtime, memory, and test count, plus inspect compiler diagnostics for their own `CE` submissions. |
| **FR-MON-02** | **Instructor Contest Submissions View** | Authenticated Instructor can view all submissions for a contest, filterable by `studentId`, `problemId`, or `verdict`, and inspect full source code and per-test results of any submission. |
| **FR-MON-03** | **Active Participant Status Tracking** | Server tracks each connected/recently active student per contest via `sessions.lastActiveAt` and `CONTEST_HEARTBEAT`. When a student's TCP socket drops unexpectedly without `AUTH_LOGOUT`, the server records an `UNEXPECTED_DISCONNECT` event in `activity_logs`. |
| **FR-MON-04** | **Basic Instructor Monitoring Dashboard (CLI)** | In `teacher_cli`, selecting "Monitor Contest" displays: contest phase & remaining time, enrolled count vs. currently active count, per-student status table (`ONLINE` / `IDLE` / `DISCONNECTED`, last activity time, submission count, solved count, warning/paste flag count). |
| **FR-MON-05** | **Activity Log Inspection** | Instructor can query `activity_logs` for a contest (filterable by `userId` or `eventType`, e.g., `PASTE_ATTEMPT`, `UNEXPECTED_DISCONNECT`) sorted newest-first. |

---

### 5.7 Module 7: Stretch Goals (Priority: P2 — Post-MVP Contingent)

| ID | Requirement | Acceptance Criteria |
| :--- | :--- | :--- |
| **FR-STR-01** | **Live Auto-Refreshing Teacher Monitor** | `teacher_cli` provides a live-updating monitoring mode that refreshes contest participation, incoming verdicts, and alert events every 3–5 seconds over TCP until the instructor exits (`q`). |
| **FR-STR-02** | **Dynamic Contest Leaderboard** | `LEADERBOARD_GET` computes ranked standings per contest using ICPC-style rules: primary sort by distinct problems solved (`AC`) descending; tie-breaker by total penalty time (minutes from `contest.startTime` to first `AC` + 20 minutes per non-`CE` failed attempt prior to first `AC`) ascending. Accessible to Instructors anytime and to Students for active/ended contests. |
| **FR-STR-03** | **Token-Based Code Similarity Analysis** | `SIMILARITY_RUN_CHECK` lexically tokenizes `AC` (or latest) submissions for a given `(contestId, problemId)`, strips comments/whitespace, normalizes identifiers/literals, computes pairwise Jaccard / k-gram Winnowing similarity scores, and flags pairs exceeding a configurable threshold (e.g., ≥ 80%) strictly as **instructor review indicators** (never auto-penalizing). |
| **FR-STR-04** | **Result & Summary Export** | Instructor can export contest results / leaderboard / activity summary from `teacher_cli` to a local `.csv` or `.txt` file for academic grading records. |

---

## 6. Use-Case Specifications

All five primary use cases from the proposal report are formalized below, with explicit extension to cover registration and user management:

| UC ID | Use Case | Primary Actor(s) | Preconditions | Main Success Flow | Postconditions |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **UC-01** | **User Registration, Authentication & User Management** | Student, Instructor, Admin | Server running & connected to MongoDB Atlas. | 1. Student registers (`student_cli`) or Instructor registers with invite code (`teacher_cli`).<br>2. User logs in; server validates credentials, active status, and role-to-CLI match.<br>3. Server issues session token & unlocks role menu.<br>4. Instructor optionally lists, creates, suspends, or resets student accounts. | Authenticated session recorded in `sessions`; audit event in `activity_logs`. |
| **UC-02** | **Problem Authoring & Contest Management** | Instructor | Instructor authenticated in `teacher_cli`. | 1. Instructor creates problem with statement, limits, and public/hidden test cases.<br>2. Instructor creates contest (`startTime`, `endTime`), attaches problems, and sets status `PUBLISHED`.<br>3. Instructor verifies contest overview and enrolled roster. | Problem, hidden test cases, and contest persisted in MongoDB. |
| **UC-03** | **Joining Contest & Integrated Code Editing** | Student | Student authenticated; contest `PUBLISHED` & `RUNNING`. | 1. Student lists contests, joins target contest, and selects a problem.<br>2. `student_cli` loads existing draft (or starter template) into raw-mode ANSI editor with countdown timer.<br>3. Student edits C++17 code; paste attempts are blocked & logged; drafts auto-save every 30s. | Latest source draft durably saved in `drafts` and recoverable after crash/disconnect. |
| **UC-04** | **Solution Submission & Automated Judging** | Student, `JudgeEngine` | Student inside active contest with C++17 code. | 1. Student submits solution.<br>2. Server validates session, enrollment, and `serverNow <= endTime`.<br>3. `JudgeEngine` compiles via `g++ -std=c++17` and runs hidden tests with `setrlimit`.<br>4. Server saves verdict & metrics to `submissions` and returns result to Student CLI. | Final verdict (`AC`/`WA`/`TLE`/`MLE`/`RE`/`CE`) persisted and visible. |
| **UC-05** | **Contest Monitoring & Result Viewing** | Instructor, Student | Contest has participants/submissions. | 1. Student views personal submission history and verdicts.<br>2. Instructor inspects participant status, `activity_logs`, submission code/verdicts, and (P2) leaderboard & similarity flags. | Up-to-date audit trail and evaluation summaries rendered in terminal. |

---

## 7. Non-Functional Requirements

### 7.1 Performance
- **NFR-PERF-01**: Non-judging TCP requests (auth, problem/contest CRUD, draft save, history queries) shall complete within **≤ 300 ms** on a local network (excluding external MongoDB Atlas WAN RTT, targeting ≤ 600 ms total with Atlas).
- **NFR-PERF-02**: `codearena_server` shall handle at least **30 concurrent TCP client connections** (a full university programming lab section) without dropping frames or starving active editor heartbeats while judging runs.
- **NFR-PERF-03**: CLI editor keystroke latency shall remain **< 30 ms** for files up to 2,000 lines of C++ code.
- **NFR-PERF-04**: All frequent MongoDB query predicates (`users.username`, `users.studentId`, `sessions.token`, `problems.problemId`, `contests.contestId`, `drafts.{userId,contestId,problemId}`, `submissions.contestId`, `activity_logs.contestId`) shall be backed by indexes created automatically at server startup.

### 7.2 Security
- **NFR-SEC-01**: Passwords shall never be stored or logged in plaintext; all passwords use per-user 16-byte cryptographic salts with PBKDF2-HMAC-SHA256 (≥ 100,000 iterations).
- **NFR-SEC-02**: Session tokens shall contain at least 256 bits of cryptographic randomness (`OpenSSL RAND_bytes`) and expire automatically via MongoDB TTL indexes.
- **NFR-SEC-03**: Hidden test cases shall never be transmitted to `STUDENT` sessions under any API endpoint.
- **NFR-SEC-04**: Server-side RBAC checks shall enforce role permissions on every request regardless of which CLI binary initiated the socket connection.
- **NFR-SEC-05**: Compiler and binary execution shall never invoke a shell interpreter (`system`, `popen`), preventing OS command injection via filenames or metadata.
- **NFR-SEC-06**: Connection credentials (`CODEARENA_MONGODB_URI`, `CODEARENA_TEACHER_INVITE_CODE`) shall be injected via `.env`/environment variables excluded from Git via `.gitignore`.
- **NFR-SEC-07**: Malformed JSON, oversized frames (> 4 MiB), or unexpected EOF on any client socket shall terminate only that client handler thread/session and never crash `codearena_server`.

### 7.3 Reliability & Availability
- **NFR-REL-01**: Auto-save drafts shall protect students from losing more than 30 seconds of work upon accidental terminal closure or network blip.
- **NFR-REL-02**: `DatabaseManager` shall use `mongocxx::pool` for safe concurrent database access across worker threads.
- **NFR-REL-03**: Temporary judge directories shall be cleaned up unconditionally via RAII even when compilation fails, a student binary crashes, or an exception occurs.
- **NFR-REL-04**: Server shall handle `SIGINT`/`SIGTERM` gracefully—stopping listener acceptance, closing sockets cleanly, and flushing logs.

### 7.4 Portability & Buildability
- **NFR-PORT-01**: Core modules (`common`, `student_cli`, `teacher_cli`, `codearena_server` core) shall build cleanly via CMake on **macOS**, **Windows (MSVC + vcpkg)**, and **Ubuntu Linux (GCC)**.
- **NFR-PORT-02**: All OS-specific APIs (POSIX sockets vs. Winsock2, `termios` vs. Win32 Console VT, POSIX `fork`/`exec`/`setrlimit` vs. Windows dev adapter) shall be isolated inside `include/platform/` and `src/platform/`.
- **NFR-PORT-03**: `student_cli` and `teacher_cli` shall compile independently without requiring `mongocxx` (`-DBUILD_SERVER=OFF` supported in CMake).
- **NFR-PORT-04**: Authoritative POSIX judging behavior (`TLE`, `MLE`, `RE`, `CE`, `WA`, `AC`) shall be verified on **Ubuntu Linux** with GCC (`g++ -std=c++17`).

### 7.5 Maintainability & Usability
- **NFR-MAINT-01**: Codebase shall follow strict C++17 RAII resource management (no raw owning `new`/`delete`, RAII wrappers for sockets, file descriptors, terminal state, and temp directories).
- **NFR-MAINT-02**: Every public class and protocol handler shall have concise header documentation and unit/integration test coverage.
- **NFR-USAB-01**: Every CLI menu shall provide clear navigation breadcrumbs, back/cancel options (`0`), and non-cryptic human-readable error messages.
- **NFR-USAB-02**: Contest timestamps shall display cleanly in local human-readable format (`YYYY-MM-DD HH:MM`) on the CLI while always being transmitted and stored in UTC epoch seconds to avoid timezone mismatches across teammates' machines.

---

## 8. Security, Sandboxing & Academic Integrity Boundaries

Consistent with Proposal Report Section 9 and Section 10.3, CodeArena explicitly documents its technical boundaries so evaluators and instructors have realistic expectations:
1. **Process-Level Isolation vs. Kernel Containers**: `fork()`, `execvp()`, and `setrlimit()` enforce CPU time, virtual memory, output file size, and process isolation in temporary working directories. They do **not** provide full container-grade syscall filtering (e.g., Linux namespaces, cgroups v2, `seccomp-bpf`), which are documented as future hardening enhancements.
2. **Client-Side Paste Restrictions**: Bracketed-paste blocking and burst-input detection operate strictly within the `student_cli` terminal process. They deter casual copy-pasting during supervised university lab exams but cannot prevent OS-level window switching or external tool usage without lab-level supervision.
3. **Monitoring & Similarity Indicators**: `activity_logs` (`PASTE_ATTEMPT`, `UNEXPECTED_DISCONNECT`) and stretch-goal token similarity flags serve strictly as **supporting review indicators for instructors**, never as automated proof of academic misconduct.
4. **Transport Encryption Scope**: Database traffic between `codearena_server` and MongoDB Atlas is TLS-encrypted by default via `mongodb+srv://`. Client-to-server TCP sockets operate over trusted local university lab networks in MVP; adding OpenSSL TLS wrapping to the client-server TCP socket is documented as an optional security hardening upgrade.

---

## 9. Requirements Traceability Matrix (Module & Priority Mapping)

| Module | Milestone | Priority | Covered Requirements | Primary Owner |
| :--- | :--- | :--- | :--- | :--- |
| **Module 0: Foundation (PAL, TCP Protocol, MongoDB Atlas, CMake, CLI Shell)** | **Jan 6 Demo** | P0 | NFR-PORT-01..03, NFR-PERF-04, NFR-REL-02, NFR-SEC-06..07 | Musaddik (Lead) + All |
| **Module 1: Authentication & User Management (Student + Teacher)** | **Jan 6 Demo** | P0 | FR-AUTH-01..07, FR-USER-01..06, NFR-SEC-01..02, NFR-SEC-04 | Musaddik (Server/Auth/DB) + Alhadji (Student CLI) + Sabbir (Teacher CLI) |
| **Module 2: Problem & Contest Management** | **Jan 6 Demo** | P0 | FR-PROB-01..07, FR-CONT-01..08, NFR-SEC-03, NFR-USAB-02 | Sabbir (Lead) + Musaddik (Server/DB Review) + Alhadji (Student Contest Views) |
| **Module 3: Integrated CLI Editor, Timer & Auto-Save** | Core MVP | P1 | FR-EDIT-01..07, NFR-PERF-03, NFR-REL-01 | Sabbir (Editor Core) + Alhadji (Terminal UI/Paste UX) + Musaddik (Draft API/DB) |
| **Module 4: Solution Submission & Deadline Enforcement** | Core MVP | P1 | FR-SUB-01..05 | Musaddik (Server/Validation) + Alhadji (Student Submit UX) |
| **Module 5: Automated C++17 Judging Engine (`g++` + POSIX)** | Core MVP | P1 | FR-JDG-01..08, NFR-SEC-05, NFR-REL-03, NFR-PORT-04 | Musaddik (Judge Core & Linux POSIX) + Sabbir (Output Comparator & Test Runner) |
| **Module 6: Submission History & Basic Instructor Monitoring** | Core MVP | P1 | FR-MON-01..05 | Sabbir (Teacher Monitor/Results) + Alhadji (Student History & E2E Tests) + Musaddik (Disconnect/Log Hooks) |
| **Module 7: Leaderboard, Similarity Analysis & Exports** | Stretch | P2 | FR-STR-01..04 | Sabbir (Leaderboard/Export) + Musaddik (Tokenizer/Similarity) + Alhadji (CLI Rendering/Tests) |
| **Module 8: Ubuntu Verification, Stress Testing & Final Polish** | Final Demo | P1 | NFR-PERF-01..02, NFR-PORT-04, NFR-REL-04 | All (Musaddik Lead) |

---

## 10. Appendices: Verdicts, Status Codes & Glossary

### 10.1 Standardized Judge Verdicts
| Code | Name | Meaning |
| :--- | :--- | :--- |
| `PENDING` | Pending | Accepted by server; queued for judging |
| `JUDGING` | Judging | Currently compiling or executing test cases |
| `AC` | Accepted | Compiled cleanly and matched expected output on all test cases within limits |
| `WA` | Wrong Answer | Executed cleanly within limits, but output differed from expected output |
| `TLE` | Time Limit Exceeded | Exceeded problem `timeLimitMs` (CPU or wall-clock limit) |
| `MLE` | Memory Limit Exceeded | Exceeded problem `memoryLimitKb` |
| `RE` | Runtime Error | Non-zero exit code or crash signal (`SIGSEGV`, `SIGFPE`, `SIGABRT`) |
| `CE` | Compilation Error | `g++ -std=c++17` failed to compile source code |
| `REJECTED_LATE` | Rejected (Late) | Submission arrived after server-authoritative contest `endTime` |

### 10.2 Application Protocol Error Codes
| Code | Meaning | Example Trigger |
| :--- | :--- | :--- |
| `200` | OK | Successful query, login, update, delete |
| `201` | Created | Account registered, problem/contest/submission created |
| `400` | Bad Request | Missing required JSON field, invalid limits, password < 8 chars |
| `401` | Unauthorized | Missing, expired, or revoked session token; wrong password |
| `403` | Forbidden | Student calling teacher action; invalid teacher invite code; account suspended; accessing contest before start |
| `404` | Not Found | Unknown `problemId`, `contestId`, `userId`, or `submissionId` |
| `409` | Conflict | Duplicate `username` or `studentId`; deleting problem attached to active contest |
| `422` | Unprocessable | Contest deadline expired; contest not published/active |
| `500` | Internal Error | Unexpected database or judge infrastructure failure |
