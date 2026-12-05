"use strict";

(() => {
    function escapeQuizString(value) {
        return `"${String(value).replaceAll("\\", "\\\\").replaceAll('"', '\\"').replaceAll("\r", "\\r").replaceAll("\n", "\\n").replaceAll("\t", "\\t")}"`;
    }

    function serializeQuiz(quiz) {
        const lines = [
            `QUIZ ${escapeQuizString(quiz.title.trim())}`,
            `DESCRIPTION ${escapeQuizString(quiz.description.trim())}`,
            `DIFFICULTY ${quiz.difficulty}`,
            `SHUFFLE_QUESTIONS ${quiz.shuffleQuestions ? "ON" : "OFF"}`,
            `SHUFFLE_OPTIONS ${quiz.shuffleOptions ? "ON" : "OFF"}`,
            ""
        ];
        quiz.questions.forEach((question) => {
            lines.push(`QUESTION ${escapeQuizString(question.prompt.trim())}`);
            if (question.imageData) {
                lines.push(`IMAGE ${escapeQuizString(question.imageData)}`);
                lines.push(`IMAGE_ALT ${escapeQuizString(question.imageAlt.trim())}`);
            }
            lines.push("OPTIONS {");
            question.options.forEach((option) => lines.push(`    ${escapeQuizString(option.trim())}`));
            lines.push("}");
            lines.push(`ANSWER ${question.answerIndex + 1}`, "");
        });
        return `${lines.join("\n")}\n`;
    }

    function parseMcqText(text) {
        const questions = [];
        const warnings = [];
        const answerKey = new Map();
        let active = null;
        let inAnswerKey = false;
        const cleanMarkdown = (value) => String(value)
            .replace(/`{1,3}/g, "")
            .replace(/\*\*(.*?)\*\*/g, "$1")
            .replace(/__(.*?)__/g, "$1")
            .trim();

        const finish = () => {
            if (!active) return;
            active.prompt = cleanMarkdown(active.promptLines.join(" "));
            delete active.promptLines;
            if (active.answerLetter) {
                const index = active.optionLetters.indexOf(active.answerLetter);
                if (index >= 0) active.answerIndex = index;
            }
            if (!active.prompt || active.options.length < 2) {
                warnings.push(`Question ${questions.length + 1} could not be fully read.`);
            }
            if (!Number.isInteger(active.answerIndex) || active.answerIndex < 0) {
                warnings.push(`Question ${questions.length + 1} needs its correct answer marked.`);
                active.answerIndex = -1;
            }
            delete active.answerLetter;
            questions.push(active);
            active = null;
        };

        for (const rawLine of String(text).replace(/\r/g, "").split("\n")) {
            const line = rawLine.trim();
            if (!line) continue;
            if (/^#{0,6}\s*(?:answer\s*key|answers)\s*:?\s*$/i.test(line)) {
                finish();
                inAnswerKey = true;
                continue;
            }
            if (inAnswerKey) {
                const key = line.match(/^(\d+)\s*[.):\-]?\s*\(?([A-Z])\)?\s*$/i);
                const tableKey = line.match(/^\|\s*(\d+)\s*\|\s*\(?([A-Z])\)?\s*\|/i);
                const matchedKey = tableKey || key;
                if (matchedKey) answerKey.set(Number(matchedKey[1]) - 1, matchedKey[2].toUpperCase());
                continue;
            }
            if (/^(?:[-*_]\s*){3,}$/.test(line)) continue;

            const start = line.match(/^(?:(?:question|q)\s*\d*\s*[:.)\-]\s*|\d+\s*[.)]\s*)(.+)$/i);
            if (start) {
                finish();
                active = { promptLines: [start[1]], options: [], answerIndex: -1, optionLetters: [], answerLetter: "" };
                continue;
            }
            if (!active) continue;

            const answer = line.match(/^(?:correct\s+)?(?:answer|ans)\s*[:\-]\s*\(?([A-Z])\)?\s*[).:]?\s*$/i);
            if (answer) {
                active.answerLetter = answer[1].toUpperCase();
                continue;
            }
            const optionLine = line.replace(/^(?:[-+•]\s+)+/, "");
            const option = optionLine.match(/^(\*\s*|\[x\]\s*)?(?:\(([A-Z])\)|([A-Z])\s*[).:])\s*(.*)$/i);
            if (option) {
                active.options.push(cleanMarkdown(option[4]));
                active.optionLetters.push((option[2] || option[3]).toUpperCase());
                if (option[1]) active.answerIndex = active.options.length - 1;
                continue;
            }
            if (active.options.length) {
                const last = active.options.length - 1;
                active.options[last] = cleanMarkdown(`${active.options[last]} ${line}`);
            } else {
                active.promptLines.push(cleanMarkdown(line));
            }
        }
        finish();

        for (const [index, letter] of answerKey) {
            const question = questions[index];
            if (!question) continue;
            const answerIndex = question.optionLetters?.indexOf(letter) ?? -1;
            if (answerIndex >= 0) {
                question.answerIndex = answerIndex;
                const warning = `Question ${index + 1} needs its correct answer marked.`;
                const warningIndex = warnings.indexOf(warning);
                if (warningIndex >= 0) warnings.splice(warningIndex, 1);
            }
        }
        questions.forEach((question) => { delete question.optionLetters; });
        return { questions, warnings };
    }

    const api = Object.freeze({ escapeQuizString, serializeQuiz, parseMcqText });
    if (typeof module !== "undefined" && module.exports) module.exports = api;
    else globalThis.QuizForgeCore = api;
})();
