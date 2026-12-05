CREATE USER IF NOT EXISTS 'interview_app'@'localhost'
IDENTIFIED BY 'YourOwnStrongPassword123!';

ALTER USER 'interview_app'@'localhost'
IDENTIFIED BY 'root';

GRANT SELECT, INSERT, UPDATE, DELETE
ON smart_interview_db.*
TO 'interview_app'@'localhost';

FLUSH PRIVILEGES;
SHOW GRANTS FOR 'interview_app'@'localhost';

ALTER USER 'root'@'localhost'
IDENTIFIED BY 'SQLroot';

ALTER USER 'interview_app'@'localhost'
IDENTIFIED BY 'SQLroot';

FLUSH PRIVILEGES;