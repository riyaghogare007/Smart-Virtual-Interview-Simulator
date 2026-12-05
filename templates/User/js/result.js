
document.addEventListener("DOMContentLoaded", function () {

    const historyBody = document.getElementById("historyTableBody");

    const historyRows = [];

    // ==========================================
    // COMMON FUNCTIONS
    // ==========================================

    function createCell(text) {
        const cell = document.createElement("td");
        cell.textContent = text ?? "";
        return cell;
    }

    function formatDate(value) {

        if (!value) return "Not available";

        const date = new Date(
            String(value).replace(" ", "T")
        );

        return isNaN(date.getTime())
            ? String(value)
            : date.toLocaleString();
    }

    function addHistoryRow(date, type, subject, details, status) {

        historyRows.push({
            date: date || "",
            type,
            subject,
            details,
            status
        });
    }

    function renderHistory() {

        historyBody.replaceChildren();

        historyRows.sort(function (a, b) {
            return new Date(b.date) - new Date(a.date);
        });

        if (historyRows.length === 0) {

            const row = document.createElement("tr");
            const cell = createCell("No interview history available.");
            cell.colSpan = 5;
            cell.className = "empty-message";

            row.appendChild(cell);
            historyBody.appendChild(row);
            return;
        }

        historyRows.forEach(function (item) {

            const row = document.createElement("tr");

            row.appendChild(
                createCell(
                    item.date ? formatDate(item.date) : "Current session"
                )
            );

            row.appendChild(createCell(item.type));
            row.appendChild(createCell(item.subject));
            row.appendChild(createCell(item.details));

            const statusCell = document.createElement("td");
            const statusBadge = document.createElement("span");

            statusBadge.className =
                item.status === "Completed"
                    ? "status"
                    : "status incomplete";

            statusBadge.textContent = item.status;

            statusCell.appendChild(statusBadge);
            row.appendChild(statusCell);

            historyBody.appendChild(row);
        });
    }

    function updateActivityBars(mcq, technical, hr) {

        const maximum = Math.max(mcq, technical, hr, 1);

        document.getElementById("mcqActivityCount").textContent = mcq;
        document.getElementById("technicalActivityCount").textContent = technical;
        document.getElementById("hrActivityCount").textContent = hr;

        document.getElementById("mcqActivityBar").style.width =
            (mcq / maximum * 100) + "%";

        document.getElementById("technicalActivityBar").style.width =
            (technical / maximum * 100) + "%";

        document.getElementById("hrActivityBar").style.width =
            (hr / maximum * 100) + "%";
    }


    // ==========================================
    // 1. MCQ RESULTS
    // ==========================================

    async function loadMcqResults() {

        const scoreElement = document.getElementById("mcqScore");
        const detailsElement = document.getElementById("mcqDetails");
        const messageElement = document.getElementById("mcqMessage");

        try {

            const response = await fetch("/api/my-mcq-results", {
                method: "GET",
                credentials: "same-origin"
            });

            const data = await response.json();

            if (!response.ok || !data.success) {
                throw new Error(data.message || "Unable to load MCQ results.");
            }

            const attempts = data.attempts || [];

            const completed = attempts.filter(
                attempt => attempt.status === "Completed"
            );

            let average = 0;

            if (completed.length > 0) {

                const totalPercentage = completed.reduce(
                    (sum, attempt) =>
                        sum + Number(attempt.percentage || 0),
                    0
                );

                average = totalPercentage / completed.length;
            }

            scoreElement.textContent =
                completed.length > 0
                    ? average.toFixed(1) + "%"
                    : "--";

            detailsElement.textContent =
                attempts.length + " total attempts | " +
                completed.length + " completed";

            messageElement.textContent =
                completed.length > 0
                    ? "Your average MCQ performance"
                    : "Complete an MCQ test to see your score";

            document.getElementById("overallScore").textContent =
                completed.length > 0
                    ? average.toFixed(0) + "%"
                    : "--";

            const degrees = average * 3.6;

            document.getElementById("overallDonut").style.background =
                `conic-gradient(#1684ef 0deg ${degrees}deg,
                #dce9fa ${degrees}deg 360deg)`;

            attempts.forEach(function (attempt) {

                addHistoryRow(
                    attempt.started_at,
                    "MCQ Test",
                    attempt.subject,
                    attempt.correct_answers + " / " +
                    attempt.total_questions + " (" +
                    Number(attempt.percentage).toFixed(1) + "%)",
                    attempt.status
                );
            });

            return attempts.length;

        } catch (error) {

            console.error("MCQ Results Error:", error);

            scoreElement.textContent = "--";
            detailsElement.textContent = error.message;
            messageElement.textContent = "MCQ results unavailable";

            return 0;
        }
    }


    // ==========================================
    // 2. TECHNICAL INTERVIEW RESULTS
    // ==========================================

    async function loadTechnicalResults() {

        const countElement =
            document.getElementById("technicalCount");

        const detailsElement =
            document.getElementById("technicalDetails");

        try {

            const response = await fetch(
                "/api/my-technical-results",
                {
                    method: "GET",
                    credentials: "same-origin"
                }
            );

            const data = await response.json();

            if (!response.ok || !data.success) {
                throw new Error(
                    data.message || "Unable to load technical results."
                );
            }

            const attempts = data.attempts || [];

            const completed = attempts.filter(
                attempt => attempt.status === "Completed"
            );

            countElement.textContent = attempts.length;

            detailsElement.textContent =
                completed.length + " completed | " +
                (attempts.length - completed.length) + " incomplete";

            attempts.forEach(function (attempt) {

                const answerCount = attempt.total_answers || 0;

                addHistoryRow(
                    attempt.started_at,
                    "Technical Interview",
                    attempt.subject,
                    answerCount + " answers recorded",
                    attempt.status
                );
            });

            return attempts.length;

        } catch (error) {

            console.error("Technical Results Error:", error);

            countElement.textContent = "--";
            detailsElement.textContent = error.message;

            return 0;
        }
    }


    // ==========================================
    // 3. HR INTERVIEW RESULTS
    // ==========================================

    async function loadHrResults() {

        const countElement =
            document.getElementById("hrCount");

        const detailsElement =
            document.getElementById("hrDetails");

        const savedAnswers = sessionStorage.getItem("hrAnswers");

        if (!savedAnswers) {

            countElement.textContent = "0";
            detailsElement.textContent =
                "No HR answers in this session.";

            return 0;
        }

        let answers;

        try {

            answers = JSON.parse(savedAnswers);

            if (!Array.isArray(answers)) {
                throw new Error("Invalid HR answers.");
            }

        } catch (error) {

            countElement.textContent = "0";
            detailsElement.textContent = "Unable to read HR answers.";

            return 0;
        }

        const questions = [
            "Tell me about yourself.",
            "What are your strengths?",
            "What is one weakness you are working to improve?",
            "Why should we select you?",
            "Where do you see yourself in five years?"
        ];

        const submittedAnswers = [];

        questions.forEach(function (question, index) {

            if (
                typeof answers[index] === "string" &&
                answers[index].trim().length > 0
            ) {

                submittedAnswers.push({
                    question: question,
                    answer: answers[index].trim()
                });
            }
        });

        countElement.textContent = submittedAnswers.length;

        detailsElement.textContent =
            submittedAnswers.length + " answers in current session";

        submittedAnswers.forEach(function (item) {

            addHistoryRow(
                "",
                "HR Interview",
                item.question,
                "Answer submitted; feedback pending",
                "Completed"
            );
        });

        if (submittedAnswers.length === 0) {
            return 0;
        }

        // Request Gemini feedback for the current HR session.

        try {

            const response = await fetch("/api/hr-feedback-batch", {
                method: "POST",
                credentials: "same-origin",
                headers: {
                    "Content-Type": "application/json"
                },
                body: JSON.stringify({
                    answers: submittedAnswers
                })
            });

            const data = await response.json();

            if (!response.ok || !data.success) {
                throw new Error(
                    data.message || "HR feedback request failed."
                );
            }

            if (
                !Array.isArray(data.feedback) ||
                data.feedback.length !== submittedAnswers.length
            ) {
                throw new Error("Invalid Gemini feedback received.");
            }

            submittedAnswers.forEach(function (item, index) {

                const historyItem = historyRows.find(
                    row =>
                        row.type === "HR Interview" &&
                        row.subject === item.question
                );

                if (historyItem) {
                    historyItem.details =
                        "Gemini: " + data.feedback[index];
                }
            });

        } catch (error) {

            console.error("HR Feedback Error:", error);

            historyRows.forEach(function (row) {

                if (
                    row.type === "HR Interview" &&
                    row.details === "Answer submitted; feedback pending"
                ) {
                    row.details = "Gemini feedback unavailable";
                }
            });
        }

        return submittedAnswers.length;
    }


    // ==========================================
    // LOAD THE COMPLETE DASHBOARD
    // ==========================================

    async function loadDashboard() {

        const results = await Promise.all([
            loadMcqResults(),
            loadTechnicalResults(),
            loadHrResults()
        ]);

        updateActivityBars(
            results[0],
            results[1],
            results[2]
        );

        renderHistory();

        console.log("My Results Dashboard loaded successfully.");
    }

    loadDashboard();

});
