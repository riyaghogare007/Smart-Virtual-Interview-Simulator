
const subjectName = document.getElementById("subjectName");
const resultsContainer = document.getElementById("resultsContainer");
const scoreContainer = document.getElementById("scoreContainer");
const resultStatus = document.getElementById("resultStatus");

const savedResults = sessionStorage.getItem("mcqResults");

// =====================================
// LOAD SAVED MCQ RESULTS
// =====================================

if (!savedResults) {
    subjectName.textContent = "No results available";
    resultStatus.textContent =
        "Please complete an MCQ assessment first.";

} else {
    try {
        const results = JSON.parse(savedResults);

        if (
            !results.subject ||
            !Array.isArray(results.answers) ||
            !results.result
        ) {
            throw new Error("Incomplete MCQ results.");
        }

        if (
            !Array.isArray(results.result.answer_review) ||
            results.result.answer_review.length !== 10
        ) {
            throw new Error(
                "Question-wise answer review is unavailable. Please complete the MCQ test again."
            );
        }

        subjectName.textContent = "Subject: " + results.subject;

        displayResults(results);

    } catch (error) {
        console.error("Result loading error:", error);
        resultStatus.textContent = error.message;
    }
}

// =====================================
// DISPLAY MCQ RESULT SUMMARY
// =====================================

function displayResults(results) {

    const result = results.result;

    const correct = Number(result.correct_answers);
    const wrong = Number(result.wrong_answers);
    const total = Number(result.total_questions);

    const percentage = Number(
        result.percentage ??
        (correct / total) * 100
    );

    if (
        !Number.isFinite(correct) ||
        !Number.isFinite(wrong) ||
        !Number.isFinite(total) ||
        !Number.isFinite(percentage) ||
        total !== 10 ||
        correct + wrong !== total
    ) {
        throw new Error("Invalid score information received.");
    }

    resultStatus.textContent =
        "Your MCQ assessment is completed!";

    // Main score card
    const scoreCard = document.createElement("div");
    scoreCard.className = "score-card";

    const scoreHeading = document.createElement("h2");
    scoreHeading.textContent = "Your Final Score";

    const scoreValue = document.createElement("div");
    scoreValue.className = "score";
    scoreValue.textContent = percentage.toFixed(2) + "%";

    const attemptText = document.createElement("p");
    attemptText.textContent =
        "Attempt ID: " + results.attempt_id;

    const details = document.createElement("div");
    details.className = "score-details";

    const scoreItems = [
        {
            label: "Total Questions",
            value: total
        },
        {
            label: "Correct Answers",
            value: correct
        },
        {
            label: "Wrong Answers",
            value: wrong
        }
    ];

    scoreItems.forEach(item => {

        const box = document.createElement("div");
        box.className = "score-item";

        const value = document.createElement("strong");
        value.textContent = item.value;

        const label = document.createElement("span");
        label.textContent = item.label;

        box.appendChild(value);
        box.appendChild(label);

        details.appendChild(box);
    });

    scoreCard.appendChild(scoreHeading);
    scoreCard.appendChild(scoreValue);
    scoreCard.appendChild(attemptText);
    scoreCard.appendChild(details);

    scoreContainer.innerHTML = "";
    scoreContainer.appendChild(scoreCard);

    // Display question-wise answer review
    displayAnswerReview(result.answer_review);
}

// =====================================
// DISPLAY QUESTION-WISE ANSWER REVIEW
// =====================================

function displayAnswerReview(answerReview) {

    resultsContainer.innerHTML = "";

    const heading = document.createElement("h2");
    heading.textContent = "Detailed Answer Review";
    heading.style.marginBottom = "20px";

    resultsContainer.appendChild(heading);

    answerReview.forEach((item, index) => {

        const card = document.createElement("div");
        card.className = "result-card";

        // Question number
        const questionHeading = document.createElement("h3");
        questionHeading.textContent =
            "Question " + (index + 1);

        // Question text
        const questionText = document.createElement("p");
        questionText.className = "question-text";
        questionText.textContent = item.question_text;

        // Answer status
        const status = document.createElement("p");

        if (item.is_correct) {
            status.textContent = "Correct Answer";
            status.className = "answer-status correct";
        } else {
            status.textContent = "Incorrect Answer";
            status.className = "answer-status incorrect";
        }

        // Selected answer label
        const selectedLabel = document.createElement("p");
        selectedLabel.className = "section-label";
        selectedLabel.textContent = "Your Selected Answer";

        // Selected answer
        const selectedBox = document.createElement("div");
        selectedBox.className = "answer-box";

        selectedBox.textContent =
            item.selected_option + ". " + item.selected_answer;

        if (item.is_correct) {
            selectedBox.classList.add("correct-answer");
        } else {
            selectedBox.classList.add("wrong-answer");
        }

        card.appendChild(questionHeading);
        card.appendChild(questionText);
        card.appendChild(status);
        card.appendChild(selectedLabel);
        card.appendChild(selectedBox);

        // Show correct answer only if selected answer is wrong
        if (!item.is_correct) {

            const correctLabel = document.createElement("p");
            correctLabel.className = "section-label";
            correctLabel.textContent = "Correct Answer";

            const correctBox = document.createElement("div");
            correctBox.className = "answer-box correct-answer";

            correctBox.textContent =
                item.correct_option + ". " + item.correct_answer;

            card.appendChild(correctLabel);
            card.appendChild(correctBox);
        }

        resultsContainer.appendChild(card);
    });
}
