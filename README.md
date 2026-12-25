# SDMS — School Development Management System (with Local AI Tutor)

A console-based **School Development Management System** built in **C++17** for Windows, featuring role-based access (Admin, Teacher, Student, Parent), flat-file persistence, early academic risk detection, a personalized study routine generator, and an **offline AI Tutor** powered by **Qwen 2.5 (0.5B)** via **`llama.cpp`**.

---

## Features

### Core Academic & School Management
- **Role-Based Access Control:** Separate menus for **Admin**, **Teacher**, **Student**, and **Parent** (`user.h`, `user.cpp`, `module1.cpp`).
- **Attendance & Early Warning (`module2.cpp`):** Mark and view attendance, detect consecutive absence patterns (`ABSENCE_PATTERN_COUNT = 3`), and flag at-risk students below `75%` attendance or `40` average marks.
- **Notices & Announcements:** Post and view school notices.
- **Results, GPA & Report Cards (`module3.cpp`):** Enter and view **Mid** / **Final** exam results across 5 subjects (`Mathematics`, `English`, `Physics`, `Chemistry`, `ICT`), pass mark `33`, live rank lists, weak-subject detection, and report card export (`ReportCard_<id>_<exam>.txt`).
- **Fee Management:** Manage student fees and automatic late-fee calculation (`5` per day overdue).

### Student Development Modules (FR-16 to FR-21)
- **FR-16 — Term Calendar, Performance Tracking & Risk Engine (`module4.cpp`):** Date-scoped Mid/Final terms, performance snapshots, risk statuses (`AT RISK`, `Watch`, `OK`, `NOT ENOUGH DATA`), and Mid-to-Final trend tracking (`UNNOTI`, `OBONOTI`, `SAME`).
- **FR-17 — Student Mentoring (`module4.cpp`):** Assign teacher mentors to struggling students, record counseling notes, and show mentor contact details and recent notes to students/parents.
- **FR-18 — Library Management (`module5.cpp`):** Manage book catalog, search books, issue/return tracking with `14`-day loans, max `3` active books per student, overdue blocks, and automatic late fines (`2` per day).
- **FR-19 — Extra-Curricular Activities (`module6.cpp`):** Admin-managed clubs with seat capacities and faculty supervisors; students can join up to `2` activities with automatic academic risk warnings.
- **FR-20 — Talent Hunt & Strength Profiling (`module6.cpp`):** Record categorized achievements (`School = 1`, `District = 2`, `National = 3` points), view category rankings, and confirm academic strength suggestions.
- **FR-21 — Function / Event Distribution (`module6.cpp`):** Create school events, assign Student/Teacher roles, and view upcoming duties and functions.

### Study Routine & Offline AI Tutor
- **Smart Study Routine Generator (`routine.cpp`):** Builds daily/weekly study schedules saved to `routine.txt` (`30`-minute blocks with `10`-minute breaks, `1–6` hours/day) while checking activity and upcoming event schedules.
- **Local AI Tutor (`tutor.cpp` + `ai_tutor/`):** Runs **`qwen2.5-0.5b-instruct-q4_k_m.gguf`** locally via `llama-cli.exe` — no internet or API key required. Injects student context (class, latest exam marks, weakest subject, attendance, risk status, mentor) and responds in **English or Bengali**. See [`ai_tutor/README.md`](ai_tutor/README.md) for details.

---

## Role Access Matrix (FR-16 to FR-21)

| Feature / Module | Admin | Teacher | Student | Parent |
| :--- | :---: | :---: | :---: | :---: |
| FR-16 Set/View Term Calendar | Yes | No | No | No |
| FR-16 Student Performance | Yes | Yes | Own | Child |
| FR-16 Class Performance | Yes | Yes | No | No |
| FR-16 Risk & Early Warning | Indirect* | Yes | Own | Child |
| FR-17 Mentoring Assign/Remove | Yes | No | No | No |
| FR-17 Mentee Notes (Add/View) | No | Own | View (5) | View (5) |
| FR-18 Library Manage / Issue / Return | Yes | No | No | No |
| FR-18 Library Search | Yes | Yes | Yes | No |
| FR-18 My Books / Child Books | No | No | Own | Child |
| FR-19 Activities Create/Edit/Delete | Yes | No | No | No |
| FR-19 Activities Join/Leave | No | No | Own | No |
| FR-19 Activities View | All | In-Charge | All/Own | Child |
| FR-20 Talent Entry & Academic Confirm | Yes | Yes | No | No |
| FR-20 Talent Profile | Any | Any | Own | Child |
| FR-20 Talent Report | Yes | Yes | No | No |
| FR-20 Talent Delete | Yes | No | No | No |
| FR-21 Events Create/Delete/Roles | Yes | No | No | No |
| FR-21 Upcoming Duties/Functions | All | Own | Own | Child+All |

*\*Admin sees risk indirectly via Mentoring Suggestions and Event Study Warnings.*

---

## Project Structure

```text
SDMS-AI-Tutor/
├── main.cpp                 # Entry point & login loop
├── config.h                 # File paths, business rules & AI Tutor settings
├── functions.h              # Public function declarations across modules
├── user.h / user.cpp        # User base/role classes & authentication
├── utils.h / utils.cpp      # Input, screen & string helpers
├── devtools.h / devtools.cpp# Date/time helpers, safe temp-file writes, bounded input
├── module1.cpp              # Admin, Teacher, Student & Parent menus + lookups
├── module2.cpp              # Attendance, absence patterns, notices & early warning
├── module3.cpp              # Exam results, GPA, rank lists & report cards
├── module4.cpp              # FR-16 (Terms, Performance, Risk) & FR-17 (Mentoring)
├── module5.cpp              # FR-18 (Library Management)
├── module6.cpp              # FR-19 (Activities), FR-20 (Talents) & FR-21 (Events)
├── devmenu.cpp              # "Student Development" role submenus
├── routine.cpp              # Personalized study routine generator
├── tutor.cpp                # Integrated local AI Tutor runner (llama-cli.exe)
├── seed_dev_data.cpp        # Standalone idempotent sample data seeder (FR-16 to FR-21)
├── seed_sample_data.cpp     # Legacy sample data seeder
├── build.bat                # Windows g++ build & run script
├── FEATURE_REPORT.txt       # Detailed specification & implementation notes (FR-16 to FR-21)
├── *.txt                    # Pipe-delimited ('|') data files (admin.txt is gitignored)
└── ai_tutor/
    ├── README.md            # AI Tutor setup & usage documentation
    ├── assistant.c          # Standalone C wrapper for llama-cli.exe
    ├── llama.cpp/           # Prebuilt Windows Release binaries (.exe / .dll)
    ├── models/              # GGUF model files (Git LFS) & chat templates
    ├── prompt.txt           # Last generated prompt buffer
    └── response.txt         # Last generated response buffer
```

---

## Build & Run (Windows)

### Prerequisites
- **g++** supporting C++17 (e.g., MinGW-w64)
- **Git LFS** (required to download `ai_tutor/models/*.gguf` model files when cloning)

### Compile SDMS
```powershell
g++ -std=c++17 -Wall -Wextra main.cpp user.cpp utils.cpp devtools.cpp module1.cpp module2.cpp module3.cpp module4.cpp module5.cpp module6.cpp devmenu.cpp routine.cpp tutor.cpp -o sdms
```

### Run SDMS
```powershell
.\sdms.exe
```
*(You can also use `build.bat`. Note: line 11 of `build.bat` currently contains a typo `exi31t /b 1` in the compile-error branch; fix it to `exit /b 1` if you rely on its error exit code.)*

### Sample Data Seeders (Optional)
```powershell
# Seed FR-16 to FR-21 sample data using existing student/teacher IDs
g++ -std=c++17 seed_dev_data.cpp devtools.cpp utils.cpp -o seed_dev
.\seed_dev.exe

# Legacy sample data seeder
g++ -std=c++17 seed_sample_data.cpp utils.cpp -o seed_sample_data
```

---

## Configuration (`config.h`)

| Constant | Value | Meaning |
| :--- | :--- | :--- |
| `SEP` | `'|'` | Field delimiter for all `.txt` data files |
| `MIN_ATTENDANCE` | `75.0` | Minimum attendance % before attendance risk |
| `RISK_MARKS` | `40.0` | Average marks threshold for academic risk |
| `MIN_CLASSES_FOR_RISK` | `5` | Minimum classes required before attendance/OK risk rules apply |
| `ABSENCE_PATTERN_COUNT` | `3` | Consecutive absences triggering a pattern alert |
| `TREND_THRESHOLD` | `5.0` | Mid → Final delta for `UNNOTI` (`>= +5`) / `OBONOTI` (`<= -5`) |
| `LATE_FEE_PER_DAY` | `5` | Late fee per overdue day |
| `LIBRARY_LOAN_DAYS` | `14` | Default library loan period |
| `LIBRARY_MAX_BOOKS` | `3` | Maximum active borrowed books per student |
| `LIBRARY_FINE_PER_DAY` | `2` | Library overdue fine per day |
| `MAX_ACTIVITIES_PER_STUDENT` | `2` | Maximum extra-curricular clubs per student |
| `ROUTINE_BLOCK_MINUTES` | `30` | Study session block duration |
| `ROUTINE_BREAK_MINUTES` | `10` | Break duration between blocks |
| `ROUTINE_MAX_HOURS_PER_DAY` | `6` | Maximum daily study hours allowed in generator |
| `AI_TUTOR_TIMEOUT_SECONDS` | `90` | Timeout per AI Tutor query |
| `AI_TUTOR_MAX_QUESTION` | `300` | Maximum input question length (characters) |
| `AI_TUTOR_MAX_TOKENS` | `512` | Maximum generated response tokens |
| `AI_TUTOR_CONTEXT_SIZE` | `2048` | LLM context window size |

---

## Data Storage & Security Notes
- All records are stored in plain-text, CRLF-safe, `|`-delimited `.txt` files in the project root.
- **`admin.txt`** is excluded from version control via `.gitignore` to avoid exposing admin credentials. Create your own local `admin.txt` before running if cloning fresh.
- **`*.gguf` model files** in `ai_tutor/models/` are tracked with **Git LFS** (`.gitattributes`). After cloning, run `git lfs pull` to download the model weights.
