"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { spawnSync } = require("node:child_process");
const { serializeQuiz, parseMcqText } = require("../creator-core.js");

const executable = process.argv[2];
const buildDirectory = process.argv[3];
assert.ok(executable, "quizforge executable path is required");
assert.ok(buildDirectory, "build directory is required");

const quiz = {
    title: 'Compiler "Basics" <&>',
    description: "Escapes \\ quotes \" and a line\nbreak",
    difficulty: "HARD",
    shuffleQuestions: true,
    shuffleOptions: false,
    questions: [{
        prompt: 'Keep "quotes", \\ and line\nbreaks',
        imageData: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+/pS8AAAAASUVORK5CYII=",
        imageAlt: "A tiny example image",
        options: ["Correct <answer> & value", "Other choice"],
        answerIndex: 0
    }]
};

const imported = parseMcqText([
    "1. Which planet is known as the Red Planet?",
    "(A) Venus",
    "(B) Mars",
    "(C) Jupiter",
    "Answer: (B)",
    "",
    "2. Which is a programming language?",
    "* A) C++",
    "B) HTML",
    "",
    "3. Which answer still needs review?",
    "A) First",
    "B) Second",
    "",
    "Answer key:",
    "3. A"
].join("\n"));
assert.equal(imported.questions.length, 3);
assert.equal(imported.questions[0].answerIndex, 1);
assert.equal(imported.questions[1].answerIndex, 0);
assert.equal(imported.questions[2].answerIndex, 0);
assert.equal(imported.warnings.length, 0);

const markdownImport = parseMcqText([
    "# C++ Multiple-Choice Questions",
    "",
    "1. Which declaration is valid?",
    "   - A) `int number;`",
    "   - B) `integer number;`",
    "   - C) `number int;`",
    "   - D) `declare int number;`",
    "",
    "2. Which symbol ends a statement?",
    "   - A) `:`",
    "   - B) `;`",
    "   - C) `.`",
    "   - D) `,`",
    "",
    "---",
    "# Answer Key",
    "",
    "| Question | Correct Option | Answer |",
    "|---:|:---:|---|",
    "| 1 | A | `int number;` |",
    "| 2 | B | Semicolon (`;`) |"
].join("\n"));
assert.equal(markdownImport.questions.length, 2);
assert.equal(markdownImport.questions[0].options.length, 4);
assert.equal(markdownImport.questions[0].options[0], "int number;");
assert.equal(markdownImport.questions[0].answerIndex, 0);
assert.equal(markdownImport.questions[1].answerIndex, 1);
assert.equal(markdownImport.warnings.length, 0);

const unresolved = parseMcqText("1. Pick one\nA) One\nB) Two");
assert.equal(unresolved.questions[0].answerIndex, -1);
assert.equal(unresolved.warnings.length, 1);

const source = serializeQuiz(quiz);
assert.match(source, /SHUFFLE_QUESTIONS ON/);
assert.match(source, /SHUFFLE_OPTIONS OFF/);
assert.match(source, /\\n/);

const fixture = path.join(buildDirectory, "creator-export-test.quiz");
const output = path.join(buildDirectory, "creator-export-test-output");
fs.writeFileSync(fixture, source, "utf8");
const result = spawnSync(executable, [fixture, "--output", output, "--quiet", "--no-ast"], { encoding: "utf8" });
assert.equal(result.status, 0, `QuizForge rejected creator export:\n${result.stderr || result.stdout}`);

const html = fs.readFileSync(path.join(output, "index.html"), "utf8");
const script = fs.readFileSync(path.join(output, "script.js"), "utf8");
assert.match(html, /data-difficulty="HARD"/);
assert.match(html, /data-seconds-per-question="90"/);
assert.doesNotMatch(html, /id="difficulty-group"|id="shuffle-questions"|id="shuffle-options"/);
assert.match(html, /How this quiz works/);
assert.match(script, /shuffleQuestions: true/);
assert.match(script, /shuffleOptions: false/);
assert.match(script, /Keep \\"quotes\\", \\\\ and line\\nbreaks/);
assert.match(script, /data:image\/png;base64,/);
assert.match(script, /imageAlt: "A tiny example image"/);
console.log("Creator serialization compiled; escaping and creator-locked settings verified.");
