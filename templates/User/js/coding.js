
const questionList = document.getElementById("questionList");
const difficultyFilter = document.getElementById("difficultyFilter");
const programOutput = document.getElementById("programOutput");

const emptyMessage = document.getElementById("emptyMessage");
const questionWorkspace = document.getElementById("questionWorkspace");

const questionTitle = document.getElementById("questionTitle");
const questionDescription = document.getElementById("questionDescription");
const sampleInput = document.getElementById("sampleInput");
const sampleOutput = document.getElementById("sampleOutput");

const languageSelect = document.getElementById("languageSelect");
const codeEditor = document.getElementById("codeEditor");

const resetButton = document.getElementById("resetButton");
const runButton = document.getElementById("runButton");
const statusMessage = document.getElementById("statusMessage");

let questions = [];
let selectedQuestion = null;

const starterCode = {
    cpp: `#include <iostream>
using namespace std;

int main() {

    // Write your code here

    return 0;
}`,

    java: `public class Main {
    public static void main(String[] args) {

        // Write your code here

    }
}`,

    python: `# Write your code here

`
};

// ======================================
// FETCH QUESTIONS FROM MYSQL DATABASE
// ======================================

async function loadQuestions() {

    questionList.textContent = "Loading questions...";

    try {

        const response = await fetch(
            "/api/coding-questions?difficulty=All",
            {
                method: "GET",
                credentials: "same-origin"
            }
        );

        if (response.status === 401 || response.status === 403) {
            window.location.href = "/User/user_login.html";
            return;
        }

        const data = await response.json();

        if (!response.ok || !data.success) {
            throw new Error(
                data.message || "Unable to load coding questions."
            );
        }

        // Convert database response into frontend format.
        questions = data.questions.map(question => ({
            id: question.question_id,
            title: question.title,
            difficulty: question.difficulty,
            description: question.description,
            input: question.sample_input || "No sample input available.",
            output: question.sample_output || "No sample output available."
        }));

        renderQuestions();

        statusMessage.textContent =
            `${questions.length} coding questions loaded successfully.`;

    }
    catch (error) {

        console.error("Coding questions error:", error);

        questionList.textContent =
            "Unable to load questions. Please refresh the page.";

        statusMessage.textContent =
            error.message || "Something went wrong while loading questions.";
    }
}

// ======================================
// DISPLAY QUESTION LIST
// ======================================

function renderQuestions() {

    const selectedDifficulty = difficultyFilter.value;

    questionList.innerHTML = "";

    const filteredQuestions = questions.filter(question =>
        selectedDifficulty === "All" ||
        question.difficulty === selectedDifficulty
    );

    filteredQuestions.forEach(question => {

        const card = document.createElement("div");

        card.className = "question-card";

        if (selectedQuestion &&
            selectedQuestion.id === question.id) {

            card.classList.add("active");
        }

        const title = document.createElement("h4");
        title.textContent = question.title;

        const difficulty = document.createElement("span");

        difficulty.className =
            "difficulty " + question.difficulty.toLowerCase();

        difficulty.textContent = question.difficulty;

        card.appendChild(title);
        card.appendChild(difficulty);

        card.addEventListener("click", () => {
            selectQuestion(question);
        });

        questionList.appendChild(card);
    });

    if (filteredQuestions.length === 0) {

        const message = document.createElement("p");

        message.textContent = questions.length === 0
            ? "No coding questions are available."
            : "No questions found for this difficulty.";

        questionList.appendChild(message);
    }
}

// ======================================
// SELECT A QUESTION
// ======================================

function selectQuestion(question) {

    selectedQuestion = question;
    programOutput.textContent = "Run your code to see the output here.";

    emptyMessage.classList.add("hidden");
    questionWorkspace.classList.remove("hidden");

    questionTitle.textContent = question.title;

    questionDescription.textContent =
        question.description;

    sampleInput.textContent =
        question.input;

    sampleOutput.textContent =
        question.output;

    loadStarterCode();

    statusMessage.textContent =
        "Question selected. Choose a language and write your solution.";

    renderQuestions();
}

// ======================================
// LOAD STARTER CODE
// ======================================

function loadStarterCode() {

    const language = languageSelect.value;

    codeEditor.value = starterCode[language];
}

// ======================================
// LANGUAGE CHANGE
// ======================================

languageSelect.addEventListener("change", () => {
    if (selectedQuestion) {
        loadStarterCode();

        programOutput.textContent =
            "Run your code to see the output here.";

        statusMessage.textContent =
            "Starter code loaded for " + languageSelect.value + ".";
    }
});

// ======================================
// DIFFICULTY FILTER
// ======================================

difficultyFilter.addEventListener("change", () => {

    renderQuestions();
});

// ======================================
// RESET CODE EDITOR
// ======================================

resetButton.addEventListener("click", () => {
    if (selectedQuestion) {
        loadStarterCode();

        programOutput.textContent =
            "Run your code to see the output here.";

        statusMessage.textContent = "Editor reset successfully.";
    }
});

// ======================================
// RUN CODE
// ======================================

runButton.addEventListener("click", async () => {
    if (!selectedQuestion) {
        statusMessage.textContent = "Please select a question first.";
        return;
    }

    const sourceCode = codeEditor.value.trim();

    if (!sourceCode) {
        statusMessage.textContent = "Please write some code first.";
        return;
    }

    runButton.disabled = true;
    programOutput.textContent = "Executing code...";
    statusMessage.textContent = "Running your code...";

    try {
        const response = await fetch("/api/run-code", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            credentials: "same-origin",
            body: JSON.stringify({
                language: languageSelect.value,
                source_code: sourceCode,
                input: sampleInput.textContent
            })
        });

        const data = await response.json();

        if (!response.ok || !data.success) {
            throw new Error(data.message || "Code execution failed.");
        }

        const result = data.result;

        const actualOutput =
            result.output ??
            result.stdout ??
            "";

        programOutput.textContent = actualOutput;

        function normalizeOutput(output) {
            return String(output)
                .trim()
                .replace(/\r\n/g, "\n");
        }

        const actual = normalizeOutput(actualOutput);
        const expected = normalizeOutput(sampleOutput.textContent);

        if (result.error || result.stderr) {
            statusMessage.textContent =
                "Compilation or execution error. Check your code.";
        } else if (actual === expected) {
            statusMessage.textContent =
                "Passed! Your output matches the expected output.";
        } else {
            statusMessage.textContent =
                "Failed! Your output does not match the expected output.";
        }

    } catch (error) {
        console.error("Run code error:", error);

        programOutput.textContent = "Code execution failed.";
        statusMessage.textContent = error.message;

    } finally {
        runButton.disabled = false;
    }
});


// ======================================
// INITIALIZE CODING ROUND
// ======================================

loadQuestions();
