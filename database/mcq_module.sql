
CREATE DATABASE IF NOT EXISTS smart_interview_db;
USE smart_interview_db;

-- 1. MCQ question bank
CREATE TABLE IF NOT EXISTS mcq_questions (
    question_id INT AUTO_INCREMENT PRIMARY KEY,
    subject VARCHAR(100) NOT NULL,
    question_text TEXT NOT NULL,
    option_a VARCHAR(500) NOT NULL,
    option_b VARCHAR(500) NOT NULL,
    option_c VARCHAR(500) NOT NULL,
    option_d VARCHAR(500) NOT NULL,
    correct_option CHAR(1) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    CHECK (correct_option IN ('A','B','C','D'))
);

-- 2. Candidate MCQ attempts
CREATE TABLE IF NOT EXISTS mcq_attempts (
    attempt_id INT AUTO_INCREMENT PRIMARY KEY,
    candidate_id INT NOT NULL,
    subject VARCHAR(100) NOT NULL,
    total_questions INT NOT NULL DEFAULT 10,
    correct_answers INT DEFAULT 0,
    score DECIMAL(5,2) DEFAULT 0,
    started_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    completed_at TIMESTAMP NULL,

    FOREIGN KEY (candidate_id)
        REFERENCES candidates(candidate_id)
        ON DELETE CASCADE
);

-- 3. Questions assigned to an attempt
CREATE TABLE IF NOT EXISTS mcq_attempt_questions (
    id INT AUTO_INCREMENT PRIMARY KEY,
    attempt_id INT NOT NULL,
    question_id INT NOT NULL,

    FOREIGN KEY (attempt_id)
        REFERENCES mcq_attempts(attempt_id)
        ON DELETE CASCADE,

    FOREIGN KEY (question_id)
        REFERENCES mcq_questions(question_id),

    UNIQUE (attempt_id, question_id)
);

-- 4. Candidate submitted answers
CREATE TABLE IF NOT EXISTS mcq_answers (
    answer_id INT AUTO_INCREMENT PRIMARY KEY,
    attempt_id INT NOT NULL,
    question_id INT NOT NULL,
    selected_option CHAR(1) NOT NULL,
    is_correct BOOLEAN NOT NULL,

    FOREIGN KEY (attempt_id)
        REFERENCES mcq_attempts(attempt_id)
        ON DELETE CASCADE,

    FOREIGN KEY (question_id)
        REFERENCES mcq_questions(question_id),

    UNIQUE (attempt_id, question_id),

    CHECK (selected_option IN ('A','B','C','D'))
);

-- Verify database
SHOW TABLES;

SELECT subject, COUNT(*) AS total_questions
FROM mcq_questions
GROUP BY subject;
