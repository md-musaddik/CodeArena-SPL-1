# PROGRESS.md — Live Module & Task Tracker

> **Rule**: Every merged PR updates the relevant checklist item below in 1–2 lines so teammates and AI assistants always know the exact current state of `develop`.

---

## Current Active Milestone: Milestone 1 — January 6 Progress Presentation (`v0.1-progress-demo`)

### Module 0: Project Foundation & Infrastructure
- [x] Repository initialized, connected to GitHub (`md-musaddik/CodeArena-SPL-1`), `main` & `develop` branches set up *(Musaddik)*
- [x] Governance & AI context docs created (`AGENTS.md`, `CONTEXT.md`, `PROGRESS.md`, `README.md`, `docs/*`) *(Musaddik)*
- [x] Multi-target `CMakeLists.txt` (`-DBUILD_SERVER=ON/OFF`), `vcpkg.json`, `.env.example`, GitHub Actions Ubuntu CI *(Musaddik)*
- [x] Platform Abstraction Layer: `PlatformDefs.hpp`, `SocketUtils` (POSIX + Winsock2), `TerminalControl` (POSIX + Win32 VT) *(Musaddik)*
- [x] Common utilities: `EnvConfig`, `Logger`, `TimeUtils`, `IdGenerator`, `ConsoleUI` *(Musaddik)*
- [x] Wire protocol: `ProtocolTypes.hpp`, `Packet.hpp`, `ProtocolCodec` (4-byte big-endian framed JSON) *(Musaddik)*
- [x] Network layer: `TCPClient` & multi-threaded `TCPServer` *(Musaddik)*
- [x] Database core: `DatabaseManager` (`mongocxx::pool` + `ping()` + `ensureIndexes()`) *(Musaddik)*
- [x] Server core: `RequestRouter`, `ApplicationServer`, `PING` health-check endpoint, `src/server/main.cpp` *(Musaddik)*
- [x] CLI skeletons: `student_cli` & `teacher_cli` connecting to server & verifying `PING` *(Musaddik)*
- [x] Module 0 GoogleTest suite: `test_protocol_codec.cpp`, `test_tcp_loopback.cpp` *(Musaddik)*
- [ ] Provision shared MongoDB Atlas M0 cluster & distribute `.env` to team *(Musaddik — manual cloud setup)*
- [ ] Install local CMake / `mongocxx` toolchain on all 3 machines & verify full build *(All)*

feature/m1-models-and-teacher-cli
### Module 1: Authentication & User Management (Student + Teacher) — **NEXT**
- [ ] Domain models (`include/common/models/User.hpp`, `Session.hpp`, `ActivityLog.hpp`) *(Sabbir / Musaddik — `User.hpp/.cpp` built & tested; `Session.hpp` & `ActivityLog.hpp` pending)*
- [ ] Input validators (`include/common/Validators.hpp`) *(Alhadji)*
- [ ] `PasswordHasher` (OpenSSL PBKDF2-HMAC-SHA256 + random salt + 256-bit session token) *(Musaddik)*
- [ ] `UserRepository`, `SessionRepository`, `ActivityLogRepository` *(Musaddik)*
- [ ] `AuthMiddleware`, `AuthService`, `UserService`, `AuthHandler`, `UserHandler`, `SeedRunner` (`--seed`) *(Musaddik)*
- [x] `teacher_cli` AuthMenu (invite-code register, login, logout) & UserMgmtMenu *(Sabbir — built cleanly with `-DBUILD_SERVER=OFF`)*

### Module 1: Authentication & User Management (Student + Teacher) — **IN PROGRESS**
- [ ] Domain models (`include/common/models/User.hpp`, `Session.hpp`, `ActivityLog.hpp`) *(Sabbir / Musaddik)*
- [ ] Input validators (`include/common/Validators.hpp`) *(Alhadji)*
- [x] `PasswordHasher` (OpenSSL PBKDF2-HMAC-SHA256 100k iterations + 16B random salt + 32B random session token + `CRYPTO_memcmp`) *(Musaddik)*
- [x] `UserRepository`, `SessionRepository` (BSON Date TTL), `ActivityLogRepository` *(Musaddik)*
- [x] `AuthMiddleware`, `AuthService`, `UserService`, `AuthHandler`, `UserHandler`, `SeedRunner` (`--seed`), and all 12 Module 1 server routes registered in `ApplicationServer` *(Musaddik)*
- [x] Crypto unit tests (`tests/unit/test_crypto.cpp`) passing in `ctest` *(Musaddik)*
- [ ] `teacher_cli` AuthMenu (invite-code register, login, logout) & UserMgmtMenu *(Sabbir)*
develop
- [ ] `student_cli` AuthMenu (self-register, login, logout) & ProfileMenu *(Alhadji)*
- [ ] Module 1 integration & RBAC tests (`test_auth_rbac.cpp`) *(Alhadji)*

### Module 2: Problem & Contest Management — **NEXT AFTER M1**
- [x] Domain models (`include/common/models/Problem.hpp`, `Contest.hpp`) *(Sabbir — built & verified with `ModelTest`)*
- [ ] `ProblemRepository`, `ProblemService` (with hidden-test stripping for students), `ProblemHandler` *(Sabbir)*
- [ ] `ContestRepository`, `ContestService` (CRUD, lifecycle, server clock phase, join, time-gate), `ContestHandler` *(Sabbir)*
- [ ] Wire `ProblemHandler` & `ContestHandler` in `ApplicationServer` + security audit *(Musaddik)*
- [ ] `teacher_cli` ProblemMenu & ContestMenu *(Sabbir)*
- [ ] `student_cli` ContestMenu & ProblemView *(Alhadji)*
- [ ] Module 2 tests (including hidden-test non-leak test) + Jan 6 demo seed dataset *(Alhadji)*

---

## Upcoming Milestones (Post-Jan 6)
- [ ] **Module 3**: Integrated CLI Code Editor, Countdown Timer, Bracketed-Paste Block & Auto-Save Drafts
- [ ] **Module 4**: Solution Submission Pipeline & Server Deadline Enforcement
- [ ] **Module 5**: Automated C++17 Judging Engine (`g++` + Linux POSIX `fork`/`exec`/`setrlimit`)
- [ ] **Module 6**: Submission History & Basic Instructor Monitoring (`v1.0-mvp`)
- [ ] **Module 7**: Stretch Goals — Dynamic Leaderboard, Token Similarity Analysis, Export
- [ ] **Module 8**: Ubuntu Linux Final Verification, Concurrency Stress Testing & Polish (`v1.1-final`)
