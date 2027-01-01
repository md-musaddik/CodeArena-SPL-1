# CONTEXT.md — Live Architectural Snapshot of CodeArena

## Project Identity
- **Name**: CodeArena — A CLI-Based Programming & Instructor-Controlled Assessment Platform in C++17
- **Course**: SWE 4304 (SPL I), Team 18 | **Supervisor**: Md Atiqur Rahman
- **Repo**: `https://github.com/md-musaddik/CodeArena-SPL-1.git`
- **Workload Split**: Musaddik (45%, Team Lead) / Sabbir (30%, Core Features & Teacher CLI) / Alhadji (25%, Student CLI, Terminal UI & QA)

## Active Milestone
- **Target**: **January 6 Progress Presentation (`v0.1-progress-demo`)**
- **Required Modules**:
  - **Module 0 (Foundation)**: CMake, PAL, TCP length-prefixed JSON protocol, MongoDB Atlas (`mongocxx::pool`), CLI skeletons, GoogleTest.
  - **Module 1 (Auth & User Management)**: Student self-registration, invite-code Teacher registration, `--seed` admin bootstrap, PBKDF2-HMAC-SHA256 hashing, TTL sessions, RBAC, User Management (`teacher_cli` + `student_cli`).
  - **Module 2 (Problem & Contest Management)**: Problem CRUD, public + hidden test cases (hidden strictly stripped for students), Contest CRUD & lifecycle (`DRAFT`/`PUBLISHED`/`ENDED`), server-clock phase (`UPCOMING`/`RUNNING`/`ENDED`), enrollment, time-gated problem viewing.

## Executables & Target Graph
```text
codearena_common (static lib: PAL + models + JSON wire protocol + ConsoleUI + TCPClient/TCPServer)
 ├── student_cli       (NO mongocxx, NO OpenSSL — builds with -DBUILD_SERVER=OFF)
 ├── teacher_cli       (NO mongocxx, NO OpenSSL — builds with -DBUILD_SERVER=OFF)
 ├── codearena_tests   (GoogleTest unit & loopback integration tests)
 └── codearena_server  (links mongocxx + bsoncxx + OpenSSL::Crypto — builds when -DBUILD_SERVER=ON)
```

## Architecture Summary
1. **Transport**: TCP with 4-byte unsigned big-endian length header + UTF-8 JSON body (max 4 MiB). Implemented in `ProtocolCodec`, `TCPClient`, `TCPServer`.
2. **Server Pipeline**: `TCPServer` (1 thread per connection) → `ProtocolCodec::decodeRequest` → `RequestRouter::dispatch` → `AuthMiddleware` (session + role check) → `Handler` → `Service` → `Repository` (`DatabaseManager::acquireClient()`).
3. **Database**: Shared **MongoDB Atlas M0** during dev & Jan 6 demo via `.env` (`CODEARENA_MONGODB_URI`). Collections: `users`, `sessions`, `problems`, `contests`, `drafts`, `submissions`, `activity_logs`.
4. **Cross-Platform Strategy**: Native macOS (Homebrew) + Native Windows (Visual Studio 2022 + `vcpkg`) for daily development via PAL (`include/platform/`); **Ubuntu Linux (GCC)** for CI and authoritative POSIX `JudgeEngine` (`fork`/`exec`/`setrlimit`) verification.

## Key Reference Documents
- Full Requirements: `docs/SRS.md`
- Full Plan & Workflow: `docs/IMPLEMENTATION_PLAN.md`
- Wire Protocol (Frozen): `docs/PROTOCOL.md`
- Database Schemas: `docs/DB_SCHEMA.md`
- C++17 Conventions: `docs/CODING_STANDARDS.md`
- Live Status: `PROGRESS.md`
