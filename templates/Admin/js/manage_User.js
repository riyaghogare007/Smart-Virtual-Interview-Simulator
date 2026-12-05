
document.addEventListener("DOMContentLoaded", () => {

    // ======================================
    // HTML ELEMENTS
    // ======================================

    const tableBody =
        document.getElementById("candidateTableBody");

    const searchInput =
        document.getElementById("searchInput");

    const modal =
        document.getElementById("candidateModal");

    const closeModal =
        document.getElementById("closeModal");

    const detailId =
        document.getElementById("detailId");

    const detailName =
        document.getElementById("detailName");

    const detailEmail =
        document.getElementById("detailEmail");

    const detailPhone =
        document.getElementById("detailPhone");

    const detailDate =
        document.getElementById("detailDate");

    const detailStatus =
        document.getElementById("detailStatus");

    const detailMcqAttempts =
        document.getElementById("detailMcqAttempts");

    const detailTechnicalAttempts =
        document.getElementById("detailTechnicalAttempts");

    const detailCodingAttempts =
        document.getElementById("detailCodingAttempts");

    // Validate required HTML elements

    if (!tableBody || !searchInput || !modal || !closeModal) {

        console.error(
            "Manage Candidates: Required HTML elements are missing."
        );

        return;
    }

    let candidates = [];
    let performanceRequestId = 0;

    // ======================================
    // SAFE TEXT UPDATE
    // ======================================

    function setText(element, value) {

        if (element) {
            element.textContent = value ?? "";
        }
    }

    // ======================================
    // SHOW TABLE MESSAGE
    // ======================================

    function showMessage(message) {

        tableBody.replaceChildren();

        const row = document.createElement("tr");
        const cell = document.createElement("td");

        cell.colSpan = 7;
        cell.textContent = message;
        cell.style.textAlign = "center";
        cell.style.padding = "20px";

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

        const date = new Date(dateValue);

        if (Number.isNaN(date.getTime())) {
            return dateValue;
        }

        return date.toLocaleString();
    }

    // ======================================
    // CREATE TABLE CELL
    // ======================================

    function createCell(value) {

        const cell = document.createElement("td");

        cell.textContent = value ?? "";

        return cell;
    }

    // ======================================
    // LOAD CANDIDATE PERFORMANCE
    // ======================================

    async function loadCandidatePerformance(candidate) {

        const currentRequestId = ++performanceRequestId;

        setText(detailMcqAttempts, "Loading...");
        setText(detailTechnicalAttempts, "Loading...");
        setText(detailCodingAttempts, "Not available yet");

        try {

            const response = await fetch(
                `/api/admin/candidates/performance?candidate_id=${encodeURIComponent(candidate.candidate_id)}`,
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
                    "Invalid performance API response."
                );
            }

            if (!response.ok || data.success === false) {

                throw new Error(
                    data.message ||
                    "Unable to load candidate performance."
                );
            }

            // Ignore outdated responses

            if (currentRequestId !== performanceRequestId) {
                return;
            }

            setText(
                detailMcqAttempts,
                data.mcq_attempts ?? 0
            );

            setText(
                detailTechnicalAttempts,
                data.technical_interview_attempts ?? 0
            );

            setText(
                detailCodingAttempts,
                "Not available yet"
            );

        }
        catch (error) {

            console.error(
                "Candidate performance error:",
                error
            );

            if (currentRequestId !== performanceRequestId) {
                return;
            }

            setText(detailMcqAttempts, "Unable to load");
            setText(detailTechnicalAttempts, "Unable to load");
            setText(detailCodingAttempts, "Not available yet");
        }
    }

    // ======================================
    // SHOW CANDIDATE DETAILS
    // ======================================

    function showCandidateDetails(candidate) {

        setText(detailId, candidate.candidate_id);
        setText(detailName, candidate.full_name);
        setText(detailEmail, candidate.email);

        setText(
            detailPhone,
            candidate.phone || "Not available"
        );

        setText(
            detailDate,
            formatDate(candidate.created_at)
        );

        setText(
            detailStatus,
            candidate.status || "Unknown"
        );

        modal.style.display = "flex";

        loadCandidatePerformance(candidate);
    }

    // ======================================
    // UPDATE CANDIDATE STATUS
    // ======================================

    async function updateCandidateStatus(candidate) {

        const newStatus =
            candidate.status === "Active"
                ? "Inactive"
                : "Active";

        const action =
            newStatus === "Inactive"
                ? "deactivate"
                : "activate";

        const confirmed = confirm(
            `Are you sure you want to ${action} ${candidate.full_name}?`
        );

        if (!confirmed) {
            return;
        }

        try {

            const response = await fetch(
                "/api/admin/candidates/status",
                {
                    method: "POST",
                    credentials: "same-origin",

                    headers: {
                        "Content-Type":
                            "application/x-www-form-urlencoded",

                        "Accept": "application/json"
                    },

                    body: new URLSearchParams({
                        candidate_id: candidate.candidate_id,
                        status: newStatus
                    }).toString()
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
                throw new Error("Invalid server response.");
            }

            if (!response.ok || !data.success) {

                throw new Error(
                    data.message ||
                    "Unable to update candidate status."
                );
            }

            alert(
                data.message ||
                "Candidate status updated successfully."
            );

            candidate.status = newStatus;

            applySearch();

            // Update status in an already-open profile

            setText(detailStatus, newStatus);

        }
        catch (error) {

            console.error(
                "Candidate status update error:",
                error
            );

            alert(
                error.message ||
                "Unable to update candidate status."
            );
        }
    }

    // ======================================
    // RENDER CANDIDATES
    // ======================================

    function renderCandidates(list) {

        tableBody.replaceChildren();

        if (list.length === 0) {
            showMessage("No candidates found.");
            return;
        }

        list.forEach(candidate => {

            const row = document.createElement("tr");

            // ID

            row.appendChild(
                createCell(candidate.candidate_id)
            );

            // NAME

            row.appendChild(
                createCell(candidate.full_name)
            );

            // EMAIL

            row.appendChild(
                createCell(candidate.email)
            );

            // PHONE

            row.appendChild(
                createCell(
                    candidate.phone || "Not available"
                )
            );

            // REGISTRATION DATE

            row.appendChild(
                createCell(
                    formatDate(candidate.created_at)
                )
            );

            // STATUS

            const statusCell =
                document.createElement("td");

            const statusBadge =
                document.createElement("span");

            statusBadge.textContent =
                candidate.status || "Unknown";

            statusBadge.style.padding = "6px 12px";
            statusBadge.style.borderRadius = "20px";
            statusBadge.style.fontSize = "12px";
            statusBadge.style.fontWeight = "600";

            if (candidate.status === "Active") {

                statusBadge.style.background = "#dcfce7";
                statusBadge.style.color = "#166534";

            } else {

                statusBadge.style.background = "#fee2e2";
                statusBadge.style.color = "#991b1b";
            }

            statusCell.appendChild(statusBadge);
            row.appendChild(statusCell);

            // ACTIONS

            const actionCell =
                document.createElement("td");

            // VIEW DETAILS

            const viewButton =
                document.createElement("button");

            viewButton.type = "button";
            viewButton.textContent = "View Details";
            viewButton.className = "view-btn";

            viewButton.addEventListener("click", () => {

                showCandidateDetails(candidate);

            });

            // ACTIVATE / DEACTIVATE

            const statusButton =
                document.createElement("button");

            statusButton.type = "button";

            statusButton.textContent =
                candidate.status === "Active"
                    ? "Deactivate"
                    : "Activate";

            statusButton.style.marginLeft = "8px";
            statusButton.style.padding = "8px 12px";
            statusButton.style.border = "none";
            statusButton.style.borderRadius = "6px";
            statusButton.style.cursor = "pointer";
            statusButton.style.color = "#ffffff";

            statusButton.style.background =
                candidate.status === "Active"
                    ? "#dc2626"
                    : "#16a34a";

            statusButton.addEventListener("click", () => {

                updateCandidateStatus(candidate);

            });

           // BUTTON CONTAINER
const actionsWrapper = document.createElement("div");
actionsWrapper.className = "action-buttons";

// ADD BUTTONS
actionsWrapper.appendChild(viewButton);
actionsWrapper.appendChild(statusButton);

actionCell.className = "action-cell";
actionCell.appendChild(actionsWrapper);

row.appendChild(actionCell);

            tableBody.appendChild(row);
        });
    }

    // ======================================
    // SEARCH CANDIDATES
    // ======================================

    function applySearch() {

        const searchText =
            searchInput.value.trim().toLowerCase();

        const filteredCandidates =
            candidates.filter(candidate => {

                const name =
                    (candidate.full_name || "").toLowerCase();

                const email =
                    (candidate.email || "").toLowerCase();

                return name.includes(searchText) ||
                       email.includes(searchText);
            });

        renderCandidates(filteredCandidates);
    }

    // ======================================
    // LOAD CANDIDATES
    // ======================================

    async function loadCandidates() {

        showMessage("Loading candidates...");

        try {

            const response = await fetch(
                "/api/admin/candidates",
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
                    "Unable to load candidates."
                );
            }

            candidates = Array.isArray(data.candidates)
                ? data.candidates
                : [];

            applySearch();

        }
        catch (error) {

            console.error(
                "Candidate loading error:",
                error
            );

            showMessage(
                error.message ||
                "Unable to load candidates."
            );
        }
    }

    // ======================================
    // EVENT LISTENERS
    // ======================================

    searchInput.addEventListener(
        "input",
        applySearch
    );

    closeModal.addEventListener("click", () => {

        performanceRequestId++;
        modal.style.display = "none";

    });

    modal.addEventListener("click", event => {

        if (event.target === modal) {

            performanceRequestId++;
            modal.style.display = "none";

        }
    });

    document.addEventListener("keydown", event => {

        if (event.key === "Escape") {

            performanceRequestId++;
            modal.style.display = "none";

        }
    });

    // ======================================
    // INITIAL LOAD
    // ======================================

    loadCandidates();

});
