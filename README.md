# Course Management Portal (C + MySQL)

A console-based Course Management Portal built in C and integrated with a MySQL relational database using the `libmysql` C API. It features nested submenus for Course Management, Student Management, Course Registration with automatic waiting-list handling, and Reports & Activity History.

## Features

- **Course Management:** Add, view, search, and delete courses with seat capacity and fee tracking.
- **Student Management:** Add, view, search, and delete student records with email and text input validation.
- **Course Registration & Auto-Waitlist:** Enrolls students into available seats and automatically places overflow registrations on a waiting list.
- **FIFO Waitlist Auto-Promotion:** Dropping an enrolled student automatically promotes the earliest waitlisted student into the freed seat inside a MySQL transaction.
- **Reports & Activity History:** Displays course-wise enrollment counts, waitlist counts, collected fees, and a chronological log of recent portal actions.

## Tech Stack

- **Language:** C
- **Database:** MySQL Server / MySQL Workbench
- **Connector:** MySQL C API (`mysql.h`, `libmysql.dll`)
- **Compiler & IDE:** GCC, Visual Studio Code

## Project Structure

```text
Course-Management-Portal/
├── course_portal.c      # Main C application with nested menus & MySQL queries
├── course_portal.sql    # Database schema & sample seed data
├── libmysql.dll         # MySQL runtime library (Windows)
└── README.md            # Project documentation
```

## Database Setup

1. Open **MySQL Workbench** and run `course_portal.sql`.
2. This creates the `course_portal_db` database along with four tables:
   - `courses`
   - `students`
   - `registrations`
   - `activity_log`
3. Update `DB_PASS` (and `DB_USER`/`DB_PORT` if needed) at the top of `course_portal.c` to match your local MySQL credentials.

## Prerequisites

- GCC Compiler (MinGW / MSYS2 on Windows)
- MySQL Server with C Connector `include` and `lib` directories
- `libmysql.dll` copied into the same folder as `course_portal.exe`

## Compilation & Execution (PowerShell / VS Code)

Compile with GCC (adjust the MySQL Server version path if different on your system):

```powershell
gcc course_portal.c -o course_portal.exe -I"C:\Program Files\MySQL\MySQL Server 26.10\include" -L"C:\Program Files\MySQL\MySQL Server 26.10\lib" -lmysql
```

Run the executable:

```powershell
.\course_portal.exe
```

## Menu Navigation

1. **Course Management** — Add, View, Search, and Delete Courses
2. **Student Management** — Add, View, Search, and Delete Students
3. **Course Registration & Waiting List** — Enroll Student, Drop Course (with Auto-Promote), View Registrations, View Waiting List
4. **Reports & Activity History** — Enrollment & Fees Summary, Recent Activity Log
5. **Exit** — Safely close MySQL connection and exit
