# Student Attendance and Scheduling System

**COMSATS University Islamabad** · Group members: **SP25-BED-064**, **SP25-BED-097** · Submission: 24 December 2026

A complete university attendance and timetable manager written in **C++17**. It has a built-in web server, a **SQLite** relational database, role-based login (Admin / Teacher / Student) and a responsive browser interface. Data is stored in `attendance.db` and survives restarts.

![Dashboard](docs/screenshots/02_dashboard.png)

## Features
| Module | What it does |
|---|---|
| Dashboard | Totals (students, teachers, courses), today's classes, overall attendance %, per-course chart, low-attendance count, recent activity |
| Students | Register (auto-assigned ID), edit, delete, search + semester filter, profile with attendance history |
| Teachers | Register, edit, delete, courses taught |
| Courses | Add/edit/remove, assign teacher, assign students (enrolment) |
| Scheduling | Day/time/room per class, **conflict detection** (room, teacher, course), weekly and today views |
| Attendance | Present/absent sheet per course and date, **no duplicates** (re-saving updates), future dates blocked |
| Reports | Per-student, per-course percentages, shortage highlighted below 75 %, **CSV export** |
| Security | Salted + 5000-round SHA-256 password hashes, HttpOnly SameSite cookies, role checks on every endpoint, input validation |

## Build and run
**Linux / macOS**
```bash
sudo apt install g++ libsqlite3-dev     # macOS: brew install sqlite
make
./attendance            # open http://localhost:8080
```
**Windows (MSYS2 UCRT64 shell)**
```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sqlite3 make
make LIBS="-lsqlite3 -lws2_32"
./attendance.exe
```
Run from the project folder (the server reads `web/index.html`). Optional: `./attendance 9000` changes the port; `DB_PATH=file.db` changes the database file. Delete `attendance.db` to reset to demo data.

> The Linux build and all tests were run and passed. The Windows branch (Winsock) is included but was **not** tested on Windows.

**Demo logins** (change after first use): `admin / admin123` · teachers `emp-001..003 / pass1234` · students `sp25-bed-064` (and other seeded IDs) `/ pass1234`. Two seeded students are named "Member 1/2" with your roll numbers; rename them from the Students page.

## Database (3NF)
`users` ← `students`, `teachers` (1:1) · `teachers` → `courses` (1:N) · `students` ↔ `courses` through `enrollments` (M:N, composite PK) · `courses` → `schedules` (1:N) · `attendance` (student, course, date) with `UNIQUE(student_id,course_id,date)` · `activity`. Foreign keys are enforced (`PRAGMA foreign_keys=ON`) with cascades; CHECK constraints guard status, semester, credits and role.

## Project structure
```
src/main.cpp        server, SQLite layer, validation, all modules (sections marked by comments)
web/index.html      single-page interface (HTML + CSS + JS)
tests/run_tests.sh  54 API tests    tests/ui_test.py  20 browser tests (Playwright)
docs/screenshots/   real screenshots from the running app
```

## Testing
`tests/run_tests.sh` → **54/54 passed** (auth, RBAC, CRUD, validation, duplicates, conflicts, attendance, reports, persistence after restart).
`python3 tests/ui_test.py` → **20/20 passed** (login, search/filter, add/delete via UI, conflict message, attendance save, student/teacher views, mobile layout, no JS errors).

## Viva guide (key questions)
- **Why C++ with a built-in server?** Keeps one executable plus a database file; shows sockets, threads and SQL in one language. A `std::mutex` serialises database access, so threads cannot corrupt data.
- **How are passwords stored?** Never in plain text: random 8-byte salt + SHA-256 repeated 5000 times, compared on login. (Production systems would use bcrypt/Argon2; mention this as a limitation.)
- **How are conflicts detected?** Two classes overlap if `start1 < end2 AND start2 < end1` on the same day, and they share the room, the teacher, or the course. Back-to-back classes are allowed.
- **How are duplicate attendance entries prevented?** Database-level `UNIQUE(student_id,course_id,date)` plus `INSERT … ON CONFLICT DO UPDATE`, so re-saving corrects a record instead of duplicating it.
- **Attendance %** = present ÷ sessions recorded × 100; below 75 % is flagged (`THRESH` in `main.cpp`).
- **Access control:** each request looks up the session cookie, then every route checks the role (and ownership: teachers only their own courses, students only their own data).
- **SQL injection?** All user values are bound parameters (`sqlite3_bind_text`), never concatenated into SQL.
- **Limitations:** SHA-256 instead of bcrypt, no HTTPS (localhost only), simple JSON parser, no password-change screen, no email notifications.
