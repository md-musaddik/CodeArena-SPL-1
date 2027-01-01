# CodeArena MongoDB Schema Specification (`DB_SCHEMA.md`)

> **Database**: Shared MongoDB Atlas M0 (`codearena_dev`, `codearena_demo`, `codearena_test`), switchable to local `mongod` via `CODEARENA_MONGODB_URI`.
> **Driver**: Official MongoDB C++ Driver (`mongocxx` / `bsoncxx`) via `DatabaseManager::acquireClient()` (`mongocxx::pool`).

All indexes listed below are created idempotently on server startup in `DatabaseManager::ensureIndexes()`.

---

## 1. `users`
- **Indexes**:
  - `{ "userId": 1 }` (`unique: true`)
  - `{ "username": 1 }` (`unique: true`)
  - `{ "studentId": 1 }` (`unique: true, sparse: true`)
- **Sample Document**:
  ```json
  {
    "userId": "USR-0001",
    "username": "musaddik_s",
    "fullName": "Md Musaddik Ibna Solimullah",
    "role": "STUDENT",
    "studentId": "240042102",
    "department": "",
    "passwordHash": "<64-char-hex-pbkdf2-sha256>",
    "passwordSalt": "<32-char-hex-random-salt>",
    "status": "ACTIVE",
    "enrolledContests": ["C101"],
    "managedContests": [],
    "createdAt": 1735710000,
    "updatedAt": 1735710000
  }
  ```

## 2. `sessions`
- **Indexes**:
  - `{ "token": 1 }` (`unique: true`)
  - `{ "userId": 1 }`
  - `{ "expiresAt": 1 }` (`expireAfterSeconds: 0` — MongoDB TTL index)
- **Sample Document**:
  ```json
  {
    "token": "<64-char-hex-random-token>",
    "userId": "USR-0001",
    "role": "STUDENT",
    "clientType": "STUDENT_CLI",
    "createdAt": "<BSON Date>",
    "lastActiveAt": "<BSON Date>",
    "expiresAt": "<BSON Date>",
    "isRevoked": false
  }
  ```

## 3. `problems`
- **Indexes**:
  - `{ "problemId": 1 }` (`unique: true`)
  - `{ "createdBy": 1 }`
- **Sample Document**:
  ```json
  {
    "problemId": "P101",
    "title": "Two Sum",
    "statement": "Given two integers a and b, output a + b.",
    "inputFormat": "Two integers a and b.",
    "outputFormat": "One integer.",
    "constraints": "-10^9 <= a, b <= 10^9",
    "difficulty": "EASY",
    "tags": ["math", "basics"],
    "timeLimitMs": 1000,
    "memoryLimitKb": 262144,
    "createdBy": "USR-0002",
    "testCases": [
      { "testCaseId": "TC-001", "inputData": "2 3\n", "expectedOutput": "5\n", "isHidden": false, "order": 1 },
      { "testCaseId": "TC-002", "inputData": "1000000000 1000000000\n", "expectedOutput": "2000000000\n", "isHidden": true, "order": 2 }
    ],
    "createdAt": 1735710000,
    "updatedAt": 1735710000
  }
  ```

## 4. `contests`
- **Indexes**:
  - `{ "contestId": 1 }` (`unique: true`)
  - `{ "createdBy": 1 }`
  - `{ "startTime": 1 }`
- **Sample Document**:
  ```json
  {
    "contestId": "C101",
    "title": "SPL-1 Lab Quiz 01",
    "description": "Supervised C++17 Lab Assessment",
    "createdBy": "USR-0002",
    "startTime": 1736143200,
    "endTime": 1736146800,
    "status": "PUBLISHED",
    "problemIds": ["P101", "P102"],
    "enrolledStudents": [
      { "userId": "USR-0001", "studentId": "240042102", "username": "musaddik_s", "joinedAt": 1736143210 }
    ],
    "allowLateSubmission": false,
    "createdAt": 1735710000,
    "updatedAt": 1735710000
  }
  ```

## 5. `drafts`
- **Indexes**:
  - `{ "userId": 1, "contestId": 1, "problemId": 1 }` (`unique: true`)

## 6. `submissions`
- **Indexes**:
  - `{ "submissionId": 1 }` (`unique: true`)
  - `{ "contestId": 1, "submittedAt": -1 }`
  - `{ "userId": 1, "submittedAt": -1 }`

## 7. `activity_logs`
- **Indexes**:
  - `{ "contestId": 1, "timestamp": -1 }`
  - `{ "userId": 1, "timestamp": -1 }`
