CREATE DATABASE IF NOT EXISTS course_portal_db;
USE course_portal_db;

-- 1. Courses Table
CREATE TABLE IF NOT EXISTS courses (
    course_id INT AUTO_INCREMENT PRIMARY KEY,
    course_code VARCHAR(20) NOT NULL UNIQUE,
    course_name VARCHAR(100) NOT NULL,
    credits INT NOT NULL
);

-- 2. Students Table
CREATE TABLE IF NOT EXISTS students (
    student_id INT AUTO_INCREMENT PRIMARY KEY,
    student_name VARCHAR(100) NOT NULL,
    email VARCHAR(100) NOT NULL UNIQUE
);

-- 3. Course Registrations Table
CREATE TABLE IF NOT EXISTS registrations (
    reg_id INT AUTO_INCREMENT PRIMARY KEY,
    student_id INT NOT NULL,
    course_id INT NOT NULL,
    reg_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY unique_enrollment (student_id, course_id),
    FOREIGN KEY (student_id) REFERENCES students(student_id) ON DELETE CASCADE,
    FOREIGN KEY (course_id) REFERENCES courses(course_id) ON DELETE CASCADE
);

-- Sample Data for Quick Testing
INSERT INTO courses (course_code, course_name, credits) VALUES
('CS101', 'C Programming Fundamentals', 4),
('CS102', 'Database Management Systems', 4),
('CS103', 'Data Structures & Algorithms', 3);

INSERT INTO students (student_name, email) VALUES
('Aarav Sharma', 'aarav@example.com'),
('Priya Verma', 'priya@example.com');