
const subjectName = document.getElementById("subjectName");
const resultsContainer = document.getElementById("resultsContainer");
const resultStatus = document.getElementById("resultStatus");

const savedResults = sessionStorage.getItem("technicalResults");

if (!savedResults) {
    subjectName.textContent = "No results available";
    resultStatus.textContent =
        "Please complete a technical interview first.";
} else {
    try {
        const results = JSON.parse(savedResults);

        subjectName.textContent = "Subject: " + results.subject;

        if (
            !Array.isArray(results.answers) ||
            !Array.isArray(results.feedback) ||
            results.answers.length !== 5 ||
            results.feedback.length !== 5
        ) {
            throw new Error("Incomplete interview results.");
        }

        displayResults(results);

    } catch (error) {
        resultStatus.textContent = error.message;
    }
}

function displayResults(results) {
    resultsContainer.innerHTML = "";
    resultStatus.textContent = "Your AI feedback is ready!";

    results.answers.forEach((item, index) => {
        const card = document.createElement("div");
        card.className = "result-card";

        const heading = document.createElement("h3");
        heading.textContent = "Question " + (index + 1);

        const questionLabel = document.createElement("p");
        questionLabel.className = "section-label";
        questionLabel.textContent = "Interview Question";

        const question = document.createElement("p");
        question.className = "question-text";
        question.textContent = item.question;

        const answerLabel = document.createElement("p");
        answerLabel.className = "section-label";
        answerLabel.textContent = "Your Answer";

        const answer = document.createElement("div");
        answer.className = "answer-box";
        answer.textContent = item.answer;

        const feedbackLabel = document.createElement("p");
        feedbackLabel.className = "section-label";
        feedbackLabel.textContent = "Gemini AI Feedback";

        const feedback = document.createElement("div");
        feedback.className = "feedback-box";
        feedback.textContent = results.feedback[index];

        card.appendChild(heading);
        card.appendChild(questionLabel);
        card.appendChild(question);
        card.appendChild(answerLabel);
        card.appendChild(answer);
        card.appendChild(feedbackLabel);
        card.appendChild(feedback);

        resultsContainer.appendChild(card);
    });
}
