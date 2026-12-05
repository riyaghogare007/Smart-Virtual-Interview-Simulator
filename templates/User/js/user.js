
console.log("USER JS LOADED SUCCESSFULLY");

document.addEventListener("DOMContentLoaded", function () {

    // =====================================
    // PASSWORD VISIBILITY TOGGLE
    // =====================================

    document.querySelectorAll(".toggle-password").forEach(function (button) {

        button.addEventListener("click", function () {

            const passwordInput = this.parentElement.querySelector("input");

            if (!passwordInput) return;

            const isHidden = passwordInput.type === "password";

            passwordInput.type = isHidden ? "text" : "password";

            this.textContent = isHidden ? "🙈" : "👁";
        });

    });


    // =====================================
    // CANDIDATE LOGIN
    // =====================================

    const loginForm = document.getElementById("loginForm");

    if (loginForm) {

        loginForm.addEventListener("submit", async function (event) {

            event.preventDefault();

            const email = document.getElementById("email").value.trim();
            const password = document.getElementById("password").value;

            const message = document.getElementById("loginMessage");
            const loginButton = loginForm.querySelector('button[type="submit"]');

            if (!email || !password) {

                message.textContent = "Please enter your email and password.";
                message.style.color = "red";

                return;
            }

            loginButton.disabled = true;
            loginButton.textContent = "Logging in...";

            try {

                const formData = new URLSearchParams();

                formData.append("email", email);
                formData.append("password", password);

                const response = await fetch("/api/login", {

                    method: "POST",

                    headers: {
                        "Content-Type": "application/x-www-form-urlencoded"
                    },

                    credentials: "same-origin",

                    body: formData.toString()

                });

                const result = await response.json();

                if (response.ok && result.success) {

                    message.textContent = "Login successful! Redirecting...";
                    message.style.color = "green";

                    window.location.href = "/User/user_dashboard.html";

                } else {

                    message.textContent = result.message || "Login failed.";
                    message.style.color = "red";

                }

            } catch (error) {

                console.error("Login error:", error);

                message.textContent = "Unable to connect to the server.";
                message.style.color = "red";

            } finally {

                loginButton.disabled = false;
                loginButton.textContent = "Login";

            }

        });

    }


    // =====================================
    // CANDIDATE REGISTRATION
    // =====================================

    const registerForm = document.getElementById("registerForm");

    if (registerForm) {

        registerForm.addEventListener("submit", async function (event) {

            event.preventDefault();

            const fullName = document.getElementById("fullName").value.trim();
            const email = document.getElementById("email").value.trim();
            const phone = document.getElementById("phone").value.trim();
            const password = document.getElementById("password").value;
            const confirmPassword = document.getElementById("confirmPassword").value;

            const message = document.getElementById("registerMessage");
            const registerButton = registerForm.querySelector('button[type="submit"]');

            if (!fullName || !email || !phone || !password || !confirmPassword) {

                message.textContent = "Please fill in all fields.";
                message.style.color = "red";

                return;
            }

            if (password.length < 8) {

                message.textContent = "Password must contain at least 8 characters.";
                message.style.color = "red";

                return;
            }

            if (password !== confirmPassword) {

                message.textContent = "Passwords do not match.";
                message.style.color = "red";

                return;
            }

            registerButton.disabled = true;
            registerButton.textContent = "Registering...";

            try {

                const formData = new URLSearchParams();

                formData.append("fullName", fullName);
                formData.append("email", email);
                formData.append("phone", phone);
                formData.append("password", password);

                const response = await fetch("/api/register", {

                    method: "POST",

                    headers: {
                        "Content-Type": "application/x-www-form-urlencoded"
                    },

                    credentials: "same-origin",

                    body: formData.toString()

                });

                const result = await response.json();

                if (response.ok && result.success) {

                    message.textContent = result.message || "Registration successful!";
                    message.style.color = "green";

                    registerForm.reset();

                } else {

                    message.textContent = result.message || "Registration failed.";
                    message.style.color = "red";

                }

            } catch (error) {

                console.error("Registration error:", error);

                message.textContent = "Unable to connect to the server.";
                message.style.color = "red";

            } finally {

                registerButton.disabled = false;
                registerButton.textContent = "Register";

            }

        });

    }

});
