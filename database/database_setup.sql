
CREATE DATABASE IF NOT EXISTS smart_interview_db;

USE smart_interview_db;

CREATE TABLE IF NOT EXISTS candidates (
    candidate_id INT AUTO_INCREMENT PRIMARY KEY,
    full_name VARCHAR(100) NOT NULL,
    email VARCHAR(150) NOT NULL UNIQUE,
    phone VARCHAR(20) NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

USE smart_interview_db;

SHOW TABLES;

DESCRIBE candidates;
USE smart_interview_db;

SELECT
    candidate_id,
    full_name,
    email,
    phone,
    created_at
FROM candidates;

USE smart_interview_db;

SHOW TABLES;


USE smart_interview_db;

CREATE TABLE admins (
    admin_id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    email VARCHAR(150) NOT NULL UNIQUE,
    password_hash VARCHAR(255) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
DESCRIBE admins;
