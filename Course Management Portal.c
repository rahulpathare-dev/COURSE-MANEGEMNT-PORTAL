#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <mysql.h>

#define DB_HOST "localhost"
#define DB_USER "root"
#define DB_PASS "your_password"   // <-- Apna MySQL Workbench password yahan daalo
#define DB_NAME "course_portal_db"
#define DB_PORT 3306

/* ===================== UTILITY FUNCTIONS ===================== */

void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void readLine(char *buffer, size_t size) {
    if (fgets(buffer, (int)size, stdin) != NULL) {
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') {
            buffer[len - 1] = '\0';
        } else {
            clearInputBuffer();
        }
    }
}

/* Reject empty or purely numeric strings for text fields like names/subjects */
int isValidText(const char *str) {
    int hasAlpha = 0;
    for (int i = 0; str[i] != '\0'; i++) {
        if (isalpha((unsigned char)str[i])) {
            hasAlpha = 1;
            break;
        }
    }
    return hasAlpha;
}

MYSQL* connectDatabase() {
    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        fprintf(stderr, "mysql_init() failed.\n");
        exit(1);
    }

    if (mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, DB_PORT, NULL, 0) == NULL) {
        fprintf(stderr, "Database Connection Failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        exit(1);
    }
    return conn;
}

void logActivity(MYSQL *conn, const char *desc) {
    char escDesc[512], query[640];
    mysql_real_escape_string(conn, escDesc, desc, strlen(desc));
    snprintf(query, sizeof(query),
             "INSERT INTO activity_log (action_desc) VALUES ('%s')", escDesc);
    mysql_query(conn, query);
}

/* ===================== 1. COURSE MANAGEMENT ===================== */

void addCourse(MYSQL *conn) {
    char code[20], name[100], instructor[100];
    char escCode[45], escName[205], escInst[205], query[700];
    double fees = 0.0;
    int capacity = 0;

    printf("\n--- Add New Course ---\n");
    printf("Enter Course Code (e.g., CS104): ");
    readLine(code, sizeof(code));
    if (strlen(code) == 0) {
        printf("Course code cannot be empty.\n");
        return;
    }

    printf("Enter Course Name: ");
    readLine(name, sizeof(name));
    if (!isValidText(name)) {
        printf("Invalid Course Name (must contain letters, not just numbers).\n");
        return;
    }

    printf("Enter Instructor Name: ");
    readLine(instructor, sizeof(instructor));
    if (!isValidText(instructor)) {
        printf("Invalid Instructor Name.\n");
        return;
    }

    printf("Enter Course Fees (INR): ");
    if (scanf("%lf", &fees) != 1 || fees < 0) {
        printf("Invalid fees entered.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    printf("Enter Seat Capacity: ");
    if (scanf("%d", &capacity) != 1 || capacity <= 0) {
        printf("Capacity must be greater than 0.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    mysql_real_escape_string(conn, escCode, code, strlen(code));
    mysql_real_escape_string(conn, escName, name, strlen(name));
    mysql_real_escape_string(conn, escInst, instructor, strlen(instructor));

    snprintf(query, sizeof(query),
             "INSERT INTO courses (course_code, course_name, instructor, fees, capacity) "
             "VALUES ('%s', '%s', '%s', %.2f, %d)",
             escCode, escName, escInst, fees, capacity);

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Failed to add course: %s\n", mysql_error(conn));
    } else {
        char logMsg[200];
        snprintf(logMsg, sizeof(logMsg), "Added course %s - %s (Capacity: %d)", code, name, capacity);
        logActivity(conn, logMsg);
        printf("Course '%s' added successfully!\n", name);
    }
}

void viewCourses(MYSQL *conn) {
    const char *query =
        "SELECT course_id, course_code, course_name, instructor, fees, enrolled_count, capacity "
        "FROM courses ORDER BY course_id";

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Query Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    printf("\n============================================= COURSES =============================================\n");
    printf("%-4s | %-8s | %-28s | %-18s | %-9s | %-11s\n",
           "ID", "Code", "Course Name", "Instructor", "Fees", "Seats");
    printf("---------------------------------------------------------------------------------------------------\n");

    int count = 0;
    while ((row = mysql_fetch_row(res))) {
        char seats[25];
        snprintf(seats, sizeof(seats), "%s/%s", row[5], row[6]);
        printf("%-4s | %-8s | %-28s | %-18s | %-9s | %-11s\n",
               row[0], row[1], row[2], row[3], row[4], seats);
        count++;
    }
    if (count == 0) printf("No courses available.\n");
    printf("===================================================================================================\n");
    mysql_free_result(res);
}

void searchCourse(MYSQL *conn) {
    char keyword[100], escKey[205], query[500];
    printf("\nEnter Course Code or Name keyword to search: ");
    readLine(keyword, sizeof(keyword));

    mysql_real_escape_string(conn, escKey, keyword, strlen(keyword));
    snprintf(query, sizeof(query),
             "SELECT course_id, course_code, course_name, instructor, fees, enrolled_count, capacity "
             "FROM courses WHERE course_code LIKE '%%%s%%' OR course_name LIKE '%%%s%%'",
             escKey, escKey);

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Search Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    int count = 0;
    printf("\n--- Search Results ---\n");
    while ((row = mysql_fetch_row(res))) {
        printf("[%s] %s - %s | Instructor: %s | Fees: %s | Enrolled: %s/%s\n",
               row[0], row[1], row[2], row[3], row[4], row[5], row[6]);
        count++;
    }
    if (count == 0) printf("No matching courses found.\n");
    mysql_free_result(res);
}

void deleteCourse(MYSQL *conn) {
    int id;
    char query[200];

    viewCourses(conn);
    printf("\nEnter Course ID to delete: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid Course ID.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    snprintf(query, sizeof(query), "DELETE FROM courses WHERE course_id = %d", id);
    if (mysql_query(conn, query)) {
        fprintf(stderr, "Delete failed: %s\n", mysql_error(conn));
    } else if (mysql_affected_rows(conn) == 0) {
        printf("No course found with ID %d.\n", id);
    } else {
        char logMsg[120];
        snprintf(logMsg, sizeof(logMsg), "Deleted course ID %d", id);
        logActivity(conn, logMsg);
        printf("Course ID %d deleted successfully.\n", id);
    }
}

void courseManagementMenu(MYSQL *conn) {
    int choice;
    while (1) {
        printf("\n--- COURSE MANAGEMENT ---\n");
        printf("1. Add New Course\n");
        printf("2. View All Courses\n");
        printf("3. Search Course\n");
        printf("4. Delete Course\n");
        printf("5. Back to Main Menu\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input.\n");
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: addCourse(conn); break;
            case 2: viewCourses(conn); break;
            case 3: searchCourse(conn); break;
            case 4: deleteCourse(conn); break;
            case 5: return;
            default: printf("Invalid option (1-5).\n");
        }
    }
}

/* ===================== 2. STUDENT MANAGEMENT ===================== */

void addStudent(MYSQL *conn) {
    char name[100], email[100], phone[20], dept[50];
    char escName[205], escEmail[205], escPhone[45], escDept[105], query[700];

    printf("\n--- Add New Student ---\n");
    printf("Enter Student Name: ");
    readLine(name, sizeof(name));
    if (!isValidText(name)) {
        printf("Invalid Student Name (must contain letters).\n");
        return;
    }

    printf("Enter Email: ");
    readLine(email, sizeof(email));
    if (strchr(email, '@') == NULL) {
        printf("Invalid email format.\n");
        return;
    }

    printf("Enter Phone Number: ");
    readLine(phone, sizeof(phone));

    printf("Enter Department: ");
    readLine(dept, sizeof(dept));
    if (!isValidText(dept)) {
        printf("Invalid Department Name.\n");
        return;
    }

    mysql_real_escape_string(conn, escName, name, strlen(name));
    mysql_real_escape_string(conn, escEmail, email, strlen(email));
    mysql_real_escape_string(conn, escPhone, phone, strlen(phone));
    mysql_real_escape_string(conn, escDept, dept, strlen(dept));

    snprintf(query, sizeof(query),
             "INSERT INTO students (student_name, email, phone, department) "
             "VALUES ('%s', '%s', '%s', '%s')",
             escName, escEmail, escPhone, escDept);

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Failed to add student: %s\n", mysql_error(conn));
    } else {
        char logMsg[200];
        snprintf(logMsg, sizeof(logMsg), "Added student %s (%s)", name, dept);
        logActivity(conn, logMsg);
        printf("Student '%s' added successfully!\n", name);
    }
}

void viewStudents(MYSQL *conn) {
    const char *query =
        "SELECT student_id, student_name, email, phone, department "
        "FROM students ORDER BY student_id";

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Query Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    printf("\n========================================= STUDENTS =========================================\n");
    printf("%-4s | %-22s | %-24s | %-12s | %-20s\n",
           "ID", "Student Name", "Email", "Phone", "Department");
    printf("--------------------------------------------------------------------------------------------\n");

    int count = 0;
    while ((row = mysql_fetch_row(res))) {
        printf("%-4s | %-22s | %-24s | %-12s | %-20s\n",
               row[0], row[1], row[2], row[3] ? row[3] : "N/A", row[4]);
        count++;
    }
    if (count == 0) printf("No students found.\n");
    printf("============================================================================================\n");
    mysql_free_result(res);
}

void searchStudent(MYSQL *conn) {
    char keyword[100], escKey[205], query[450];
    printf("\nEnter Student Name or Department keyword: ");
    readLine(keyword, sizeof(keyword));

    mysql_real_escape_string(conn, escKey, keyword, strlen(keyword));
    snprintf(query, sizeof(query),
             "SELECT student_id, student_name, email, department "
             "FROM students WHERE student_name LIKE '%%%s%%' OR department LIKE '%%%s%%'",
             escKey, escKey);

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Search Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    int count = 0;
    printf("\n--- Search Results ---\n");
    while ((row = mysql_fetch_row(res))) {
        printf("[%s] %s | Email: %s | Dept: %s\n", row[0], row[1], row[2], row[3]);
        count++;
    }
    if (count == 0) printf("No matching students found.\n");
    mysql_free_result(res);
}

void deleteStudent(MYSQL *conn) {
    int id;
    char query[200];

    viewStudents(conn);
    printf("\nEnter Student ID to delete: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid Student ID.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    snprintf(query, sizeof(query), "DELETE FROM students WHERE student_id = %d", id);
    if (mysql_query(conn, query)) {
        fprintf(stderr, "Delete failed: %s\n", mysql_error(conn));
    } else if (mysql_affected_rows(conn) == 0) {
        printf("No student found with ID %d.\n", id);
    } else {
        char logMsg[120];
        snprintf(logMsg, sizeof(logMsg), "Deleted student ID %d", id);
        logActivity(conn, logMsg);
        printf("Student ID %d deleted successfully.\n", id);
    }
}

void studentManagementMenu(MYSQL *conn) {
    int choice;
    while (1) {
        printf("\n--- STUDENT MANAGEMENT ---\n");
        printf("1. Add New Student\n");
        printf("2. View All Students\n");
        printf("3. Search Student\n");
        printf("4. Delete Student\n");
        printf("5. Back to Main Menu\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input.\n");
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: addStudent(conn); break;
            case 2: viewStudents(conn); break;
            case 3: searchStudent(conn); break;
            case 4: deleteStudent(conn); break;
            case 5: return;
            default: printf("Invalid option (1-5).\n");
        }
    }
}

/* ===================== 3. COURSE REGISTRATION ===================== */

void enrollStudent(MYSQL *conn) {
    int studentId, courseId;
    char query[400];

    viewStudents(conn);
    viewCourses(conn);

    printf("\n--- Register Student in Course ---\n");
    printf("Enter Student ID: ");
    if (scanf("%d", &studentId) != 1) {
        printf("Invalid Student ID.\n");
        clearInputBuffer();
        return;
    }

    printf("Enter Course ID: ");
    if (scanf("%d", &courseId) != 1) {
        printf("Invalid Course ID.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    /* Check if student is already ENROLLED or WAITLISTED in this course */
    snprintf(query, sizeof(query),
             "SELECT status FROM registrations "
             "WHERE student_id = %d AND course_id = %d AND status IN ('ENROLLED', 'WAITLISTED')",
             studentId, courseId);

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Check Error: %s\n", mysql_error(conn));
        return;
    }
    MYSQL_RES *chkRes = mysql_store_result(conn);
    if (chkRes && mysql_num_rows(chkRes) > 0) {
        MYSQL_ROW r = mysql_fetch_row(chkRes);
        printf("Student %d is already %s in Course %d.\n", studentId, r[0], courseId);
        mysql_free_result(chkRes);
        return;
    }
    if (chkRes) mysql_free_result(chkRes);

    /* Check course capacity */
    snprintf(query, sizeof(query),
             "SELECT enrolled_count, capacity FROM courses WHERE course_id = %d", courseId);
    if (mysql_query(conn, query)) {
        fprintf(stderr, "Course Lookup Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *cRes = mysql_store_result(conn);
    if (!cRes || mysql_num_rows(cRes) == 0) {
        printf("Course ID %d not found.\n", courseId);
        if (cRes) mysql_free_result(cRes);
        return;
    }

    MYSQL_ROW cRow = mysql_fetch_row(cRes);
    int enrolled = atoi(cRow[0]);
    int capacity = atoi(cRow[1]);
    mysql_free_result(cRes);

    mysql_autocommit(conn, 0);

    if (enrolled < capacity) {
        snprintf(query, sizeof(query),
                 "INSERT INTO registrations (student_id, course_id, status) "
                 "VALUES (%d, %d, 'ENROLLED')", studentId, courseId);
        if (mysql_query(conn, query)) {
            fprintf(stderr, "Enrollment Failed (check Student ID): %s\n", mysql_error(conn));
            mysql_rollback(conn);
            mysql_autocommit(conn, 1);
            return;
        }

        snprintf(query, sizeof(query),
                 "UPDATE courses SET enrolled_count = enrolled_count + 1 WHERE course_id = %d",
                 courseId);
        if (mysql_query(conn, query)) {
            fprintf(stderr, "Seat Update Failed: %s\n", mysql_error(conn));
            mysql_rollback(conn);
            mysql_autocommit(conn, 1);
            return;
        }

        mysql_commit(conn);
        mysql_autocommit(conn, 1);

        char logMsg[150];
        snprintf(logMsg, sizeof(logMsg), "Enrolled Student ID %d in Course ID %d", studentId, courseId);
        logActivity(conn, logMsg);
        printf("Student %d ENROLLED in Course %d successfully!\n", studentId, courseId);
    } else {
        snprintf(query, sizeof(query),
                 "INSERT INTO registrations (student_id, course_id, status) "
                 "VALUES (%d, %d, 'WAITLISTED')", studentId, courseId);
        if (mysql_query(conn, query)) {
            fprintf(stderr, "Waitlist Insert Failed (check Student ID): %s\n", mysql_error(conn));
            mysql_rollback(conn);
            mysql_autocommit(conn, 1);
            return;
        }

        mysql_commit(conn);
        mysql_autocommit(conn, 1);

        char logMsg[150];
        snprintf(logMsg, sizeof(logMsg), "Waitlisted Student ID %d for Course ID %d (Full)", studentId, courseId);
        logActivity(conn, logMsg);
        printf("Course is full (%d/%d). Student %d added to WAITING LIST.\n", enrolled, capacity, studentId);
    }
}

void viewRegistrations(MYSQL *conn, int onlyWaitlist) {
    char query[512];
    if (onlyWaitlist) {
        snprintf(query, sizeof(query),
                 "SELECT r.reg_id, s.student_name, c.course_code, c.course_name, r.status, r.registered_at "
                 "FROM registrations r "
                 "JOIN students s ON r.student_id = s.student_id "
                 "JOIN courses c ON r.course_id = c.course_id "
                 "WHERE r.status = 'WAITLISTED' ORDER BY r.reg_id ASC");
    } else {
        snprintf(query, sizeof(query),
                 "SELECT r.reg_id, s.student_name, c.course_code, c.course_name, r.status, r.registered_at "
                 "FROM registrations r "
                 "JOIN students s ON r.student_id = s.student_id "
                 "JOIN courses c ON r.course_id = c.course_id "
                 "ORDER BY r.reg_id DESC");
    }

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Query Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    printf("\n========================================= %s =========================================\n",
           onlyWaitlist ? "WAITING LIST" : "REGISTRATIONS");
    printf("%-5s | %-20s | %-8s | %-24s | %-11s | %-19s\n",
           "RegID", "Student", "Code", "Course", "Status", "Timestamp");
    printf("-----------------------------------------------------------------------------------------------------\n");

    int count = 0;
    while ((row = mysql_fetch_row(res))) {
        printf("%-5s | %-20s | %-8s | %-24s | %-11s | %-19s\n",
               row[0], row[1], row[2], row[3], row[4], row[5]);
        count++;
    }
    if (count == 0) printf("No records found.\n");
    printf("=====================================================================================================\n");
    mysql_free_result(res);
}

void dropRegistration(MYSQL *conn) {
    int regId;
    char query[350];

    viewRegistrations(conn, 0);
    printf("\nEnter Registration ID to drop: ");
    if (scanf("%d", &regId) != 1) {
        printf("Invalid Registration ID.\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    snprintf(query, sizeof(query),
             "SELECT student_id, course_id, status FROM registrations WHERE reg_id = %d", regId);
    if (mysql_query(conn, query)) {
        fprintf(stderr, "Lookup Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) {
        printf("Registration ID %d not found.\n", regId);
        if (res) mysql_free_result(res);
        return;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    int studentId = atoi(row[0]);
    int courseId = atoi(row[1]);
    char status[20];
    strncpy(status, row[2], sizeof(status) - 1);
    status[sizeof(status) - 1] = '\0';
    mysql_free_result(res);

    if (strcmp(status, "DROPPED") == 0) {
        printf("Registration ID %d is already dropped.\n", regId);
        return;
    }

    mysql_autocommit(conn, 0);

    snprintf(query, sizeof(query),
             "UPDATE registrations SET status = 'DROPPED' WHERE reg_id = %d", regId);
    if (mysql_query(conn, query)) {
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        fprintf(stderr, "Drop failed: %s\n", mysql_error(conn));
        return;
    }

    if (strcmp(status, "ENROLLED") == 0) {
        /* Check if someone is waiting for this course (FIFO promotion) */
        snprintf(query, sizeof(query),
                 "SELECT reg_id, student_id FROM registrations "
                 "WHERE course_id = %d AND status = 'WAITLISTED' "
                 "ORDER BY reg_id ASC LIMIT 1", courseId);

        if (mysql_query(conn, query) == 0) {
            MYSQL_RES *wRes = mysql_store_result(conn);
            if (wRes && mysql_num_rows(wRes) > 0) {
                MYSQL_ROW wRow = mysql_fetch_row(wRes);
                int nextRegId = atoi(wRow[0]);
                int nextStudentId = atoi(wRow[1]);
                mysql_free_result(wRes);

                snprintf(query, sizeof(query),
                         "UPDATE registrations SET status = 'ENROLLED' WHERE reg_id = %d", nextRegId);
                mysql_query(conn, query);

                printf("Seat filled automatically: Waitlisted Student ID %d promoted to ENROLLED!\n",
                       nextStudentId);
            } else {
                if (wRes) mysql_free_result(wRes);
                snprintf(query, sizeof(query),
                         "UPDATE courses SET enrolled_count = GREATEST(enrolled_count - 1, 0) "
                         "WHERE course_id = %d", courseId);
                mysql_query(conn, query);
            }
        }
    }

    mysql_commit(conn);
    mysql_autocommit(conn, 1);

    char logMsg[150];
    snprintf(logMsg, sizeof(logMsg), "Dropped Reg ID %d (Student %d, Course %d)", regId, studentId, courseId);
    logActivity(conn, logMsg);
    printf("Registration ID %d marked as DROPPED.\n", regId);
}

void registrationMenu(MYSQL *conn) {
    int choice;
    while (1) {
        printf("\n--- COURSE REGISTRATION ---\n");
        printf("1. Enroll Student in Course (Auto-Waitlist if Full)\n");
        printf("2. Drop Course (Auto-Promote Waitlist)\n");
        printf("3. View All Registrations\n");
        printf("4. View Waiting List\n");
        printf("5. Back to Main Menu\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input.\n");
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: enrollStudent(conn); break;
            case 2: dropRegistration(conn); break;
            case 3: viewRegistrations(conn, 0); break;
            case 4: viewRegistrations(conn, 1); break;
            case 5: return;
            default: printf("Invalid option (1-5).\n");
        }
    }
}

/* ===================== 4. REPORTS & ACTIVITY LOG ===================== */

void viewSummaryReport(MYSQL *conn) {
    const char *query =
        "SELECT c.course_code, c.course_name, c.enrolled_count, c.capacity, "
        "(SELECT COUNT(*) FROM registrations r WHERE r.course_id = c.course_id AND r.status = 'WAITLISTED') AS waitlisted, "
        "(c.enrolled_count * c.fees) AS total_fees "
        "FROM courses c ORDER BY c.course_id";

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Report Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    printf("\n====================================== ENROLLMENT REPORT ======================================\n");
    printf("%-8s | %-28s | %-10s | %-10s | %-14s\n",
           "Code", "Course Name", "Enrolled", "Waitlist", "Fees Collected");
    printf("-----------------------------------------------------------------------------------------------\n");

    while ((row = mysql_fetch_row(res))) {
        char ratio[20];
        snprintf(ratio, sizeof(ratio), "%s/%s", row[2], row[3]);
        printf("%-8s | %-28s | %-10s | %-10s | INR %-10s\n",
               row[0], row[1], ratio, row[4], row[5]);
    }
    printf("===============================================================================================\n");
    mysql_free_result(res);
}

void viewActivityLog(MYSQL *conn) {
    const char *query =
        "SELECT log_id, action_desc, created_at FROM activity_log ORDER BY log_id DESC LIMIT 20";

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Log Error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    printf("\n============================== RECENT ACTIVITY LOG ==============================\n");
    printf("%-5s | %-50s | %-19s\n", "ID", "Action", "Timestamp");
    printf("---------------------------------------------------------------------------------\n");

    int count = 0;
    while ((row = mysql_fetch_row(res))) {
        printf("%-5s | %-50s | %-19s\n", row[0], row[1], row[2]);
        count++;
    }
    if (count == 0) printf("No activity recorded yet.\n");
    printf("=================================================================================\n");
    mysql_free_result(res);
}

void reportsMenu(MYSQL *conn) {
    int choice;
    while (1) {
        printf("\n--- REPORTS & ACTIVITY HISTORY ---\n");
        printf("1. Course Enrollment & Fees Report\n");
        printf("2. View Recent Activity Log\n");
        printf("3. Back to Main Menu\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input.\n");
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: viewSummaryReport(conn); break;
            case 2: viewActivityLog(conn); break;
            case 3: return;
            default: printf("Invalid option (1-3).\n");
        }
    }
}

/* ===================== MAIN MENU ===================== */

int main() {
    MYSQL *conn = connectDatabase();
    int choice;

    printf("Connected to MySQL (%s) successfully!\n", DB_NAME);

    while (1) {
        printf("\n========== COURSE MANAGEMENT PORTAL ==========\n");
        printf("1. Course Management\n");
        printf("2. Student Management\n");
        printf("3. Course Registration & Waiting List\n");
        printf("4. Reports & Activity History\n");
        printf("5. Exit\n");
        printf("==============================================\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Enter a number (1-5).\n");
            clearInputBuffer();
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: courseManagementMenu(conn); break;
            case 2: studentManagementMenu(conn); break;
            case 3: registrationMenu(conn); break;
            case 4: reportsMenu(conn); break;
            case 5:
                mysql_close(conn);
                printf("Exiting Course Management Portal. Goodbye!\n");
                return 0;
            default:
                printf("Invalid choice! Select between 1 and 5.\n");
        }
    }
}
