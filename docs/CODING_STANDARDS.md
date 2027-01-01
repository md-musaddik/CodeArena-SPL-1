# CodeArena C++17 Coding Standards (`CODING_STANDARDS.md`)

## 1. General C++17 Rules
- **Standard**: Strict ISO C++17 (`-std=c++17` on GCC/Clang, `/std:c++17` on MSVC).
- **Header Guards**: Always use `#pragma once`.
- **Namespaces**: Wrap all project code inside `namespace codearena` (and sub-namespaces like `codearena::platform`, `codearena::protocol`, `codearena::db`, `codearena::server`, `codearena::ui`).
- **No `using namespace std;` in headers** (prefer explicit `std::` everywhere).
- **RAII Everywhere**: Never use raw owning `new` / `delete`. Use `std::unique_ptr`, `std::shared_ptr`, and RAII guards (`SocketInitializer`, `RawModeGuard`, `JudgeWorkspace`, `std::lock_guard`).

## 2. Naming Conventions
| Construct | Style | Example |
| :--- | :--- | :--- |
| Classes / Structs / Enums | `PascalCase` | `TCPServer`, `ProblemService`, `UserRole` |
| Functions / Methods | `camelCase` | `sendRequest()`, `ensureIndexes()` |
| Member Variables | `camelCase_` (trailing underscore) | `socketFd_`, `dbName_`, `isRunning_` |
| Local Variables / Params | `camelCase` | `contestId`, `payloadBytes` |
| Constants / Enum Values | `kPascalCase` or `PascalCase` | `kMaxFrameBytes`, `UserRole::Student` |
| JSON & BSON Keys | `camelCase` | `"problemId"`, `"timeLimitMs"`, `"isHidden"` |
| Files | `PascalCase.hpp` / `PascalCase.cpp` | `ProtocolCodec.hpp`, `SocketUtilsPosix.cpp` |

## 3. Cross-Platform (PAL) Rules
- Include `"platform/PlatformDefs.hpp"` FIRST if using platform types.
- NEVER put `#ifdef _WIN32` in `services/`, `handlers/`, `database/`, or CLI menus — isolate OS code inside `include/platform/` and `src/platform/`.
- NEVER name an enum value `ERROR`, `DELETE`, `MIN`, or `MAX` (collides with Windows macros).
- Use `codearena::TimeUtils` instead of raw `localtime()`/`gmtime()`.
- Use `std::this_thread::sleep_for(...)` instead of POSIX `sleep()`/`usleep()`.

## 4. Error Handling & Logging
- Validate all incoming JSON fields at the service/handler boundary before touching MongoDB.
- Handlers return structured `ResponsePacket::error(...)` rather than crashing the server thread.
- `RequestRouter` wraps every handler invocation in `try { ... } catch (const std::exception&)` to return `500 Internal Error` gracefully.
- Never log passwords, session tokens, or `CODEARENA_MONGODB_URI`.
