# Smart Virtual Interview Simulator

An AI-powered virtual interview preparation platform developed using C++ and modern web technologies. The system helps candidates prepare for interviews through MCQ tests, technical interviews, HR interviews, and coding assessments.

## Features

### Candidate Module
- Candidate registration and login
- Personalized candidate dashboard
- Aptitude and MCQ assessments
- Technical interview practice
- HR interview practice with voice input
- Online coding assessments
- Interview results and performance tracking

### Admin Module
- Secure admin login
- Admin dashboard with statistics
- Manage registered candidates
- Activate and deactivate candidates
- View candidate performance
- Add, edit, and delete MCQ questions

### AI and Assessment
- AI-powered technical interview feedback using Gemini
- Randomized MCQ questions
- Online code execution
- Support for C, C++, Java, and Python

## Technologies Used

| Component | Technology |
|---|---|
| Backend | C++ |
| Frontend | HTML, CSS, JavaScript |
| Database | MySQL |
| AI Integration | Google Gemini API |
| Code Execution | OnlineCompiler API |
| HTTP Server | cpp-httplib |
| JSON Handling | nlohmann/json |
| Build System | CMake |
| IDE | Visual Studio Code |

## Project Structure

```text
Smart-Virtual-Interview-Simulator/
│
├── database/
├── include/
├── src/
├── static/
│   ├── css/
│   └── js/
├── templates/
│   ├── Admin/
│   └── User/
├── third-party/
├── main.cpp
├── mysql_test.cpp
├── CmakeLists.txt
└── README.md
```

## Database

The project uses MySQL with the database name:

`smart_interview_db`

Database setup scripts are available in the `database/` directory.

## Configuration

Configure the required environment variables on your local system:

- `MYSQL_USER`
- `MYSQL_PASSWORD`
- `GEMINI_API_KEY`
- `ONLINECOMPILER_API_KEY`
- `ADMIN_SETUP_TOKEN`

Never upload actual API keys, passwords, or private user information to GitHub.

## Build and Run

Configure the project:

```bash
cmake -S . -B build
```

Build:

```bash
cmake --build build --config Release
```

Run the application on Windows:

```bash
build/Release/SmartVirtualInterviewSimulator.exe
```

Open the application in your browser:

`http://127.0.0.1:8080`

Ensure MySQL and the required environment variables are configured before running.

## Purpose

The main objective of this project is to provide an interactive platform for students and job seekers to practice interviews, improve technical knowledge, evaluate coding skills, and track their preparation progress.

## Developer

**Riya Dattatray Ghogare**

Diploma in Computer Engineering

---

*Developed as an academic project.*