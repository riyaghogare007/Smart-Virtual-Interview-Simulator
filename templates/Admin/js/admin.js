
document.addEventListener("DOMContentLoaded", function () {

    const API_URL = "/api/admin/dashboard";
    const LOGIN_URL = "/Admin/admin_login.html";

    // =====================================
    // UPDATE STATISTICS
    // =====================================

    function setText(id, value) {

        const element = document.getElementById(id);

        if (element) {
            element.textContent =
                value !== null && value !== undefined
                    ? value
                    : "--";
        }
    }


    function updateStatistics(stats) {

        setText("totalCandidates", stats.total_candidates);

        setText("totalQuestions", stats.total_questions);

        setText("totalAttempts", stats.total_attempts);

        setText(
            "completedInterviews",
            stats.completed_interviews
        );
    }


    // =====================================
    // RECENT CANDIDATES
    // =====================================

    function updateCandidates(candidates) {

        const tbody =
            document.getElementById("recentCandidates");

        if (!tbody) return;

        tbody.replaceChildren();

        if (!Array.isArray(candidates) || candidates.length === 0) {

            const row = document.createElement("tr");
            const cell = document.createElement("td");

            cell.colSpan = 3;
            cell.className = "empty-message";
            cell.textContent = "No candidates registered yet.";

            row.appendChild(cell);
            tbody.appendChild(row);

            return;
        }

        candidates.forEach(function (candidate) {

            const row = document.createElement("tr");

            const nameCell = document.createElement("td");
            nameCell.textContent =
                candidate.full_name || "N/A";

            const emailCell = document.createElement("td");
            emailCell.textContent =
                candidate.email || "N/A";

            const statusCell = document.createElement("td");
            statusCell.textContent =
                candidate.status || "Registered";

            row.append(
                nameCell,
                emailCell,
                statusCell
            );

            tbody.appendChild(row);

        });
    }


    // =====================================
    // RECENT ACTIVITIES
    // =====================================

    function updateActivities(activities) {

        const container =
            document.getElementById("recentActivities");

        if (!container) return;

        container.replaceChildren();

        if (!Array.isArray(activities) || activities.length === 0) {

            const message = document.createElement("div");

            message.className = "activity-item";
            message.textContent =
                "No recent activity available.";

            container.appendChild(message);

            return;
        }

        activities.forEach(function (activity) {

            const item = document.createElement("div");
            item.className = "activity-item";

            const heading = document.createElement("strong");

            heading.textContent =
                activity.activity_type || "Interview Activity";

            const description = document.createElement("div");

            description.textContent =
                (activity.candidate_name || "Candidate") +
                " - " +
                (activity.status || "Activity recorded");

            const time = document.createElement("div");

            time.textContent =
                activity.activity_time || "";

            item.append(
                heading,
                description,
                time
            );

            container.appendChild(item);

        });
    }


    // =====================================
    // LOAD DASHBOARD DATA
    // =====================================

    async function loadDashboard() {

        try {

            const response = await fetch(API_URL, {

                method: "GET",

                credentials: "same-origin",

                headers: {
                    "Accept": "application/json"
                }

            });


            if (response.status === 401) {

                window.location.replace(LOGIN_URL);

                return;
            }


            if (!response.ok) {

                throw new Error(
                    "Unable to load dashboard data."
                );
            }


            const result = await response.json();


            if (result.success === false) {

                throw new Error(
                    result.message || "Dashboard request failed."
                );
            }


            // Backend returns statistics inside data.stats
            const data = result.data || result;

            const stats = data.stats || {};

            // Update dashboard sections
            updateStatistics(stats);

            updateCandidates(data.recent_candidates);

            updateActivities(data.recent_activities);


        } catch (error) {

            console.error(
                "Admin Dashboard Error:",
                error
            );

            setText("totalCandidates", "Error");
            setText("totalQuestions", "Error");
            setText("totalAttempts", "Error");
            setText("completedInterviews", "Error");


            const tbody =
                document.getElementById("recentCandidates");

            if (tbody) {

                tbody.replaceChildren();

                const row = document.createElement("tr");
                const cell = document.createElement("td");

                cell.colSpan = 3;
                cell.className = "empty-message";

                cell.textContent =
                    "Unable to load candidate data.";

                row.appendChild(cell);
                tbody.appendChild(row);
            }


            const activities =
                document.getElementById("recentActivities");

            if (activities) {

                activities.replaceChildren();

                const message = document.createElement("div");

                message.className = "activity-item";

                message.textContent =
                    "Unable to load recent activity.";

                activities.appendChild(message);
            }

        }

    }


    // =====================================
    // ADMIN LOGOUT
    // =====================================

    document.querySelectorAll(".admin-logout").forEach(function (link) {

        link.addEventListener("click", async function (event) {

            event.preventDefault();

            try {

                const response = await fetch("/api/admin/logout", {

                    method: "POST",

                    credentials: "same-origin"

                });

                if (!response.ok) {
                    console.error("Admin logout request failed.");
                }

            } catch (error) {

                console.error(
                    "Admin logout error:",
                    error
                );

            }

            window.location.replace(LOGIN_URL);

        });

    });


    // =====================================
    // INITIALIZE DASHBOARD
    // =====================================

    loadDashboard();

});
