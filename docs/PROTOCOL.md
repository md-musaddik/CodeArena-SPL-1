# CodeArena Wire Protocol Specification (`PROTOCOL.md`)

> **FROZEN CONTRACT**: All JSON field names use **`camelCase`**. Both `codearena_server` and CLI clients (`student_cli`, `teacher_cli`) MUST conform strictly to this specification. Do not invent or rename fields without updating this document first.

---

## 1. Frame Format (TCP Byte Stream Framing)

Every message sent over TCP consists of:
1. **4-byte Header**: `uint32_t` in **network byte order (big-endian)** giving exact byte length `N` of the JSON payload.
2. **`N`-byte Payload**: UTF-8 encoded JSON object.
3. **Max Allowed Payload**: `4,194,304` bytes (4 MiB). Frames with `N == 0` or `N > 4 MiB` are rejected immediately.

### Request Envelope
```json
{
  "requestId": "req-1",
  "action": "AUTH_LOGIN",
  "token": "",
  "payload": {}
}
```

### Response Envelope
```json
{
  "requestId": "req-1",
  "status": "OK",
  "code": 200,
  "message": "Human-readable summary",
  "data": {}
}
```
- `status`: `"OK"` or `"ERROR"`
- `code`: `200` OK, `201` Created, `400` Bad Request, `401` Unauthorized, `403` Forbidden, `404` Not Found, `409` Conflict, `422` Unprocessable (e.g., deadline expired), `500` Internal Error.

---

## 2. Module 0 — System Actions

### `PING` (Auth: `PUBLIC`)
- **Request `payload`**: `{}`
- **Response `data` (`200`)**:
  ```json
  {
    "server": "CodeArena",
    "version": "0.1.0",
    "serverTimeUtc": 1735710000,
    "dbConnected": true
  }
  ```

---

## 3. Module 1 — Authentication & User Management Actions (Jan 6 Milestone)

### `AUTH_REGISTER_STUDENT` (Auth: `PUBLIC`)
- **Request `payload`**:
  ```json
  {
    "username": "musaddik_s",
    "fullName": "Md Musaddik Ibna Solimullah",
    "studentId": "240042102",
    "password": "StrongPassword123"
  }
  ```
- **Response `data` (`201`)**:
  ```json
  {
    "user": {
      "userId": "USR-0001",
      "username": "musaddik_s",
      "fullName": "Md Musaddik Ibna Solimullah",
      "role": "STUDENT",
      "studentId": "240042102",
      "status": "ACTIVE",
      "createdAt": 1735710000
    }
  }
  ```
- **Errors**: `400` invalid fields / password < 8 chars; `409` duplicate `username` or `studentId`.

### `AUTH_REGISTER_TEACHER` (Auth: `PUBLIC`, Invite-Code Gated)
- **Request `payload`**:
  ```json
  {
    "username": "prof_atiqur",
    "fullName": "Md Atiqur Rahman",
    "department": "SWE",
    "password": "StrongPassword123",
    "inviteCode": "SPL1-TEAM18-TEACHER-2026"
  }
  ```
- **Response `data` (`201`)**:
  ```json
  {
    "user": {
      "userId": "USR-0002",
      "username": "prof_atiqur",
      "fullName": "Md Atiqur Rahman",
      "role": "INSTRUCTOR",
      "department": "SWE",
      "status": "ACTIVE",
      "createdAt": 1735710000
    }
  }
  ```
- **Errors**: `403` invalid `inviteCode`; `400` validation error; `409` duplicate `username`.

### `AUTH_LOGIN` (Auth: `PUBLIC`)
- **Request `payload`**:
  ```json
  {
    "username": "musaddik_s",
    "password": "StrongPassword123",
    "clientType": "STUDENT_CLI"
  }
  ```
  - `clientType`: `"STUDENT_CLI"` (requires role `STUDENT`) or `"TEACHER_CLI"` (requires role `INSTRUCTOR` or `ADMIN`).
- **Response `data` (`200`)**:
  ```json
  {
    "token": "<64-char-hex-session-token>",
    "expiresAt": 1735753200,
    "user": {
      "userId": "USR-0001",
      "username": "musaddik_s",
      "fullName": "Md Musaddik Ibna Solimullah",
      "role": "STUDENT",
      "studentId": "240042102",
      "department": "",
      "status": "ACTIVE"
    }
  }
  ```
- **Errors**: `401` invalid username/password; `403` role mismatch for `clientType` or account `SUSPENDED`.

### `AUTH_LOGOUT` (Auth: `ANY_AUTHENTICATED`)
- **Request `payload`**: `{}`
- **Response `data` (`200`)**: `{ "loggedOut": true }`

### `AUTH_VALIDATE_SESSION` (Auth: `ANY_AUTHENTICATED`)
- **Request `payload`**: `{}`
- **Response `data` (`200`)**: `{ "valid": true, "user": { ... }, "serverTimeUtc": 1735710000 }`

### `USER_GET_PROFILE` (Auth: `ANY_AUTHENTICATED`)
- **Request `payload`**: `{}`
- **Response `data` (`200`)**: `{ "user": { "userId": "...", "username": "...", "fullName": "...", "role": "...", "studentId": "...", "department": "...", "status": "...", "enrolledContests": [], "managedContests": [] } }`

### `USER_UPDATE_PROFILE` (Auth: `ANY_AUTHENTICATED`)
- **Request `payload`**: `{ "fullName": "New Name", "department": "CSE" }` *(department ignored for students)*
- **Response `data` (`200`)**: `{ "user": { ... } }`

### `USER_CHANGE_PASSWORD` (Auth: `ANY_AUTHENTICATED`)
- **Request `payload`**: `{ "currentPassword": "OldPassword123", "newPassword": "NewPassword456" }`
- **Response `data` (`200`)**: `{ "changed": true }`

### `USER_LIST` (Auth: `INSTRUCTOR`, `ADMIN`)
- **Request `payload`**:
  ```json
  {
    "roleFilter": "ALL",
    "statusFilter": "ALL",
    "search": ""
  }
  ```
- **Response `data` (`200`)**: `{ "users": [ { "userId": "...", "username": "...", "fullName": "...", "role": "...", "studentId": "...", "department": "...", "status": "...", "createdAt": 0 } ] }`

### `USER_CREATE` (Auth: `INSTRUCTOR` for `STUDENT`; `ADMIN` for `STUDENT`/`INSTRUCTOR`)
- **Request `payload`**:
  ```json
  {
    "username": "student02",
    "fullName": "Student Two",
    "role": "STUDENT",
    "studentId": "240042147",
    "department": "",
    "password": "TempPassword123"
  }
  ```
- **Response `data` (`201`)**: `{ "user": { ... } }`

### `USER_SET_STATUS` (Auth: `INSTRUCTOR` for `STUDENT`; `ADMIN` for any non-self user)
- **Request `payload`**: `{ "userId": "USR-0001", "status": "SUSPENDED" }` (`"ACTIVE"` or `"SUSPENDED"`)
- **Response `data` (`200`)**: `{ "userId": "USR-0001", "status": "SUSPENDED", "sessionsRevoked": true }`

### `USER_RESET_PASSWORD` (Auth: `INSTRUCTOR` for `STUDENT`; `ADMIN` for any)
- **Request `payload`**: `{ "userId": "USR-0001", "newPassword": "ResetPassword123" }`
- **Response `data` (`200`)**: `{ "userId": "USR-0001", "reset": true }`

---

## 4. Module 2 — Problem & Contest Management Actions (Jan 6 Milestone)

### `PROBLEM_CREATE` (Auth: `INSTRUCTOR`, `ADMIN`)
- **Request `payload`**:
  ```json
  {
    "title": "Two Sum",
    "statement": "Given two integers a and b, print a + b.",
    "inputFormat": "Two space-separated integers a and b.",
    "outputFormat": "A single integer representing a + b.",
    "constraints": "-10^9 <= a, b <= 10^9",
    "difficulty": "EASY",
    "tags": ["math", "basics"],
    "timeLimitMs": 1000,
    "memoryLimitKb": 262144
  }
  ```
- **Response `data` (`201`)**: `{ "problem": { "problemId": "P101", ... } }`

### `PROBLEM_UPDATE` (Auth: `INSTRUCTOR` owner or `ADMIN`)
- **Request `payload`**: `{ "problemId": "P101", "title": "...", "statement": "...", "inputFormat": "...", "outputFormat": "...", "constraints": "...", "difficulty": "EASY", "tags": [], "timeLimitMs": 1000, "memoryLimitKb": 262144 }`
- **Response `data` (`200`)**: `{ "problem": { ... } }`

### `PROBLEM_DELETE` (Auth: `INSTRUCTOR` owner or `ADMIN`)
- **Request `payload`**: `{ "problemId": "P101" }`
- **Response `data` (`200`)**: `{ "deleted": true, "problemId": "P101" }`
- **Errors**: `409` if attached to any `PUBLISHED` contest.

### `PROBLEM_LIST` (Auth: `INSTRUCTOR`, `ADMIN`)
- **Request `payload`**: `{ "difficulty": "ALL", "tag": "" }`
- **Response `data` (`200`)**:
  ```json
  {
    "problems": [
      {
        "problemId": "P101",
        "title": "Two Sum",
        "difficulty": "EASY",
        "tags": ["math"],
        "timeLimitMs": 1000,
        "memoryLimitKb": 262144,
        "publicTestCount": 1,
        "hiddenTestCount": 3,
        "createdBy": "USR-0002"
      }
    ]
  }
  ```

### `PROBLEM_GET` (Auth: `ANY_AUTHENTICATED`)
- **Request `payload`**: `{ "problemId": "P101", "contestId": "C101" }` *(students MUST pass `contestId` proving enrollment & `now >= startTime`)*
- **Response `data` (`200`)**:
  ```json
  {
    "problem": {
      "problemId": "P101",
      "title": "Two Sum",
      "statement": "...",
      "inputFormat": "...",
      "outputFormat": "...",
      "constraints": "...",
      "difficulty": "EASY",
      "tags": ["math"],
      "timeLimitMs": 1000,
      "memoryLimitKb": 262144,
      "testCases": [
        { "testCaseId": "TC-001", "inputData": "2 3\n", "expectedOutput": "5\n", "isHidden": false, "order": 1 }
      ]
    }
  }
  ```
- **SECURITY INVARIANT**: For `STUDENT` sessions, `testCases` contains **ONLY** items where `isHidden == false`!

### `TESTCASE_ADD` (Auth: `INSTRUCTOR`, `ADMIN`)
- **Request `payload`**: `{ "problemId": "P101", "inputData": "10 20\n", "expectedOutput": "30\n", "isHidden": true }`
- **Response `data` (`201`)**: `{ "testCase": { "testCaseId": "TC-002", "isHidden": true, "order": 2 } }`

### `TESTCASE_LIST` (Auth: `INSTRUCTOR`, `ADMIN`)
- **Request `payload`**: `{ "problemId": "P101" }`
- **Response `data` (`200`)**: `{ "problemId": "P101", "testCases": [ ... ] }`

### `TESTCASE_DELETE` (Auth: `INSTRUCTOR`, `ADMIN`)
- **Request `payload`**: `{ "problemId": "P101", "testCaseId": "TC-002" }`
- **Response `data` (`200`)**: `{ "deleted": true }`

### `CONTEST_CREATE` (Auth: `INSTRUCTOR`, `ADMIN`)
- **Request `payload`**:
  ```json
  {
    "title": "SPL-1 Lab Quiz 01",
    "description": "Supervised 60-minute C++17 lab assessment.",
    "startTime": 1736143200,
    "endTime": 1736146800,
    "status": "DRAFT",
    "allowLateSubmission": false
  }
  ```
- **Response `data` (`201`)**: `{ "contest": { "contestId": "C101", ... } }`

### `CONTEST_UPDATE` (Auth: `INSTRUCTOR` owner or `ADMIN`)
- **Request `payload`**: `{ "contestId": "C101", "title": "...", "description": "...", "startTime": 0, "endTime": 0, "allowLateSubmission": false }`
- **Response `data` (`200`)**: `{ "contest": { ... } }`

### `CONTEST_DELETE` (Auth: `INSTRUCTOR` owner or `ADMIN`)
- **Request `payload`**: `{ "contestId": "C101" }`
- **Response `data` (`200`)**: `{ "deleted": true }` (`409` if contest has submissions)

### `CONTEST_ADD_PROBLEM` / `CONTEST_REMOVE_PROBLEM` (Auth: `INSTRUCTOR`, `ADMIN`)
- **Request `payload`**: `{ "contestId": "C101", "problemId": "P101" }`
- **Response `data` (`200`)**: `{ "contestId": "C101", "problemIds": ["P101"] }`

### `CONTEST_UPDATE_STATUS` (Auth: `INSTRUCTOR`, `ADMIN`)
- **Request `payload`**: `{ "contestId": "C101", "status": "PUBLISHED" }` (`"DRAFT"`, `"PUBLISHED"`, `"ENDED"`)
- **Response `data` (`200`)**: `{ "contestId": "C101", "status": "PUBLISHED", "phase": "RUNNING" }`

### `CONTEST_LIST` (Auth: `ANY_AUTHENTICATED`)
- **Request `payload`**: `{}`
- **Response `data` (`200`)**:
  ```json
  {
    "serverTimeUtc": 1736143500,
    "contests": [
      {
        "contestId": "C101",
        "title": "SPL-1 Lab Quiz 01",
        "status": "PUBLISHED",
        "phase": "RUNNING",
        "startTime": 1736143200,
        "endTime": 1736146800,
        "remainingSeconds": 3300,
        "problemCount": 2,
        "enrolledCount": 12,
        "isEnrolled": true
      }
    ]
  }
  ```
  *(Students never receive contests whose `status == "DRAFT"`.)*

### `CONTEST_GET` (Auth: `ANY_AUTHENTICATED`)
- **Request `payload`**: `{ "contestId": "C101" }`
- **Response `data` (`200`)**: Full contest details (enrolled student roster included only for `INSTRUCTOR`/`ADMIN`).

### `CONTEST_JOIN` (Auth: `STUDENT`)
- **Request `payload`**: `{ "contestId": "C101" }`
- **Response `data` (`200`)**: `{ "joined": true, "contestId": "C101", "phase": "RUNNING", "remainingSeconds": 3300 }`

### `CONTEST_GET_PROBLEMS` (Auth: `ANY_AUTHENTICATED`)
- **Request `payload`**: `{ "contestId": "C101" }`
- **Response `data` (`200`)**: `{ "contestId": "C101", "phase": "RUNNING", "remainingSeconds": 3300, "problems": [ { "problemId": "P101", "title": "Two Sum", "difficulty": "EASY", "timeLimitMs": 1000, "memoryLimitKb": 262144 } ] }`
- **Errors**: `403` if student is not enrolled or server clock `now < startTime`.

---

## 5. Reserved Actions for Modules 3–7 (Post-Jan 6)
- **Module 3**: `DRAFT_SAVE`, `DRAFT_LOAD`, `CONTEST_HEARTBEAT`, `ACTIVITY_LOG_EVENT`
- **Module 4 & 5**: `SUBMISSION_CREATE`, `SUBMISSION_GET`, `SUBMISSION_LIST_MINE`, `SUBMISSION_LIST_CONTEST`
- **Module 6**: `MONITOR_CONTEST_SUMMARY`, `MONITOR_ACTIVE_PARTICIPANTS`, `MONITOR_ACTIVITY_LOGS`
- **Module 7 (Stretch)**: `LEADERBOARD_GET`, `SIMILARITY_RUN_CHECK`, `SIMILARITY_GET_REPORT`
