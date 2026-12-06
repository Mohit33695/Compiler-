"use strict";

(() => {
    const STORAGE_KEY = "quizforge.creator.draft.v1";
    const LEVEL_SECONDS = Object.freeze({ EASY: 30, MEDIUM: 60, HARD: 90 });
    const blankQuiz = () => ({
        title: "",
        description: "",
        difficulty: "EASY",
        shuffleQuestions: false,
        shuffleOptions: false,
        questions: []
    });

    const elements = Object.fromEntries([
        "save-status", "quiz-title", "quiz-description", "difficulty", "total-time",
        "shuffle-questions", "shuffle-options", "question-count", "question-list",
        "add-question", "editor-heading", "move-up", "move-down", "delete-question",
        "empty-state", "question-editor", "question-number", "question-prompt",
        "options-list", "add-option", "validation-panel", "preview-button",
        "export-button", "workflow-export", "workflow-hint", "preview-dialog", "close-preview",
        "preview-content", "preview-settings", "toast"
        , "import-questions", "import-dialog", "close-import", "cancel-import",
        "import-file", "import-text", "import-summary", "analyze-import", "confirm-import",
        "question-image-file", "question-image-preview-wrap", "question-image-preview",
        "question-image-alt", "remove-question-image", "hero-question-count",
        "hero-ready-count", "hero-time", "hero-progress-label", "hero-progress-fill"
    ].map((id) => [id.replaceAll("-", ""), document.getElementById(id)]));

    const localRunner = window.location.protocol === "http:" && ["127.0.0.1", "localhost"].includes(window.location.hostname);
    if (localRunner) {
        elements.exportbutton.textContent = "Export & Open";
        elements.workflowexport.textContent = "Export & Open";
        elements.workflowhint.textContent = "Export the quiz and open the learner page automatically. A shareable ZIP is saved in generated/.";
    }

    let quiz = loadDraft();
    let selectedQuestion = quiz.questions.length ? 0 : -1;
    let saveTimer = 0;
    let toastTimer = 0;
    let importedQuestions = [];

    function loadDraft() {
        try {
            const saved = JSON.parse(localStorage.getItem(STORAGE_KEY) || "null");
            if (saved && typeof saved === "object" && Array.isArray(saved.questions)) {
                return {
                    title: typeof saved.title === "string" ? saved.title : "",
                    description: typeof saved.description === "string" ? saved.description : "",
                    difficulty: LEVEL_SECONDS[saved.difficulty] ? saved.difficulty : "EASY",
                    shuffleQuestions: saved.shuffleQuestions === true,
                    shuffleOptions: saved.shuffleOptions === true,
                    questions: saved.questions.map((question) => ({
                        prompt: typeof question.prompt === "string" ? question.prompt : "",
                        imageData: typeof question.imageData === "string" ? question.imageData : "",
                        imageAlt: typeof question.imageAlt === "string" ? question.imageAlt : "",
                        options: Array.isArray(question.options) ? question.options.map(String) : ["", ""],
                        answerIndex: Number.isInteger(question.answerIndex) ? question.answerIndex : 0
                    }))
                };
            }
        } catch (_) {
            // A malformed local draft is ignored; the creator can start a fresh quiz.
        }
        return blankQuiz();
    }

    function persistDraft() {
        try {
            localStorage.setItem(STORAGE_KEY, JSON.stringify(quiz));
            elements.savestatus.textContent = "Draft saved on this device";
        } catch (_) {
            elements.savestatus.textContent = "Draft could not be saved here";
        }
    }

    function scheduleSave() {
        elements.savestatus.textContent = "Saving…";
        updateDashboardOverview();
        window.clearTimeout(saveTimer);
        saveTimer = window.setTimeout(persistDraft, 180);
    }

    function formatDuration(seconds) {
        const minutes = Math.floor(seconds / 60);
        const remainder = seconds % 60;
        return `${minutes}:${String(remainder).padStart(2, "0")}`;
    }

    function current() {
        return quiz.questions[selectedQuestion] || null;
    }

    function syncDetails() {
        elements.quiztitle.value = quiz.title;
        elements.quizdescription.value = quiz.description;
        elements.difficulty.value = quiz.difficulty;
        elements.shufflequestions.checked = quiz.shuffleQuestions;
        elements.shuffleoptions.checked = quiz.shuffleOptions;
        elements.totaltime.textContent = formatDuration(
            quiz.questions.length * LEVEL_SECONDS[quiz.difficulty]
        );
        elements.questioncount.textContent = String(quiz.questions.length);
        updateDashboardOverview();
    }

    function updateDashboardOverview() {
        const ready = quiz.questions.filter((question) => {
            if (!question.prompt.trim() || question.options.length < 2 ||
                !Number.isInteger(question.answerIndex) || question.answerIndex < 0 ||
                question.answerIndex >= question.options.length ||
                (question.imageData && !question.imageAlt.trim())) return false;
            const choices = question.options.map((option) => option.trim().toLocaleLowerCase());
            return choices.every(Boolean) && new Set(choices).size === choices.length;
        }).length;
        const total = quiz.questions.length;
        const percent = total ? Math.round((ready / total) * 100) : 0;
        elements.heroquestioncount.textContent = String(total);
        elements.heroreadycount.textContent = `${ready} / ${total}`;
        elements.herotime.textContent = formatDuration(total * LEVEL_SECONDS[quiz.difficulty]);
        elements.heroprogressfill.style.width = `${percent}%`;
        elements.heroprogressfill.parentElement.setAttribute("aria-valuenow", String(percent));
        elements.heroprogresslabel.textContent = total
            ? `${ready} of ${total} ${total === 1 ? "question is" : "questions are"} ready${ready === total ? " — nice work!" : ". Complete the rest as you go."}`
            : "Add your first question to get started";
    }

    function renderQuestionList() {
        elements.questionlist.replaceChildren();
        quiz.questions.forEach((question, index) => {
            const item = document.createElement("li");
            const button = document.createElement("button");
            button.type = "button";
            button.setAttribute("aria-current", String(index === selectedQuestion));
            const number = document.createElement("span");
            number.className = "list-number";
            number.textContent = String(index + 1).padStart(2, "0");
            const prompt = document.createElement("span");
            prompt.className = "list-prompt";
            prompt.textContent = question.prompt.trim() || "New question";
            button.append(number, prompt);
            button.addEventListener("click", () => {
                selectedQuestion = index;
                renderEditor();
            });
            item.append(button);
            elements.questionlist.append(item);
        });
    }

    function addQuestion() {
        quiz.questions.push({ prompt: "", imageData: "", imageAlt: "", options: ["", "", "", ""], answerIndex: 0 });
        selectedQuestion = quiz.questions.length - 1;
        scheduleSave();
        renderEditor();
        elements.questionprompt.focus();
    }

    function renderOptions() {
        const question = current();
        elements.optionslist.replaceChildren();
        if (!question) return;
        question.options.forEach((option, index) => {
            const row = document.createElement("div");
            row.className = `option-row${question.answerIndex === index ? " correct" : ""}`;
            const radio = document.createElement("input");
            radio.type = "radio";
            radio.name = "correct-answer";
            radio.value = String(index);
            radio.checked = question.answerIndex === index;
            radio.setAttribute("aria-label", `Mark choice ${index + 1} as correct`);
            radio.addEventListener("change", () => {
                question.answerIndex = index;
                scheduleSave();
                renderOptions();
                renderValidation();
            });
            const letter = document.createElement("span");
            letter.className = "option-letter";
            letter.textContent = String.fromCharCode(65 + (index % 26));
            const input = document.createElement("input");
            input.className = "option-text";
            input.type = "text";
            input.maxLength = 300;
            input.value = option;
            input.placeholder = `Answer choice ${index + 1}`;
            input.setAttribute("aria-label", `Answer choice ${index + 1}`);
            input.addEventListener("input", () => {
                question.options[index] = input.value;
                scheduleSave();
                renderValidation();
                renderQuestionList();
            });
            const correct = document.createElement("span");
            correct.className = "correct-tag";
            correct.textContent = question.answerIndex === index ? "CORRECT" : "";
            const remove = document.createElement("button");
            remove.className = "remove-option";
            remove.type = "button";
            remove.textContent = "×";
            remove.setAttribute("aria-label", `Remove answer choice ${index + 1}`);
            remove.disabled = question.options.length <= 2;
            remove.title = remove.disabled ? "A question needs at least two choices" : "Remove choice";
            remove.addEventListener("click", () => {
                question.options.splice(index, 1);
                if (question.answerIndex === index) question.answerIndex = 0;
                else if (question.answerIndex > index) question.answerIndex--;
                scheduleSave();
                renderOptions();
                renderValidation();
            });
            row.append(radio, letter, input, correct, remove);
            elements.optionslist.append(row);
        });
    }

    function getErrors() {
        const errors = [];
        if (!quiz.title.trim()) errors.push("Add a title for this quiz.");
        if (!quiz.description.trim()) errors.push("Add a short quiz description.");
        if (!quiz.questions.length) errors.push("Add at least one question.");
        quiz.questions.forEach((question, index) => {
            const label = `Question ${index + 1}`;
            if (!question.prompt.trim()) errors.push(`${label}: enter the question text.`);
            if (question.imageData && !question.imageAlt.trim()) errors.push(`${label}: describe the image for accessibility.`);
            if (question.options.length < 2) errors.push(`${label}: add at least two answer choices.`);
            question.options.forEach((option, optionIndex) => {
                if (!option.trim()) errors.push(`${label}: answer choice ${optionIndex + 1} is empty.`);
                const duplicate = question.options.findIndex((other, otherIndex) =>
                    otherIndex < optionIndex && other.trim().toLocaleLowerCase() === option.trim().toLocaleLowerCase()
                );
                if (option.trim() && duplicate >= 0) errors.push(`${label}: choices ${duplicate + 1} and ${optionIndex + 1} are duplicates.`);
            });
            if (!Number.isInteger(question.answerIndex) || question.answerIndex < 0 || question.answerIndex >= question.options.length) {
                errors.push(`${label}: mark one answer choice as correct.`);
            }
        });
        return errors;
    }

    function renderValidation() {
        const allErrors = getErrors();
        const question = current();
        const errors = question ? allErrors.filter((message) => message.startsWith(`Question ${selectedQuestion + 1}:`)) : allErrors;
        elements.validationpanel.replaceChildren();
        if (!errors.length) {
            const ok = document.createElement("p");
            ok.className = "validation-ok";
            ok.textContent = "Question looks good. Your correct answer is marked.";
            elements.validationpanel.append(ok);
            return;
        }
        const list = document.createElement("ul");
        errors.forEach((message) => {
            const item = document.createElement("li");
            item.textContent = message.replace(/^Question \d+: /, "");
            list.append(item);
        });
        elements.validationpanel.append(list);
    }

    function renderEditor() {
        syncDetails();
        renderQuestionList();
        const question = current();
        const hasQuestion = Boolean(question);
        elements.emptystate.classList.toggle("hidden", hasQuestion);
        elements.questioneditor.classList.toggle("hidden", !hasQuestion);
        [elements.moveup, elements.movedown, elements.deletequestion].forEach((button) => {
            button.disabled = !hasQuestion;
            button.style.opacity = hasQuestion ? "1" : ".45";
        });
        if (!question) {
            elements.editorheading.textContent = "Create your first question";
            elements.questionprompt.value = "";
            elements.optionslist.replaceChildren();
            elements.validationpanel.replaceChildren();
            return;
        }
        elements.editorheading.textContent = `Question ${selectedQuestion + 1}`;
        elements.questionnumber.textContent = String(selectedQuestion + 1).padStart(2, "0");
        elements.questionprompt.value = question.prompt;
        const hasImage = Boolean(question.imageData);
        elements.questionimagepreviewwrap.classList.toggle("hidden", !hasImage);
        elements.questionimagepreview.src = hasImage ? question.imageData : "";
        elements.questionimagepreview.alt = question.imageAlt || "Question image preview";
        elements.questionimagealt.value = question.imageAlt || "";
        renderOptions();
        renderValidation();
    }

    function serializeQuiz() {
        return window.QuizForgeCore.serializeQuiz(quiz);
    }

    function showToast(message) {
        elements.toast.textContent = message;
        elements.toast.classList.add("show");
        window.clearTimeout(toastTimer);
        toastTimer = window.setTimeout(() => elements.toast.classList.remove("show"), 2600);
    }

    function exportQuiz() {
        window.clearTimeout(saveTimer);
        persistDraft();
        const errors = getErrors();
        if (errors.length) {
            showToast("Fix the highlighted details before exporting.");
            const currentErrors = current() ? errors.filter((message) => message.startsWith(`Question ${selectedQuestion + 1}:`)) : errors;
            elements.validationpanel.replaceChildren();
            const list = document.createElement("ul");
            (currentErrors.length ? currentErrors : errors.slice(0, 4)).forEach((message) => {
                const item = document.createElement("li");
                item.textContent = message.replace(/^Question \d+: /, "");
                list.append(item);
            });
            elements.validationpanel.append(list);
            elements.validationpanel.scrollIntoView({ behavior: "smooth", block: "center" });
            return;
        }
        if (window.location.protocol === "http:" && ["127.0.0.1", "localhost"].includes(window.location.hostname)) {
            const quizWindow = window.open("about:blank", "_blank");
            fetch("/api/compile", {
                method: "POST",
                headers: { "Content-Type": "text/plain;charset=utf-8" },
                body: serializeQuiz()
            }).then(async (response) => {
                const result = await response.json();
                if (!response.ok) throw new Error(result.error || "Quiz compilation failed.");
                if (quizWindow) quizWindow.location.href = result.url;
                else window.location.href = result.url;
                showToast(`Quiz opened. Share the generated/${result.slug}.zip file with students.`);
            }).catch((error) => {
                if (quizWindow) quizWindow.close();
                showToast(error.message || "Could not compile the quiz. Check that QuizForge Runner is open.");
            });
            return;
        }
        const file = new Blob([serializeQuiz()], { type: "text/plain;charset=utf-8" });
        const url = URL.createObjectURL(file);
        const link = document.createElement("a");
        link.href = url;
        link.download = `${(quiz.title.trim() || "quiz").replace(/[^\p{L}\p{N}_ -]/gu, "").trim().replaceAll(/\s+/g, "-") || "quiz"}.quiz`;
        document.body.append(link);
        link.click();
        link.remove();
        URL.revokeObjectURL(url);
        showToast("Quiz file downloaded. Start QuizForge Runner to compile and open it automatically.");
    }

    function previewQuiz() {
        elements.previewcontent.replaceChildren();
        elements.previewsettings.textContent = "";
        const title = document.createElement("h3");
        title.textContent = quiz.title.trim() || "Untitled quiz";
        const description = document.createElement("p");
        description.textContent = quiz.description.trim() || "Add a description in Quiz details.";
        elements.previewcontent.append(title, description);
        const question = current() || quiz.questions[0];
        if (question) {
            const card = document.createElement("div");
            card.className = "preview-question";
            const prompt = document.createElement("strong");
            prompt.textContent = question.prompt.trim() || "Your question will appear here.";
            card.append(prompt);
            if (question.imageData) {
                const image = document.createElement("img");
                image.className = "question-image-preview";
                image.src = question.imageData;
                image.alt = question.imageAlt || "Question image";
                card.append(image);
            }
            question.options.forEach((option, index) => {
                const choice = document.createElement("div");
                choice.className = "preview-choice";
                choice.textContent = `${String.fromCharCode(65 + (index % 26))}. ${option.trim() || `Answer choice ${index + 1}`}`;
                card.append(choice);
            });
            elements.previewcontent.append(card);
        } else {
            const message = document.createElement("p");
            message.textContent = "Add a question to see how it will look to learners.";
            elements.previewcontent.append(message);
        }
        elements.previewsettings.textContent = `${quiz.questions.length} ${quiz.questions.length === 1 ? "question" : "questions"} · ${quiz.difficulty.toLowerCase()} · ${LEVEL_SECONDS[quiz.difficulty]} seconds per question · ${formatDuration(quiz.questions.length * LEVEL_SECONDS[quiz.difficulty])} total · Question shuffle ${quiz.shuffleQuestions ? "on" : "off"} · Choice shuffle ${quiz.shuffleOptions ? "on" : "off"}`;
        if (typeof elements.previewdialog.showModal === "function") elements.previewdialog.showModal();
        else elements.previewdialog.setAttribute("open", "");
    }

    function openImport() {
        importedQuestions = [];
        elements.importtext.value = "";
        elements.importfile.value = "";
        elements.importsummary.textContent = "Paste questions or select a text file to see what QuizForge can read.";
        elements.confirmimport.classList.add("hidden");
        elements.analyzeimport.classList.remove("hidden");
        if (typeof elements.importdialog.showModal === "function") elements.importdialog.showModal();
        else elements.importdialog.setAttribute("open", "");
        elements.importtext.focus();
    }

    async function loadImportFile() {
        const file = elements.importfile.files?.[0];
        if (!file) return;
        try {
            elements.importtext.value = await file.text();
            elements.importsummary.textContent = `${file.name} loaded. Choose Analyze questions to review it.`;
        } catch (_) {
            elements.importsummary.textContent = "This file could not be read as plain text.";
        }
    }

    function analyzeImport() {
        const result = window.QuizForgeCore.parseMcqText(elements.importtext.value);
        importedQuestions = result.questions;
        elements.importsummary.replaceChildren();
        if (!importedQuestions.length) {
            elements.importsummary.textContent = "No numbered MCQs were recognized. Check the format examples above and try again.";
            elements.confirmimport.classList.add("hidden");
            return;
        }
        const summary = document.createElement("p");
        const unresolved = result.warnings.filter((warning) => warning.includes("correct answer")).length;
        summary.textContent = `Found ${importedQuestions.length} ${importedQuestions.length === 1 ? "question" : "questions"}. ${unresolved ? `${unresolved} need a correct answer marked. ` : "Answer keys were recognized. "}Review the imported items in the editor before exporting.`;
        elements.importsummary.append(summary);
        if (result.warnings.length) {
            const list = document.createElement("ul");
            result.warnings.forEach((warning) => {
                const item = document.createElement("li");
                item.textContent = warning;
                list.append(item);
            });
            elements.importsummary.append(list);
        }
        elements.analyzeimport.classList.add("hidden");
        elements.confirmimport.classList.remove("hidden");
    }

    function addImportedQuestions() {
        if (!importedQuestions.length) return;
        const startIndex = quiz.questions.length;
        quiz.questions.push(...importedQuestions.map((question) => ({
            prompt: question.prompt,
            imageData: "",
            imageAlt: "",
            options: question.options,
            answerIndex: question.answerIndex
        })));
        selectedQuestion = startIndex;
        scheduleSave();
        renderEditor();
        elements.importdialog.close?.();
        showToast(`Added ${importedQuestions.length} questions. Review answers before exporting.`);
    }

    elements.quiztitle.addEventListener("input", () => { quiz.title = elements.quiztitle.value; scheduleSave(); renderQuestionList(); });
    elements.quizdescription.addEventListener("input", () => { quiz.description = elements.quizdescription.value; scheduleSave(); });
    elements.difficulty.addEventListener("change", () => { quiz.difficulty = elements.difficulty.value; scheduleSave(); syncDetails(); });
    elements.shufflequestions.addEventListener("change", () => { quiz.shuffleQuestions = elements.shufflequestions.checked; scheduleSave(); });
    elements.shuffleoptions.addEventListener("change", () => { quiz.shuffleOptions = elements.shuffleoptions.checked; scheduleSave(); });
    elements.questionprompt.addEventListener("input", () => {
        const question = current();
        if (question) question.prompt = elements.questionprompt.value;
        scheduleSave();
        renderQuestionList();
        renderValidation();
    });
    elements.questionimagefile.addEventListener("change", () => {
        const file = elements.questionimagefile.files?.[0];
        const question = current();
        if (!file || !question) return;
        if (!["image/png", "image/jpeg", "image/webp", "image/gif"].includes(file.type) || file.size > 1024 * 1024) {
            showToast("Choose a PNG, JPG, WebP, or GIF image up to 1 MB.");
            elements.questionimagefile.value = "";
            return;
        }
        const reader = new FileReader();
        reader.addEventListener("load", () => {
            question.imageData = String(reader.result || "");
            scheduleSave();
            renderEditor();
            elements.questionimagealt.focus();
        });
        reader.readAsDataURL(file);
    });
    elements.questionimagealt.addEventListener("input", () => {
        const question = current();
        if (question) question.imageAlt = elements.questionimagealt.value;
        scheduleSave();
        renderValidation();
    });
    elements.removequestionimage.addEventListener("click", () => {
        const question = current();
        if (!question) return;
        question.imageData = "";
        question.imageAlt = "";
        elements.questionimagefile.value = "";
        scheduleSave();
        renderEditor();
    });
    elements.addquestion.addEventListener("click", addQuestion);
    document.querySelector("[data-add-first]").addEventListener("click", addQuestion);
    elements.addoption.addEventListener("click", () => {
        const question = current();
        if (!question) return;
        question.options.push("");
        scheduleSave();
        renderOptions();
        renderValidation();
        elements.optionslist.lastElementChild.querySelector(".option-text").focus();
    });
    elements.deletequestion.addEventListener("click", () => {
        if (selectedQuestion < 0) return;
        quiz.questions.splice(selectedQuestion, 1);
        selectedQuestion = quiz.questions.length ? Math.min(selectedQuestion, quiz.questions.length - 1) : -1;
        scheduleSave();
        renderEditor();
    });
    elements.moveup.addEventListener("click", () => {
        if (selectedQuestion <= 0) return;
        [quiz.questions[selectedQuestion - 1], quiz.questions[selectedQuestion]] = [quiz.questions[selectedQuestion], quiz.questions[selectedQuestion - 1]];
        selectedQuestion--;
        scheduleSave();
        renderEditor();
    });
    elements.movedown.addEventListener("click", () => {
        if (selectedQuestion < 0 || selectedQuestion >= quiz.questions.length - 1) return;
        [quiz.questions[selectedQuestion + 1], quiz.questions[selectedQuestion]] = [quiz.questions[selectedQuestion], quiz.questions[selectedQuestion + 1]];
        selectedQuestion++;
        scheduleSave();
        renderEditor();
    });
    elements.previewbutton.addEventListener("click", previewQuiz);
    elements.closepreview.addEventListener("click", () => elements.previewdialog.close());
    elements.exportbutton.addEventListener("click", exportQuiz);
    elements.workflowexport.addEventListener("click", exportQuiz);
    elements.previewdialog.addEventListener("click", (event) => {
        if (event.target === elements.previewdialog) elements.previewdialog.close();
    });
    document.querySelectorAll("[data-jump]").forEach((button) => {
        button.addEventListener("click", () => {
            document.querySelectorAll("[data-jump]").forEach((step) => step.classList.remove("active"));
            button.classList.add("active");
            if (button.dataset.jump === "workflow-card") {
                previewQuiz();
                return;
            }
            const target = document.getElementById(button.dataset.jump);
            target?.scrollIntoView({ behavior: "smooth", block: "center" });
            target?.querySelector("input, select, textarea, button")?.focus({ preventScroll: true });
        });
    });
    elements.importquestions.addEventListener("click", openImport);
    elements.closeimport.addEventListener("click", () => elements.importdialog.close());
    elements.cancelimport.addEventListener("click", () => elements.importdialog.close());
    elements.importfile.addEventListener("change", loadImportFile);
    elements.analyzeimport.addEventListener("click", analyzeImport);
    elements.confirmimport.addEventListener("click", addImportedQuestions);
    window.addEventListener("beforeunload", () => {
        window.clearTimeout(saveTimer);
        persistDraft();
    });

    renderEditor();
})();
