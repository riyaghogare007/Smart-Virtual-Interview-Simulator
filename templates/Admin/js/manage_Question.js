
document.addEventListener("DOMContentLoaded", () => {

    // ======================================
    // HTML ELEMENTS
    // ======================================

    const tableBody =
        document.getElementById("questionTableBody");

    const searchInput =
        document.getElementById("searchInput");

    const subjectFilter =
        document.getElementById("subjectFilter");

    const message =
        document.getElementById("message");

    const questionModal =
        document.getElementById("questionModal");

    const addQuestionBtn =
        document.getElementById("addQuestionBtn");

    const cancelQuestionBtn =
        document.getElementById("cancelQuestionBtn");

    const questionForm =
        document.getElementById("questionForm");

    const formMessage =
        document.getElementById("formMessage");

    const questionIdInput =
        document.getElementById("questionId");

    const questionModalTitle =
        document.getElementById("questionModalTitle");

    const saveQuestionBtn =
        document.getElementById("saveQuestionBtn");

    // Check that the required HTML elements exist.
    const requiredElements = [
        tableBody,
        searchInput,
        subjectFilter,
        message,
        questionModal,
        addQuestionBtn,
        cancelQuestionBtn,
        questionForm,
        formMessage,
        questionIdInput,
        questionModalTitle,
        saveQuestionBtn
    ];

    if (requiredElements.some(element => !element)) {
        console.error(
            "Manage Questions: One or more required HTML elements are missing."
        );
        return;
    }

    let questions = [];
    let editingQuestionId = null;

    // ======================================
    // SHOW TABLE MESSAGE
    // ======================================

    function showMessage(text) {

        tableBody.replaceChildren();

        const row = document.createElement("tr");
        const cell = document.createElement("td");

        cell.colSpan = 10;
        cell.textContent = text;
        cell.className = "empty-message";

        row.appendChild(cell);
        tableBody.appendChild(row);
    }

    // ======================================
    // FORMAT DATE
    // ======================================

    function formatDate(dateValue) {

        if (!dateValue) {
            return "Not available";
        }

        const date = new Date(
            dateValue.replace(" ", "T")
        );

        if (Number.isNaN(date.getTime())) {
            return dateValue;
        }

        return date.toLocaleString();
    }

    // ======================================
    // CREATE TABLE CELL
    // ======================================

    function createCell(value, className = "") {

        const cell = document.createElement("td");

        cell.textContent = value ?? "";

        if (className) {
            cell.className = className;
        }

        return cell;
    }

    // ======================================
    // POPULATE SUBJECT FILTER
    // ======================================

    function populateSubjects() {

        const previousSubject = subjectFilter.value;

        subjectFilter.replaceChildren();

        const allOption = document.createElement("option");

        allOption.value = "";
        allOption.textContent = "All Subjects";

        subjectFilter.appendChild(allOption);

        const subjects = [
            ...new Set(
                questions
                    .map(question => question.subject)
                    .filter(Boolean)
            )
        ].sort((a, b) => a.localeCompare(b));

        subjects.forEach(subject => {

            const option = document.createElement("option");

            option.value = subject;
            option.textContent = subject;

            subjectFilter.appendChild(option);
        });

        if (subjects.includes(previousSubject)) {
            subjectFilter.value = previousSubject;
        }
    }

    // ======================================
    // RENDER QUESTIONS
    // ======================================

    function renderQuestions(list) {

        tableBody.replaceChildren();

        if (list.length === 0) {
            showMessage("No questions found.");
            return;
        }

        list.forEach(question => {

            const row = document.createElement("tr");

            // QUESTION ID

            row.appendChild(
                createCell(question.question_id)
            );

            // SUBJECT

            const subjectCell =
                document.createElement("td");

            const subjectBadge =
                document.createElement("span");

            subjectBadge.className = "subject-badge";
            subjectBadge.textContent = question.subject;

            subjectCell.appendChild(subjectBadge);
            row.appendChild(subjectCell);

            // QUESTION TEXT

            row.appendChild(
                createCell(
                    question.question_text,
                    "question-cell"
                )
            );

            // OPTIONS

            row.appendChild(createCell(question.option_a));
            row.appendChild(createCell(question.option_b));
            row.appendChild(createCell(question.option_c));
            row.appendChild(createCell(question.option_d));

            // CORRECT ANSWER

            const answerCell =
                document.createElement("td");

            const answerBadge =
                document.createElement("span");

            answerBadge.className = "correct-answer";
            answerBadge.textContent = question.correct_option;

            answerCell.appendChild(answerBadge);
            row.appendChild(answerCell);

            // CREATED DATE

            row.appendChild(
                createCell(
                    formatDate(question.created_at)
                )
            );

            // ==================================
            // ACTION CELL
            // ==================================

            const actionCell =
                document.createElement("td");

            // EDIT BUTTON

            const editButton =
                document.createElement("button");

            editButton.type = "button";
            editButton.className = "edit-btn";
            editButton.textContent = "Edit";

            editButton.addEventListener("click", () => {

                openEditQuestion(question);

            });

         // EDIT BUTTON
actionCell.appendChild(editButton);

// DELETE BUTTON
const deleteButton =
    document.createElement("button");

deleteButton.type = "button";
deleteButton.className = "delete-btn";
deleteButton.textContent = "Delete";

deleteButton.addEventListener("click", () => {
    deleteQuestion(question);
});

actionCell.appendChild(deleteButton);

row.appendChild(actionCell);
            tableBody.appendChild(row);
        });
    }

    // ======================================
    // SEARCH AND FILTER QUESTIONS
    // ======================================

    function applyFilters() {

        const searchText =
            searchInput.value.trim().toLowerCase();

        const selectedSubject =
            subjectFilter.value;

        const filteredQuestions =
            questions.filter(question => {

                const questionText =
                    (question.question_text || "").toLowerCase();

                const subject =
                    (question.subject || "").toLowerCase();

                const matchesSearch =
                    questionText.includes(searchText) ||
                    subject.includes(searchText);

                const matchesSubject =
                    !selectedSubject ||
                    question.subject === selectedSubject;

                return matchesSearch && matchesSubject;
            });

        renderQuestions(filteredQuestions);

        message.textContent =
            `Showing ${filteredQuestions.length} of ${questions.length} questions.`;
    }

    // ======================================
    // LOAD QUESTIONS
    // ======================================

    async function loadQuestions() {

        showMessage("Loading questions...");
        message.textContent = "";

        try {

            const response = await fetch(
                "/api/admin/mcq-questions",
                {
                    method: "GET",
                    credentials: "same-origin",
                    headers: {
                        "Accept": "application/json"
                    }
                }
            );

            if (response.status === 401) {

                window.location.href =
                    "/Admin/admin_login.html";

                return;
            }

            const responseText = await response.text();

            let data;

            try {
                data = JSON.parse(responseText);
            }
            catch {
                throw new Error(
                    "The server returned an invalid response."
                );
            }

            if (!response.ok || data.success === false) {

                throw new Error(
                    data.message ||
                    "Unable to load questions."
                );
            }

            questions = Array.isArray(data.questions)
                ? data.questions
                : [];

            populateSubjects();
            applyFilters();

        }
        catch (error) {

            console.error(
                "Question loading error:",
                error
            );

            showMessage(
                error.message ||
                "Unable to load questions."
            );
        }
    }

    // ======================================
    // OPEN ADD QUESTION MODAL
    // ======================================

    function openAddQuestionModal() {

        editingQuestionId = null;

        questionForm.reset();

        questionIdInput.value = "";

        questionModalTitle.textContent =
            "Add New MCQ Question";

        saveQuestionBtn.textContent =
            "Save Question";

        formMessage.textContent = "";
        formMessage.style.color = "";

        questionModal.style.display = "flex";
    }

    // ======================================
    // OPEN EDIT QUESTION MODAL
    // ======================================

    function openEditQuestion(question) {

        editingQuestionId = question.question_id;

        questionForm.reset();

        questionIdInput.value =
            question.question_id;

        questionForm.elements.namedItem("subject").value =
            question.subject;

        questionForm.elements.namedItem("question_text").value =
            question.question_text;

        questionForm.elements.namedItem("option_a").value =
            question.option_a;

        questionForm.elements.namedItem("option_b").value =
            question.option_b;

        questionForm.elements.namedItem("option_c").value =
            question.option_c;

        questionForm.elements.namedItem("option_d").value =
            question.option_d;

        questionForm.elements.namedItem("correct_option").value =
            question.correct_option;

        questionModalTitle.textContent =
            "Edit MCQ Question";

        saveQuestionBtn.textContent =
            "Update Question";

        formMessage.textContent = "";
        formMessage.style.color = "";

        questionModal.style.display = "flex";
    }

    // ======================================
    // CLOSE QUESTION MODAL
    // ======================================

    function closeQuestionModal() {

        questionModal.style.display = "none";

        questionForm.reset();

        editingQuestionId = null;

        formMessage.textContent = "";
        formMessage.style.color = "";
    }

    // ======================================
    // SAVE OR UPDATE QUESTION
    // ======================================

    async function saveQuestion(event) {

        event.preventDefault();

        formMessage.textContent = "";

        const isEditing =
            editingQuestionId !== null;

        const formData =
            new FormData(questionForm);

        const questionData =
            new URLSearchParams();

        const fields = [
            "subject",
            "question_text",
            "option_a",
            "option_b",
            "option_c",
            "option_d",
            "correct_option"
        ];

        // Validate all fields

        for (const field of fields) {

            const value =
                (formData.get(field) || "")
                    .toString()
                    .trim();

            if (!value) {

                formMessage.textContent =
                    "Please fill in all fields.";

                formMessage.style.color = "#c62828";

                return;
            }

            questionData.append(field, value);
        }

        // Choose API endpoint

        let endpoint =
            "/api/admin/mcq-questions";

        if (isEditing) {

            endpoint =
                "/api/admin/mcq-questions/update";

            questionData.append(
                "question_id",
                editingQuestionId
            );
        }

        // Disable button during request

        saveQuestionBtn.disabled = true;

        saveQuestionBtn.textContent =
            isEditing ? "Updating..." : "Saving...";

        try {

            const response = await fetch(
                endpoint,
                {
                    method: "POST",
                    credentials: "same-origin",

                    headers: {
                        "Content-Type":
                            "application/x-www-form-urlencoded",

                        "Accept": "application/json"
                    },

                    body: questionData.toString()
                }
            );

            if (response.status === 401) {

                window.location.href =
                    "/Admin/admin_login.html";

                return;
            }

            const responseText =
                await response.text();

            let data;

            try {
                data = JSON.parse(responseText);
            }
            catch {
                throw new Error(
                    "Invalid server response."
                );
            }

            if (!response.ok || !data.success) {

                throw new Error(
                    data.message ||
                    "Unable to save question."
                );
            }

            alert(
                data.message ||
                (
                    isEditing
                        ? "Question updated successfully."
                        : "Question added successfully."
                )
            );

            closeQuestionModal();

            // Clear filters only when adding a new question.

            if (!isEditing) {

                searchInput.value = "";
                subjectFilter.value = "";
            }

            // Reload questions from database.

            await loadQuestions();

        }
        catch (error) {

            console.error(
                "Save question error:",
                error
            );

            formMessage.textContent =
                error.message ||
                "Unable to save question.";

            formMessage.style.color = "#c62828";
        }
        finally {

            saveQuestionBtn.disabled = false;

            saveQuestionBtn.textContent =
                isEditing
                    ? "Update Question"
                    : "Save Question";
        }
    }
    

    // ======================================
    // EVENT LISTENERS
    // ======================================

    searchInput.addEventListener(
        "input",
        applyFilters
    );

    subjectFilter.addEventListener(
        "change",
        applyFilters
    );

    // ADD QUESTION BUTTON

    addQuestionBtn.addEventListener(
        "click",
        openAddQuestionModal
    );

    // CANCEL BUTTON

    cancelQuestionBtn.addEventListener(
        "click",
        closeQuestionModal
    );

    // FORM SUBMISSION

    questionForm.addEventListener(
        "submit",
        saveQuestion
    );

    // CLOSE WHEN CLICKING OUTSIDE MODAL

    questionModal.addEventListener(
        "click",
        event => {

            if (event.target === questionModal) {
                closeQuestionModal();
            }
        }
    );

    // CLOSE WITH ESCAPE KEY

    document.addEventListener(
        "keydown",
        event => {

            if (
                event.key === "Escape" &&
                questionModal.style.display === "flex"
            ) {
                closeQuestionModal();
            }
        }
    );

    // ======================================
    // INITIAL LOAD
    // ======================================

    loadQuestions();

});
