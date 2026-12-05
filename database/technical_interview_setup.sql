USE smart_interview_db;
SHOW TABLES;
DESCRIBE candidates;



-- Store technical interview questions
CREATE TABLE IF NOT EXISTS technical_questions (
    question_id INT AUTO_INCREMENT PRIMARY KEY,
    subject VARCHAR(100) NOT NULL,
    question_text TEXT NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
-- Store each candidate's interview attempt
CREATE TABLE IF NOT EXISTS technical_interview_attempts (
    attempt_id INT AUTO_INCREMENT PRIMARY KEY,
    candidate_id INT NOT NULL,
    subject VARCHAR(100) NOT NULL,
    started_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    completed_at TIMESTAMP NULL,
    FOREIGN KEY (candidate_id)
        REFERENCES candidates(candidate_id)
        ON DELETE CASCADE
);

-- Store candidate answers and AI feedback
CREATE TABLE IF NOT EXISTS technical_answers (
    answer_id INT AUTO_INCREMENT PRIMARY KEY,
    attempt_id INT NOT NULL,
    question_id INT NOT NULL,
    candidate_answer TEXT NOT NULL,
    gemini_feedback TEXT,
    FOREIGN KEY (attempt_id)
        REFERENCES technical_interview_attempts(attempt_id)
        ON DELETE CASCADE,
    FOREIGN KEY (question_id)
        REFERENCES technical_questions(question_id)
);

-- Verify the tables
SHOW TABLES;
SHOW CREATE TABLE technical_interview_attempts;
SELECT
    COLUMN_NAME,
    REFERENCED_TABLE_NAME
FROM information_schema.KEY_COLUMN_USAGE
WHERE TABLE_SCHEMA = 'smart_interview_db'
  AND TABLE_NAME = 'technical_interview_attempts'
  AND REFERENCED_TABLE_NAME IS NOT NULL;
  
  
USE smart_interview_db;

INSERT INTO technical_questions (subject, question_text)
VALUES
-- C Programming
('C Programming', 'What is the difference between a compiler and an interpreter?'),
('C Programming', 'What are pointers in C?'),
('C Programming', 'What is the difference between an array and a pointer?'),
('C Programming', 'Explain the difference between malloc() and calloc().'),
('C Programming', 'What is a structure in C?'),
('C Programming', 'What is recursion?'),
('C Programming', 'What is the difference between call by value and call by reference?'),
('C Programming', 'What are storage classes in C?'),

-- C++ Programming
('C++ Programming', 'What are the main features of C++?'),
('C++ Programming', 'What is the difference between C and C++?'),
('C++ Programming', 'What is a constructor in C++?'),
('C++ Programming', 'What is a destructor in C++?'),
('C++ Programming', 'What is function overloading?'),
('C++ Programming', 'What is operator overloading?'),
('C++ Programming', 'What is the difference between a pointer and a reference?'),
('C++ Programming', 'What is the purpose of the virtual keyword?'),

-- OOP Concepts
('OOP Concepts', 'What is object-oriented programming?'),
('OOP Concepts', 'Explain the four main principles of OOP.'),
('OOP Concepts', 'What is encapsulation?'),
('OOP Concepts', 'What is inheritance?'),
('OOP Concepts', 'What is polymorphism?'),
('OOP Concepts', 'What is abstraction?'),
('OOP Concepts', 'What is the difference between a class and an object?'),
('OOP Concepts', 'What is the difference between method overloading and overriding?'),

-- DBMS and SQL
('DBMS and SQL', 'What is a DBMS?'),
('DBMS and SQL', 'What is the difference between DBMS and RDBMS?'),
('DBMS and SQL', 'What is a primary key?'),
('DBMS and SQL', 'What is a foreign key?'),
('DBMS and SQL', 'What is normalization?'),
('DBMS and SQL', 'Explain the different types of SQL joins.'),
('DBMS and SQL', 'What is the difference between DELETE, DROP and TRUNCATE?'),
('DBMS and SQL', 'What are ACID properties in database transactions?'),

-- Operating Systems
('Operating Systems', 'What is an operating system?'),
('Operating Systems', 'What is a process?'),
('Operating Systems', 'What is a thread?'),
('Operating Systems', 'What is the difference between a process and a thread?'),
('Operating Systems', 'What is deadlock?'),
('Operating Systems', 'What is virtual memory?'),
('Operating Systems', 'What is CPU scheduling?'),
('Operating Systems', 'What is the difference between paging and segmentation?'),

-- Computer Networks
('Computer Networks', 'What is a computer network?'),
('Computer Networks', 'What is the difference between LAN, MAN and WAN?'),
('Computer Networks', 'What is an IP address?'),
('Computer Networks', 'What is the difference between TCP and UDP?'),
('Computer Networks', 'What is DNS?'),
('Computer Networks', 'Explain the OSI model.'),
('Computer Networks', 'What is the difference between HTTP and HTTPS?'),
('Computer Networks', 'What is a MAC address?'),

-- Java Programming
('Java Programming', 'What are the main features of Java?'),
('Java Programming', 'What is JVM?'),
('Java Programming', 'What is the difference between JDK, JRE and JVM?'),
('Java Programming', 'What is a constructor in Java?'),
('Java Programming', 'What is the difference between == and equals()?'),
('Java Programming', 'What is exception handling?'),
('Java Programming', 'What is an interface in Java?'),
('Java Programming', 'What is the difference between an abstract class and an interface?'),

-- Python Programming
('Python Programming', 'What are the main features of Python?'),
('Python Programming', 'What is the difference between a list and a tuple?'),
('Python Programming', 'What is a dictionary in Python?'),
('Python Programming', 'What is indentation in Python?'),
('Python Programming', 'What is the difference between mutable and immutable objects?'),
('Python Programming', 'What are Python functions?'),
('Python Programming', 'What is a lambda function?'),
('Python Programming', 'What is exception handling in Python?');

SELECT subject, COUNT(*) AS total_questions
FROM technical_questions
GROUP BY subject
ORDER BY subject;
