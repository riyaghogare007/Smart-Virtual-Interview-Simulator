
const questions = [
    "Tell me about yourself.",
    "What are your strengths?",
    "What is one weakness you are working to improve?",
    "Why should we select you?",
    "Where do you see yourself in five years?"
];

let currentQuestion = 0;
let answers = [];

const questionText = document.getElementById("questionText");
const questionNumber = document.getElementById("questionNumber");
const answerInput = document.getElementById("answerInput");

const startButton = document.getElementById("startRecording");
const stopButton = document.getElementById("stopRecording");
const nextButton = document.getElementById("nextButton");
const recordingStatus = document.getElementById("recordingStatus");

const SpeechRecognition =
    window.SpeechRecognition || window.webkitSpeechRecognition;

let recognition = null;
let isRecording = false;
let finalTranscript = "";

function showQuestion() {
    questionText.textContent = questions[currentQuestion];

    questionNumber.textContent =
        `Question ${currentQuestion + 1} of ${questions.length}`;

    answerInput.value = answers[currentQuestion] || "";

    nextButton.textContent =
        currentQuestion === questions.length - 1
            ? "Finish Interview"
            : "Next Question";
}

if (SpeechRecognition) {
    recognition = new SpeechRecognition();

    recognition.lang = "en-IN";
    recognition.continuous = true;
    recognition.interimResults = true;

    recognition.onstart = function () {
        isRecording = true;
        startButton.disabled = true;
        stopButton.disabled = false;
        recordingStatus.textContent = "Listening... Speak now.";
    };

    recognition.onresult = function (event) {
        let interimTranscript = "";

        for (let i = event.resultIndex; i < event.results.length; i++) {
            const transcript = event.results[i][0].transcript;

            if (event.results[i].isFinal) {
                finalTranscript += transcript + " ";
            } else {
                interimTranscript += transcript;
            }
        }

        answerInput.value =
            finalTranscript + interimTranscript;
    };

    recognition.onerror = function (event) {
        recordingStatus.textContent =
            "Voice recognition error: " + event.error;
    };

    recognition.onend = function () {
        isRecording = false;
        startButton.disabled = false;
        stopButton.disabled = true;

        recordingStatus.textContent =
            "Recording stopped. You can edit your answer.";
    };

} else {
    startButton.disabled = true;

    recordingStatus.textContent =
        "Speech recognition is not supported in this browser.";
}

startButton.addEventListener("click", function () {
    if (!recognition) return;

    finalTranscript = answerInput.value.trim();

    if (finalTranscript) {
        finalTranscript += " ";
    }

    try {
        recognition.start();
    } catch (error) {
        recordingStatus.textContent =
            "Please wait before starting recording again.";
    }
});

stopButton.addEventListener("click", function () {
    if (recognition && isRecording) {
        recognition.stop();
    }
});

nextButton.addEventListener("click", function () {
    if (isRecording) {
        recognition.stop();
    }

    const answer = answerInput.value.trim();

    if (answer.length < 5) {
        alert("Please enter or speak your answer before continuing.");
        return;
    }

    answers[currentQuestion] = answer;

    if (currentQuestion < questions.length - 1) {
        currentQuestion++;
        finalTranscript = "";
        showQuestion();
        recordingStatus.textContent =
            "You can type or speak your answer.";
    } else {
        sessionStorage.setItem(
            "hrAnswers",
            JSON.stringify(answers)
        );

        window.location.href = "/User/result.html";
    }
});

showQuestion();
