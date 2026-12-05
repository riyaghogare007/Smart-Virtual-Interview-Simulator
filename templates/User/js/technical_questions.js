
const subject = sessionStorage.getItem("technicalSubject");

const subjectName = document.getElementById("subjectName");
const questionsContainer = document.getElementById("questionsContainer");
const submitButton = document.getElementById("submitButton");
const statusMessage = document.getElementById("statusMessage");

let questions = [];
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

    if (!response.ok) {
        throw new Error(
            data.error || `Server error: HTTP ${response.status}`
        );
    }

    if (data.success !== true) {
        throw new Error(data.error || "The request was unsuccessful.");
    }

    return data;
}

// =====================================
// SPEECH RECOGNITION
// =====================================

const SpeechRecognition =
    window.SpeechRecognition || window.webkitSpeechRecognition;

let recognition = null;
let activeTextarea = null;
let activeStatus = null;
let isRecording = false;

if (SpeechRecognition) {
    recognition = new SpeechRecognition();

    recognition.lang = "en-IN";
    recognition.continuous = true;
    recognition.interimResults = true;

    recognition.onresult = function (event) {
        if (!activeTextarea) return;

        let finalTranscript = "";
        let interimTranscript = "";

        for (let i = event.resultIndex; i < event.results.length; i++) {
            const transcript = event.results[i][0].transcript;

            if (event.results[i].isFinal) {
                finalTranscript += transcript + " ";
            } else {
                interimTranscript += transcript;
            }
        }

        if (finalTranscript) {
            const existingText = activeTextarea.value;

            activeTextarea.value =
                existingText +
                (existingText && !existingText.endsWith(" ") ? " " : "") +
                finalTranscript;

            activeTextarea.dispatchEvent(
                new Event("input", { bubbles: true })
            );
        }

        if (activeStatus) {
            activeStatus.textContent = interimTranscript
                ? "Listening: " + interimTranscript
                : "Recording...";
        }
    };

    recognition.onerror = function (event) {
        isRecording = false;

        if (activeStatus) {
            activeStatus.textContent =
                "Voice recognition error: " +
                event.error +
                ". You can continue typing.";
        }

        updateRecordingButtons();
    };

    recognition.onend = function () {
        isRecording = false;

        if (activeStatus &&
            activeStatus.textContent === "Recording...") {
            activeStatus.textContent = "Recording stopped.";
        }

        updateRecordingButtons();
    };
}

// =====================================
// INITIALIZATION
// =====================================

if (!subject) {
    subjectName.textContent = "No subject selected";

    questionsContainer.textContent =
        "Please select a subject from the Technical Interview page.";

    submitButton.disabled = true;
} else {
    subjectName.textContent = "Subject: " + subject;
    submitButton.disabled = true;

    loadQuestions();
}

// =====================================
// LOAD TECHNICAL QUESTIONS
// =====================================

async function loadQuestions() {
    questionsContainer.textContent = "Loading questions...";

    try {
        const url =
            "/api/technical-questions?subject=" +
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

        if (data.questions.length !== 5) {
            throw new Error(
                `Expected 5 questions but received ${data.questions.length}.`
            );
        }

        questions = data.questions;

        displayQuestions();

        submitButton.disabled = false;

        statusMessage.textContent =
            "Answer all five questions before submitting.";

    } catch (error) {
        console.error("Question loading error:", error);

        questions = [];

        questionsContainer.textContent =
            "Unable to load technical questions: " + error.message;

        submitButton.disabled = true;
    }
}

// =====================================
// DISPLAY QUESTIONS
// =====================================

function displayQuestions() {
    questionsContainer.innerHTML = "";

    questions.forEach((question, index) => {
        const card = document.createElement("div");

        card.className = "question-card";

        const heading = document.createElement("h3");

        heading.textContent = `Question ${index + 1}`;

        const questionText = document.createElement("p");

        questionText.textContent = question.question_text;

        const answer = document.createElement("textarea");

        answer.rows = 5;
        answer.placeholder = "Write your answer here...";
        answer.dataset.questionId = question.question_id;

        const voiceControls = document.createElement("div");

        voiceControls.className = "voice-controls";

        const startButton = document.createElement("button");

        startButton.type = "button";
        startButton.textContent = "🎤 Start Recording";
        startButton.className = "voice-button start-voice";

        const stopButton = document.createElement("button");

        stopButton.type = "button";
        stopButton.textContent = "⏹ Stop Recording";
        stopButton.className = "voice-button stop-voice";
        stopButton.disabled = true;

        const voiceStatus = document.createElement("p");

        voiceStatus.className = "voice-status";
        voiceStatus.setAttribute("aria-live", "polite");

        if (!recognition) {
            voiceStatus.textContent =
                "Voice input is not supported. Please type your answer.";

            startButton.disabled = true;
        }

        startButton.addEventListener("click", function () {
            startRecording(answer, voiceStatus);
        });

        stopButton.addEventListener("click", function () {
            stopRecording();
        });

        voiceControls.appendChild(startButton);
        voiceControls.appendChild(stopButton);

        card.appendChild(heading);
        card.appendChild(questionText);
        card.appendChild(answer);
        card.appendChild(voiceControls);
        card.appendChild(voiceStatus);

        questionsContainer.appendChild(card);
    });
}

// =====================================
// START VOICE RECORDING
// =====================================

function startRecording(textarea, statusElement) {
    if (!recognition) {
        statusElement.textContent =
            "Voice recognition is unavailable. Please type your answer.";

        return;
    }

    if (isRecording) {
        recognition.stop();
    }

    activeTextarea = textarea;
    activeStatus = statusElement;

    try {
        recognition.start();

        isRecording = true;

        activeStatus.textContent =
            "Recording... Speak your answer.";

        updateRecordingButtons();

    } catch (error) {
        console.error("Recording error:", error);

        activeStatus.textContent =
            "Could not start recording. Please try again.";
    }
}

// =====================================
// STOP VOICE RECORDING
// =====================================

function stopRecording() {
    if (recognition && isRecording) {
        recognition.stop();
    }
}

// =====================================
// UPDATE RECORDING BUTTONS
// =====================================

function updateRecordingButtons() {
    const cards =
        questionsContainer.querySelectorAll(".question-card");

    cards.forEach(card => {
        const startButton = card.querySelector(".start-voice");
        const stopButton = card.querySelector(".stop-voice");
        const textarea = card.querySelector("textarea");

        const isActive =
            isRecording && textarea === activeTextarea;

        startButton.disabled = isActive || !recognition;
        stopButton.disabled = !isActive;
    });
}

// =====================================
// STOP RECORDING WHEN PAGE CLOSES
// =====================================

window.addEventListener("beforeunload", function () {
    if (recognition && isRecording) {
        recognition.stop();
    }
});

// =====================================
// SUBMIT TECHNICAL ANSWERS
// =====================================

submitButton.addEventListener("click", async function () {

    if (isSubmitting) return;

    if (recognition && isRecording) {
        recognition.stop();
    }

    if (questions.length !== 5) {
        statusMessage.textContent =
            "Five questions have not loaded. Please refresh the page.";

        return;
    }

    const answerBoxes =
        questionsContainer.querySelectorAll("textarea");

    if (answerBoxes.length !== 5) {
        statusMessage.textContent =
            "All five questions must be displayed before submission.";

        return;
    }

    const answers = Array.from(answerBoxes).map((box, index) => ({
        question_id: Number(box.dataset.questionId),
        question: questions[index].question_text,
        answer: box.value.trim()
    }));

    if (answers.some(item =>
        !Number.isInteger(item.question_id) ||
        !item.answer ||
        item.answer.length < 5
    )) {
        statusMessage.textContent =
            "Please answer all five questions before submitting.";

        return;
    }

    isSubmitting = true;

    submitButton.disabled = true;

    statusMessage.textContent =
        "Generating AI feedback. Please wait...";

    try {
        const response = await fetch(
            "/api/technical-feedback-batch",
            {
                method: "POST",

                credentials: "same-origin",

                cache: "no-store",

                headers: {
                    "Content-Type": "application/json",
                    "Accept": "application/json"
                },

                body: JSON.stringify({
                    subject: subject,
                    answers: answers
                })
            }
        );

        const data = await readApiResponse(response);

        if (!Array.isArray(data.feedback) ||
            data.feedback.length !== 5) {
            throw new Error(
                "The server did not return feedback for all five answers."
            );
        }

        sessionStorage.setItem(
            "technicalResults",
            JSON.stringify({
                subject: subject,
                answers: answers,
                feedback: data.feedback
            })
        );

        window.location.href =
            "/User/technical_result.html";

    } catch (error) {
        console.error("Technical submission error:", error);

        statusMessage.textContent = error.message;

        isSubmitting = false;

        submitButton.disabled = false;
    }
});
