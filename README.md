# CodeArena

> **A CLI-Based Programming & Instructor-Controlled Assessment Platform in C++17**
> Course: **SWE 4304 — Software Project Lab I (SPL I)** | Team **18** | Supervisor: **Md Atiqur Rahman**

CodeArena provides a lightweight, terminal-native C++17 client-server platform for supervised university programming labs and competitive programming practice:
- **`codearena_server`**: Central C++17 TCP server managing authentication, RBAC, contest deadlines, MongoDB (`mongocxx`) persistence, activity logging, and automated GCC judging.
- **`student_cli`**: Student terminal client (registration/login, contest joining, problem viewing, raw ANSI code editor with auto-save, solution submission, history).
- **`teacher_cli`**: Instructor terminal client (invite-gated registration, user management, problem bank & hidden test cases, contest scheduling, monitoring & results).

---

## Team Members & Responsibilities

| Member | Student ID | Role | Share |
| :--- | :--- | :--- | :---: |
| **Md Musaddik Ibna Solimullah** | `240042102` | Team Leader & Lead Systems Architect | 45% |
| **Iftakha Al Sabbir** | `240042147` | Core Feature & Backend/Editor Engineer | 30% |
| **Mouhamadou Alhadji Ibrahima Baba** | `240042160` | Client UI, Platform Console & QA Lead | 25% |

---

## Documentation Index

- **[docs/SRS.md](docs/SRS.md)** — Complete Software Requirements Specification
- **[docs/IMPLEMENTATION_PLAN.md](docs/IMPLEMENTATION_PLAN.md)** — Module roadmap, workload split, Git workflow & demo playbook
- **[docs/PROTOCOL.md](docs/PROTOCOL.md)** — Frozen TCP length-prefixed JSON wire protocol
- **[docs/DB_SCHEMA.md](docs/DB_SCHEMA.md)** — MongoDB Atlas collections & indexes
- **[docs/CODING_STANDARDS.md](docs/CODING_STANDARDS.md)** — C++17 RAII, PAL & naming standards
- **[AGENTS.md](AGENTS.md)**, **[CONTEXT.md](CONTEXT.md)**, **[PROGRESS.md](PROGRESS.md)** — Agentic AI collaboration & live status

---

## Quick Start

### 1. Configure `.env`
```bash
cp .env.example .env
# Edit .env with the shared MongoDB Atlas URI and invite code (NEVER commit .env!)
```

### 2. Build on macOS (Homebrew)
```bash
./scripts/setup_macos.sh

# Full build (Server + Student CLI + Teacher CLI + Tests)
cmake -B build -DCMAKE_BUILD_TYPE=Debug \
      -DOPENSSL_ROOT_DIR="$(brew --prefix openssl@3)"
cmake --build build -j"$(sysctl -n hw.ncpu)"
ctest --test-dir build --output-on-failure

# Fast CLI + Tests ONLY build (no mongocxx needed!)
cmake -B build_cli -DCMAKE_BUILD_TYPE=Debug -DBUILD_SERVER=OFF
cmake --build build_cli -j"$(sysctl -n hw.ncpu)"
ctest --test-dir build_cli --output-on-failure
```

### 3. Build on Windows (Visual Studio 2022 + `vcpkg`)
Open **Developer PowerShell for VS 2022**:
```powershell
# Full build (Server + CLIs + Tests)
cmake -B build -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug --output-on-failure

# Fast CLI + Tests ONLY build (skips mongocxx & OpenSSL)
cmake -B build_cli -G "Visual Studio 17 2022" -A x64 -DBUILD_SERVER=OFF `
      -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build_cli --config Debug --parallel
```

### 4. Build on Ubuntu Linux (Authoritative Target & Judge Verification)
```bash
./scripts/setup_ubuntu.sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

### 5. Run Locally (3 Terminals)
```bash
# Terminal 1: Central Server (connects to MongoDB Atlas via .env)
./build/codearena_server

# Terminal 2: Teacher CLI
./build/teacher_cli --host 127.0.0.1 --port 8080

# Terminal 3: Student CLI
./build/student_cli --host 127.0.0.1 --port 8080
```
