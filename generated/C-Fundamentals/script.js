"use strict";

(() => {
    const quizData = Object.freeze({
        defaultDifficulty: "EASY",
        shuffleQuestions: false,
        shuffleOptions: false,
        secondsPerQuestion: Object.freeze({ EASY: 30, MEDIUM: 60, HARD: 90 }),
        questions: [
            {
                prompt: "Which symbol is used to end a statement in C++?",
                image: "",
                imageAlt: "",
                options: [":", ";", ".", ","],
                answer: 1
            },
            {
                prompt: "Which header file is commonly used for input and output with cin and cout?",
                image: "",
                imageAlt: "",
                options: ["\u003cstring\u003e", "\u003cmath.h\u003e", "\u003ciostream\u003e", "\u003cfstream\u003e"],
                answer: 2
            },
            {
                prompt: "What is the correct operator for checking equality?",
                image: "",
                imageAlt: "",
                options: ["=", "==", "!=", "==="],
                answer: 1
            },
            {
                prompt: "Which of the following is the correct way to declare an integer variable in C++?",
                image: "",
                imageAlt: "",
                options: ["int number;", "integer number;", "number int;", "declare int number;"],
                answer: 0
            },
            {
                prompt: "Which data type is used to store a single character?",
                image: "",
                imageAlt: "",
                options: ["string", "int", "char", "bool"],
                answer: 2
            },
            {
                prompt: "What is the output of cout \u003c\u003c 5 + 3 * 2;?",
                image: "",
                imageAlt: "",
                options: ["16", "13", "11", "10"],
                answer: 2
            },
            {
                prompt: "Which loop is guaranteed to execute its body at least once?",
                image: "",
                imageAlt: "",
                options: ["for", "while", "Nested loop", "do-while"],
                answer: 3
            },
            {
                prompt: "Which keyword is used to define a class in C++?",
                image: "",
                imageAlt: "",
                options: ["object", "class", "structclass", "define"],
                answer: 1
            },
            {
                prompt: "Which access specifier makes class members accessible only within the class?",
                image: "",
                imageAlt: "",
                options: ["public", "protected", "private", "global"],
                answer: 2
            },
            {
                prompt: "What is the index of the first element in a C++ array?",
                image: "",
                imageAlt: "",
                options: ["0", "1", "-1", "Depends on array size"],
                answer: 0
            },
            {
                prompt: "Which keyword is used to create an object dynamically?",
                image: "",
                imageAlt: "",
                options: ["malloc", "create", "new", "alloc"],
                answer: 2
            },
            {
                prompt: "What does the break statement do inside a loop?",
                image: "",
                imageAlt: "",
                options: ["Skips one iteration", "Exits the loop", "Restarts the loop", "Pauses the program"],
                answer: 1
            },
            {
                prompt: "Which function is the usual entry point of a C++ program?",
                image: "",
                imageAlt: "",
                options: ["start()", "run()", "main()", "execute()"],
                answer: 2
            },
            {
                prompt: "Which concept allows the same function name to have different parameter lists?",
                image: "",
                imageAlt: "",
                options: ["Inheritance", "Encapsulation", "Function overloading", "Abstraction"],
                answer: 2
            },
            {
                prompt: "Which operator is used to access a member through an object?",
                image: "",
                imageAlt: "",
                options: ["-\u003e", ".", "::", "\u0026"],
                answer: 1
            }
        ]
    });

    const elements = {
        welcomeScreen: document.getElementById("welcome-screen"),
        quizScreen: document.getElementById("quiz-screen"),
        resultScreen: document.getElementById("result-screen"),
        welcomeTitle: document.getElementById("welcome-title"),
        startBtn: document.getElementById("start-btn"),
        homeBtn: document.getElementById("home-btn"),
        resultHomeBtn: document.getElementById("result-home-btn"),
        restartBtn: document.getElementById("restart-btn"),
        previousBtn: document.getElementById("previous-btn"),
        nextBtn: document.getElementById("next-btn"),
        submitBtn: document.getElementById("submit-btn"),
        questionContainer: document.getElementById("question-container"),
        questionCounter: document.getElementById("question-counter"),
        progressPercentage: document.getElementById("progress-percentage"),
        progressTrack: document.getElementById("progress-track"),
        progressBar: document.getElementById("progress-bar"),
        timerPanel: document.getElementById("timer-panel"),
        timer: document.getElementById("timer"),
        timerNotice: document.getElementById("timer-notice"),
        metaTotalTime: document.getElementById("meta-total-time"),
        metaQuestionCount: document.getElementById("meta-question-count"),
        resultEyebrow: document.getElementById("result-eyebrow"),
        resultTitle: document.getElementById("result-title"),
        resultMessage: document.getElementById("result-message"),
        scoreRing: document.getElementById("score-ring"),
        scorePercent: document.getElementById("score-percent"),
        score: document.getElementById("score"),
        correctCount: document.getElementById("correct-count"),
        incorrectCount: document.getElementById("incorrect-count"),
        unansweredCount: document.getElementById("unanswered-count"),
        timeTaken: document.getElementById("time-taken"),
        reviewList: document.getElementById("review-list"),
        modal: document.getElementById("confirm-modal"),
        modalTitle: document.getElementById("modal-title"),
        modalBody: document.getElementById("modal-body"),
        modalConfirm: document.getElementById("modal-confirm-btn"),
        modalCancel: document.getElementById("modal-cancel-btn"),
        modalBackdrop: document.querySelector(".modal-backdrop")
    };

    const state = {
        difficulty: quizData.defaultDifficulty,
        shuffleQuestionsEnabled: quizData.shuffleQuestions,
        shuffleOptionsEnabled: quizData.shuffleOptions,
        questions: [],
        answers: [],
        currentIndex: 0,
        timeLimit: 0,
        remainingTime: 0,
        deadline: 0,
        timerId: null,
        startedAt: 0,
        elapsedSeconds: 0,
        finished: false,
        timerWarningLevel: -1,
        confirmAction: null,
        lastFocused: null,
        view: "welcome"
    };

    const DEFAULT_SECONDS = 60;
    const QUESTION_COUNT = quizData.questions.length;

    function secondsForDifficulty(difficulty) {
        const seconds = quizData.secondsPerQuestion[difficulty];
        return Number.isFinite(seconds) ? seconds : DEFAULT_SECONDS;
    }

    function formatClock(totalSeconds) {
        const safe = Math.max(0, Math.ceil(totalSeconds));
        const minutes = Math.floor(safe / 60);
        const seconds = safe % 60;

        return `${String(minutes).padStart(2, "0")}:${String(seconds).padStart(2, "0")}`;
    }

    function formatDuration(totalSeconds) {
        const safe = Math.max(0, Math.round(totalSeconds));
        const minutes = Math.floor(safe / 60);
        const seconds = safe % 60;

        if (minutes === 0) {
            return `${seconds}s`;
        }

        if (seconds === 0) {
            return `${minutes} min`;
        }

        return `${minutes}m ${seconds}s`;
    }

    function pluralize(count, singular, plural) {
        return count === 1 ? singular : plural;
    }

    function shuffleInPlace(items) {
        for (let i = items.length - 1; i > 0; i--) {
            const j = Math.floor(Math.random() * (i + 1));
            [items[i], items[j]] = [items[j], items[i]];
        }

        return items;
    }

    function setScreen(view) {
        state.view = view;

        elements.welcomeScreen.classList.toggle("hidden", view !== "welcome");
        elements.quizScreen.classList.toggle("hidden", view !== "quiz");
        elements.resultScreen.classList.toggle("hidden", view !== "result");

        if (view === "welcome") {
            window.scrollTo({ top: 0, behavior: "smooth" });
            elements.welcomeTitle.focus({ preventScroll: true });
        }
        else if (view === "quiz") {
            window.scrollTo({ top: 0, behavior: "smooth" });
        }
        else if (view === "result") {
            window.scrollTo({ top: 0, behavior: "smooth" });
            elements.resultTitle.focus({ preventScroll: true });
        }
    }

    function updateDifficultySummary() {
        const secondsPerQuestion = secondsForDifficulty(state.difficulty);
        const totalSeconds = QUESTION_COUNT * secondsPerQuestion;

        state.timeLimit = totalSeconds;
        state.remainingTime = totalSeconds;

        elements.metaTotalTime.textContent = formatDuration(totalSeconds);
        elements.metaQuestionCount.textContent = String(QUESTION_COUNT);

        updateTimerDisplay();
    }

    function applyInitialDifficulty() {
        const valid = Boolean(quizData.secondsPerQuestion[state.difficulty]);
        state.difficulty = valid ? state.difficulty : "MEDIUM";

        updateDifficultySummary();
    }

    function updateTimerDisplay() {
        const safe = Math.max(0, Math.ceil(state.remainingTime));
        elements.timer.textContent = formatClock(safe);
        elements.timerPanel.setAttribute(
            "aria-label",
            `Time remaining: ${formatDuration(safe)}`
        );

        const level = safe <= 10 ? 2 : safe <= 30 ? 1 : 0;

        if (level === state.timerWarningLevel) {
            return;
        }

        state.timerWarningLevel = level;

        elements.timerPanel.classList.toggle("is-warning", level >= 1);
        elements.timerPanel.classList.toggle("is-critical", level === 2);

        if (level === 2) {
            elements.timerNotice.textContent =
                "10 seconds remaining. The quiz will submit automatically.";
        }
        else if (level === 1) {
            elements.timerNotice.textContent =
                "30 seconds remaining. Keep an eye on the clock.";
        }
        else {
            elements.timerNotice.textContent = "";
        }
    }

    function stopTimer() {
        if (state.timerId !== null) {
            window.clearInterval(state.timerId);
            state.timerId = null;
        }
    }

    function resetTimer() {
        stopTimer();
        state.timeLimit = QUESTION_COUNT * secondsForDifficulty(state.difficulty);
        state.remainingTime = state.timeLimit;
        state.deadline = 0;
        state.timerWarningLevel = -1;
        updateTimerDisplay();
    }

    function timerTick() {
        if (state.finished || state.timerId === null) {
            return;
        }

        const millisecondsLeft = state.deadline - Date.now();
        state.remainingTime = Math.max(0, millisecondsLeft / 1000);
        updateTimerDisplay();

        if (millisecondsLeft <= 0) {
            state.remainingTime = 0;
            updateTimerDisplay();
            finishQuiz("timeout");
        }
    }

    function startTimer() {
        stopTimer();
        state.remainingTime = state.timeLimit;
        state.deadline = Date.now() + state.timeLimit * 1000;
        state.timerWarningLevel = -1;
        updateTimerDisplay();

        state.timerId = window.setInterval(timerTick, 250);
    }

    function buildAttemptQuestions() {
        let questions = quizData.questions.map((question, index) => ({
            prompt: question.prompt,
            image: question.image,
            imageAlt: question.imageAlt,
            options: question.options.slice(),
            answer: question.answer,
            sourceIndex: index
        }));

        if (state.shuffleQuestionsEnabled) {
            questions = shuffleInPlace(questions);
        }

        if (state.shuffleOptionsEnabled) {
            questions = questions.map((question) => {
                const indexes = question.options.map((_, index) => index);
                shuffleInPlace(indexes);

                return {
                    prompt: question.prompt,
                    image: question.image,
                    imageAlt: question.imageAlt,
                    options: indexes.map((index) => question.options[index]),
                    answer: indexes.indexOf(question.answer),
                    sourceIndex: question.sourceIndex
                };
            });
        }

        return questions;
    }

    function readShuffleSettings() {
        state.shuffleQuestionsEnabled = quizData.shuffleQuestions;
        state.shuffleOptionsEnabled = quizData.shuffleOptions;
    }

    function beginQuiz() {
        if (state.view === "quiz" && !state.finished) {
            return;
        }

        readShuffleSettings();
        closeModal(false);

        state.questions = buildAttemptQuestions();
        state.answers = new Array(state.questions.length).fill(null);
        state.currentIndex = 0;
        state.finished = false;
        state.elapsedSeconds = 0;
        state.startedAt = Date.now();
        state.timeLimit =
            state.questions.length * secondsForDifficulty(state.difficulty);

        setScreen("quiz");
        renderQuestion(true);
        startTimer();
    }

    function syncSelectedOption() {
        const selected = state.answers[state.currentIndex];

        elements.questionContainer
            .querySelectorAll(".option")
            .forEach((option) => {
                const input = option.querySelector('input[name="answer"]');
                const selectedOption =
                    input !== null && Number(input.value) === selected;
                option.classList.toggle("is-selected", selectedOption);
            });
    }

    function renderQuestion(focusHeading) {
        const question = state.questions[state.currentIndex];

        if (!question) {
            return;
        }

        const total = state.questions.length;
        const percent = Math.round(
            ((state.currentIndex + 1) / total) * 100
        );

        elements.questionCounter.textContent =
            `Question ${state.currentIndex + 1} of ${total}`;
        elements.progressPercentage.textContent = `${percent}%`;
        elements.progressBar.style.width = `${percent}%`;
        elements.progressTrack.setAttribute("aria-valuenow", String(percent));
        elements.progressTrack.setAttribute(
            "aria-valuetext",
            `Question ${state.currentIndex + 1} of ${total}, ${percent} percent`
        );

        const heading = document.createElement("h2");
        heading.id = "question-title";
        heading.className = "question-title";
        heading.tabIndex = -1;
        heading.textContent = question.prompt;

        const questionContent = [heading];
        if (question.image) {
            const image = document.createElement("img");
            image.className = "question-image";
            image.src = question.image;
            image.alt = question.imageAlt || "Question illustration";
            image.loading = "lazy";
            questionContent.push(image);
        }

        const fieldset = document.createElement("fieldset");
        fieldset.className = "options-fieldset";

        const legend = document.createElement("legend");
        legend.className = "visually-hidden";
        legend.textContent = "Choose one answer";
        fieldset.appendChild(legend);

        const options = document.createElement("div");
        options.className = "options";

        question.options.forEach((optionText, index) => {
            const label = document.createElement("label");
            label.className = "option";

            const input = document.createElement("input");
            input.type = "radio";
            input.name = "answer";
            input.value = String(index);
            input.checked = state.answers[state.currentIndex] === index;

            const marker = document.createElement("span");
            marker.className = "option-marker";
            marker.setAttribute("aria-hidden", "true");

            const text = document.createElement("span");
            text.className = "option-text";
            text.textContent = optionText;

            label.append(input, marker, text);
            options.appendChild(label);
        });

        fieldset.appendChild(options);
        questionContent.push(fieldset);
        elements.questionContainer.replaceChildren(...questionContent);

        syncSelectedOption();

        elements.previousBtn.disabled = state.currentIndex === 0;
        elements.nextBtn.classList.toggle(
            "hidden",
            state.currentIndex === total - 1
        );
        elements.submitBtn.classList.toggle(
            "hidden",
            state.currentIndex !== total - 1
        );

        if (focusHeading) {
            window.requestAnimationFrame(() => {
                heading.focus({ preventScroll: true });
            });
        }
    }

    function countResults() {
        let correct = 0;
        let incorrect = 0;
        let unanswered = 0;

        state.questions.forEach((question, index) => {
            const answer = state.answers[index];

            if (answer === null) {
                unanswered++;
            }
            else if (answer === question.answer) {
                correct++;
            }
            else {
                incorrect++;
            }
        });

        return { correct, incorrect, unanswered };
    }

    function performanceMessage(percent) {
        if (percent === 100) {
            return "Outstanding — a perfect score. Every answer was correct.";
        }
        if (percent >= 80) {
            return "Excellent work. You have a strong grasp of this topic.";
        }
        if (percent >= 60) {
            return "Good effort. Review the answers below to sharpen the details.";
        }
        if (percent >= 40) {
            return "Keep going. The review below shows exactly where to focus.";
        }
        return "This one was tough. Review the answers and try again.";
    }

    function renderReview() {
        const fragment = document.createDocumentFragment();

        state.questions.forEach((question, index) => {
            const answer = state.answers[index];
            const isCorrect = answer === question.answer;
            const isUnanswered = answer === null;
            const status = isUnanswered
                ? "unanswered"
                : isCorrect ? "correct" : "incorrect";

            const item = document.createElement("article");
            item.className = `review-item ${status}`;

            const header = document.createElement("div");
            header.className = "review-header";

            const number = document.createElement("span");
            number.className = "review-number";
            number.textContent = `Question ${index + 1}`;

            const badge = document.createElement("span");
            badge.className = "review-status";
            badge.textContent = isUnanswered
                ? "Unanswered"
                : isCorrect ? "Correct" : "Incorrect";

            header.append(number, badge);

            const prompt = document.createElement("p");
            prompt.className = "review-prompt";
            prompt.textContent = question.prompt;

            const options = document.createElement("div");
            options.className = "review-options";

            question.options.forEach((optionText, optionIndex) => {
                const row = document.createElement("div");
                row.className = "review-option";

                if (optionIndex === question.answer) {
                    row.classList.add("correct");
                }
                else if (optionIndex === answer && !isCorrect) {
                    row.classList.add("wrong");
                }

                const letter = document.createElement("span");
                letter.className = "review-option-marker";
                letter.setAttribute("aria-hidden", "true");
                letter.textContent = String.fromCharCode(65 + optionIndex);

                const text = document.createElement("span");
                text.className = "review-option-text";
                text.textContent = optionText;

                const tags = document.createElement("span");
                tags.className = "review-tags";

                if (optionIndex === question.answer) {
                    const correctTag = document.createElement("span");
                    correctTag.className = "review-tag";
                    correctTag.textContent = "Correct answer";
                    tags.appendChild(correctTag);
                }

                if (optionIndex === answer) {
                    const chosenTag = document.createElement("span");
                    chosenTag.className = "review-tag";
                    chosenTag.textContent = "Your answer";
                    tags.appendChild(chosenTag);
                }

                row.append(letter, text, tags);
                options.appendChild(row);
            });

            item.append(header, prompt, options);

            if (isUnanswered) {
                const note = document.createElement("p");
                note.className = "review-prompt";
                note.style.marginTop = "10px";
                note.style.marginBottom = "0";
                note.style.color = "#fbbf24";
                note.textContent = "You did not answer this question.";
                item.appendChild(note);
            }

            fragment.appendChild(item);
        });

        elements.reviewList.replaceChildren(fragment);
    }

    function finishQuiz(reason) {
        if (state.finished) {
            return;
        }

        state.finished = true;
        stopTimer();
        closeModal(false);

        if (reason === "timeout") {
            state.remainingTime = 0;
            state.elapsedSeconds = state.timeLimit;
        }
        else {
            state.elapsedSeconds = Math.min(
                state.timeLimit,
                Math.max(0, Math.round((Date.now() - state.startedAt) / 1000))
            );
        }

        updateTimerDisplay();

        const results = countResults();
        const total = state.questions.length;
        const percent = total === 0
            ? 0
            : Math.round((results.correct / total) * 100);
        const prefix = reason === "timeout" ? "Time's up! " : "";

        elements.resultEyebrow.textContent =
            reason === "timeout" ? "Time limit reached" : "Quiz complete";
        elements.resultTitle.textContent =
            reason === "timeout" ? "Time's up" : "Quiz completed";
        elements.resultMessage.textContent =
            prefix + performanceMessage(percent);

        elements.scorePercent.textContent = `${percent}%`;
        elements.score.textContent =
            `${results.correct} / ${total}`;
        elements.scoreRing.style.setProperty("--score", String(percent));
        elements.scoreRing.setAttribute(
            "aria-label",
            `${results.correct} correct out of ${total}, ${percent} percent`
        );

        elements.correctCount.textContent = String(results.correct);
        elements.incorrectCount.textContent = String(results.incorrect);
        elements.unansweredCount.textContent = String(results.unanswered);
        elements.timeTaken.textContent = formatDuration(state.elapsedSeconds);

        renderReview();

        setScreen("result");
    }

    function openModal(options) {
        state.confirmAction = options.onConfirm;
        state.lastFocused = document.activeElement instanceof HTMLElement
            ? document.activeElement
            : null;

        elements.modalTitle.textContent = options.title;
        elements.modalBody.textContent = options.body;
        elements.modalConfirm.textContent = options.confirmLabel;
        elements.modalCancel.textContent = options.cancelLabel;

        elements.modal.classList.remove("hidden");
        elements.modal.setAttribute("aria-hidden", "false");
        document.body.classList.add("modal-open");

        window.requestAnimationFrame(() => {
            elements.modalCancel.focus();
        });
    }

    function closeModal(restoreFocus = true) {
        const shouldRestore = restoreFocus && state.lastFocused !== null;

        elements.modal.classList.add("hidden");
        elements.modal.setAttribute("aria-hidden", "true");
        document.body.classList.remove("modal-open");

        state.confirmAction = null;

        if (shouldRestore && state.lastFocused instanceof HTMLElement) {
            state.lastFocused.focus({ preventScroll: true });
        }

        state.lastFocused = null;
    }

    function requestSubmit() {
        if (state.finished || state.view !== "quiz") {
            return;
        }

        const results = countResults();
        const answered = results.correct + results.incorrect;
        const total = state.questions.length;
        const body = results.unanswered > 0
            ? `You answered ${answered} of ${total} questions. ` +
              `${results.unanswered} ${pluralize(results.unanswered, "question", "questions")} ` +
              `will be marked unanswered.`
            : `You answered all ${total} questions. Your result will be shown immediately.`;

        openModal({
            title: "Submit quiz?",
            body,
            confirmLabel: "Submit quiz",
            cancelLabel: "Keep reviewing",
            onConfirm: () => finishQuiz("manual")
        });
    }

    function requestHome() {
        if (state.finished) {
            returnHome();
            return;
        }

        openModal({
            title: "Leave this quiz?",
            body: "Your current answers and the remaining time will be discarded.",
            confirmLabel: "Leave quiz",
            cancelLabel: "Stay",
            onConfirm: () => returnHome()
        });
    }

    function returnHome() {
        state.finished = true;
        stopTimer();
        closeModal(false);

        state.questions = [];
        state.answers = [];
        state.currentIndex = 0;
        state.elapsedSeconds = 0;

        resetTimer();
        setScreen("welcome");
        updateDifficultySummary();
    }

    function focusNextInModal(event) {
        const focusable = [elements.modalCancel, elements.modalConfirm];
        const first = focusable[0];
        const last = focusable[focusable.length - 1];

        if (event.shiftKey && document.activeElement === first) {
            event.preventDefault();
            last.focus();
        }
        else if (!event.shiftKey && document.activeElement === last) {
            event.preventDefault();
            first.focus();
        }
    }

    elements.questionContainer.addEventListener("change", (event) => {
        const input = event.target;

        if (!(input instanceof HTMLInputElement) ||
            input.name !== "answer" ||
            state.finished) {
            return;
        }

        const value = Number(input.value);

        if (Number.isInteger(value)) {
            state.answers[state.currentIndex] = value;
            syncSelectedOption();
        }
    });

    elements.startBtn.addEventListener("click", beginQuiz);

    elements.previousBtn.addEventListener("click", () => {
        if (state.currentIndex > 0) {
            state.currentIndex--;
            renderQuestion(true);
        }
    });

    elements.nextBtn.addEventListener("click", () => {
        if (state.currentIndex < state.questions.length - 1) {
            state.currentIndex++;
            renderQuestion(true);
        }
    });

    elements.submitBtn.addEventListener("click", requestSubmit);
    elements.homeBtn.addEventListener("click", requestHome);
    elements.restartBtn.addEventListener("click", beginQuiz);
    elements.resultHomeBtn.addEventListener("click", returnHome);

    elements.modalCancel.addEventListener("click", () => closeModal());
    elements.modalBackdrop.addEventListener("click", () => closeModal());

    elements.modalConfirm.addEventListener("click", () => {
        const action = state.confirmAction;

        if (typeof action === "function") {
            closeModal(false);
            action();
        }
    });

    document.addEventListener("keydown", (event) => {
        if (elements.modal.classList.contains("hidden")) {
            return;
        }

        if (event.key === "Escape") {
            event.preventDefault();
            closeModal();
            return;
        }

        if (event.key === "Tab") {
            focusNextInModal(event);
        }
    });

    document.addEventListener("visibilitychange", () => {
        if (!document.hidden && state.timerId !== null) {
            timerTick();
        }
    });

    window.addEventListener("pagehide", stopTimer);

    applyInitialDifficulty();
    resetTimer();
    updateTimerDisplay();
})();
