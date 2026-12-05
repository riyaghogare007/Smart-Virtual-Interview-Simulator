
const subject = sessionStorage.getItem("mcqSubject");

const subjectName = document.getElementById("subjectName");
const questionsContainer = document.getElementById("questionsContainer");
const submitButton = document.getElementById("submitButton");
const statusMessage = document.getElementById("statusMessage");

let questions = [];
let attemptId = null;
let isSubmitting = false;

// =====================================
// SAFE API RESPONSE HANDLER
// =====================================

async function readApiResponse(response) {
    const responseText = await response.text();

    if (!responseText.trim()) {
        throw new Error(
            `Server returned an empty response (HTTP ${response.status}).`
        );
    }

    let data;

    try {
        data = JSON.parse(responseText);
    } catch (error) {
        throw new Error(
            `Server returned invalid JSON (HTTP ${response.status}).`
        );
    }

    if (!response.ok || data.success !== true) {
        throw new Error(
            data.error || `Server error: HTTP ${response.status}`
        );
    }

    return data;
}

// =====================================
// INITIALIZATION
// =====================================

if (!subject) {
    subjectName.textContent = "No subject selected";

    questionsContainer.textContent =
        "Please select a subject from the MCQ Aptitude Test page.";

    submitButton.disabled = true;
} else {
    subjectName.textContent = "Subject: " + subject;
    submitButton.disabled = true;

    loadQuestions();
}

// =====================================
// LOAD MCQ QUESTIONS
// =====================================

async function loadQuestions() {
    questionsContainer.textContent = "Loading questions...";

    try {
        const url =
            "/api/mcq-questions?subject=" +
            encodeURIComponent(subject);

        const response = await fetch(url, {
            method: "GET",
            credentials: "same-origin",
            cache: "no-store",
            headers: {
                "Accept": "application/json"
            }
        });

        const data = await readApiResponse(response);

        if (!Array.isArray(data.questions)) {
            throw new Error("Invalid questions data received from server.");
        }

        if (data.questions.length !== 10) {
            throw new Error(
                `Expected 10 questions but received ${data.questions.length}.`
            );
        }

        if (!Number.isInteger(Number(data.attempt_id)) ||
            Number(data.attempt_id) <= 0) {
            throw new Error("Invalid attempt ID received from server.");
        }

        attemptId = Number(data.attempt_id);
        questions = data.questions;

        displayQuestions();

        submitButton.disabled = false;

        statusMessage.textContent =
            "Answer all ten questions before submitting.";

    } catch (error) {
        console.error("MCQ loading error:", error);

        questions = [];
        attemptId = null;

        questionsContainer.textContent =
            "Unable to load MCQ questions: " + error.message;

        submitButton.disabled = true;
    }
}

// =====================================
// DISPLAY MCQ QUESTIONS
// =====================================

function displayQuestions() {
    questionsContainer.innerHTML = "";

    questions.forEach((question, index) => {
        const card = document.createElement("div");
        card.className = "question-card";

        const heading = document.createElement("h3");
        heading.textContent = `Question ${index + 1}`;

        const questionText = document.createElement("p");
        questionText.className = "question-text";
        questionText.textContent = question.question_text;

        card.appendChild(heading);
        card.appendChild(questionText);

        const options = [
            ["A", question.option_a],
            ["B", question.option_b],
            ["C", question.option_c],
            ["D", question.option_d]
        ];

        options.forEach(([letter, optionText]) => {
            const label = document.createElement("label");
            label.className = "option";

            const radio = document.createElement("input");
            radio.type = "radio";
            radio.name = "question_" + question.question_id;
            radio.value = letter;
            radio.dataset.questionId = question.question_id;

            const text = document.createElement("span");
            text.textContent = letter + ". " + optionText;

            label.appendChild(radio);
            label.appendChild(text);

            card.appendChild(label);
        });

        questionsContainer.appendChild(card);
    });
}

// =====================================
// SUBMIT MCQ ANSWERS
// =====================================

submitButton.addEventListener("click", async function () {

    if (isSubmitting) return;

    if (!attemptId || questions.length !== 10) {
        statusMessage.textContent =
            "Questions have not loaded correctly. Please refresh the page.";
        return;
    }

    const answers = [];

    questions.forEach(question => {
        const selectedOption = document.querySelector(
            `input[name="question_${question.question_id}"]:checked`
        );

        if (selectedOption) {
            answers.push({
                question_id: Number(question.question_id),
                selected_option: selectedOption.value
            });
        }
    });

    if (answers.length !== 10) {
        statusMessage.textContent =
            `Please answer all ten questions. You have answered ${answers.length} of 10.`;

        return;
    }

    isSubmitting = true;
    submitButton.disabled = true;

    statusMessage.textContent = "Submitting your answers. Please wait...";

    try {
        const response = await fetch("/api/mcq-submit", {
            method: "POST",
            credentials: "same-origin",
            cache: "no-store",
            headers: {
                "Content-Type": "application/json",
                "Accept": "application/json"
            },
            body: JSON.stringify({
                attempt_id: attemptId,
                answers: answers
            })
        });

        const data = await readApiResponse(response);

        const selectedAnswers = questions.map(question => {
            const selected = answers.find(
                item => item.question_id === Number(question.question_id)
            );

            return {
                question_id: Number(question.question_id),
                question_text: question.question_text,
                option_a: question.option_a,
                option_b: question.option_b,
                option_c: question.option_c,
                option_d: question.option_d,
                selected_option: selected.selected_option
            };
        });

        sessionStorage.setItem(
            "mcqResults",
            JSON.stringify({
                subject: subject,
                attempt_id: attemptId,
                answers: selectedAnswers,
                result: data
            })
        );

        window.location.href = "/User/mcq_result.html";

    } catch (error) {
        console.error("MCQ submission error:", error);

        statusMessage.textContent = error.message;

        isSubmitting = false;
        submitButton.disabled = false;
    }
});
