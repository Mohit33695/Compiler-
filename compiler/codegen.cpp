#include "codegen.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace std;
namespace fs = std::filesystem;

namespace {

struct DifficultyLevel {
    const char* key;
    const char* label;
    int seconds;
};

const DifficultyLevel kDifficultyLevels[] = {
    {"EASY", "Easy", 30},
    {"MEDIUM", "Medium", 60},
    {"HARD", "Hard", 90}
};

string formatDuration(int seconds) {

    if (seconds < 60) {
        return to_string(seconds) + " sec";
    }

    if (seconds % 60 == 0) {
        return to_string(seconds / 60) + " min";
    }

    return to_string(seconds / 60) + " min " +
           to_string(seconds % 60) + " sec";
}

} // namespace

// Escape special HTML characters
string CodeGenerator::escapeHTML(const string& text) {

    string result;
    result.reserve(text.size());

    for (char c : text) {

        switch (c) {

            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '"': result += "&quot;"; break;
            case '\'': result += "&#39;"; break;

            default:
                result += c;
        }
    }

    return result;
}

// Escape JavaScript string characters. Angle brackets and ampersands are
// escaped as Unicode sequences too, which makes the generated data safe even
// if it is ever embedded in an inline script tag.
string CodeGenerator::escapeJS(const string& text) {

    static const char* hex = "0123456789abcdef";

    string result;
    result.reserve(text.size() + 16);

    for (size_t i = 0; i < text.size(); i++) {

        unsigned char c = static_cast<unsigned char>(text[i]);

        // Escape the Unicode line/paragraph separators, which are valid in
        // some parsers but historically unsafe inside JavaScript strings.
        if (c == 0xE2 && i + 2 < text.size() &&
            static_cast<unsigned char>(text[i + 1]) == 0x80) {

            unsigned char third = static_cast<unsigned char>(text[i + 2]);

            if (third == 0xA8) {
                result += "\\u2028";
                i += 2;
                continue;
            }

            if (third == 0xA9) {
                result += "\\u2029";
                i += 2;
                continue;
            }
        }

        switch (c) {

            case '\\': result += "\\\\"; break;
            case '"':  result += "\\\""; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            case '<':  result += "\\u003c"; break;
            case '>':  result += "\\u003e"; break;
            case '&':  result += "\\u0026"; break;

            default:

                if (c < 32) {
                    result += "\\u00";
                    result += hex[(c >> 4) & 0x0F];
                    result += hex[c & 0x0F];
                }
                else {
                    result += static_cast<char>(c);
                }
        }
    }

    return result;
}

int CodeGenerator::secondsPerQuestionFor(const string& difficulty) {

    for (const DifficultyLevel& level : kDifficultyLevels) {

        if (difficulty == level.key) {
            return level.seconds;
        }
    }

    return 60; // MEDIUM is the default
}

// Calculate total quiz time based on difficulty and question count
int CodeGenerator::calculateQuizTime(const Quiz& quiz) {

    return static_cast<int>(quiz.questions.size()) *
           secondsPerQuestionFor(quiz.difficulty);
}

// Main generation function
void CodeGenerator::generate(
    const Quiz& quiz,
    const string& outputDirectory
) {

    fs::path directory(outputDirectory);
    std::error_code error;

    if (fs::exists(directory, error) && !error) {

        if (!fs::is_directory(directory, error)) {
            throw runtime_error(
                "Output path exists but is not a directory: " +
                directory.string()
            );
        }
    }
    else {

        error.clear();

        if (!fs::create_directories(directory, error) && error) {
            throw runtime_error(
                "Cannot create output directory '" +
                directory.string() + "': " + error.message()
            );
        }
    }

    if (!fs::is_directory(directory, error) || error) {
        throw runtime_error(
            "Output path is not a usable directory: " +
            directory.string()
        );
    }

    generateHTML(quiz, directory.string());
    generateCSS(directory.string());
    generateJS(quiz, directory.string());
}

// Generate HTML
void CodeGenerator::generateHTML(
    const Quiz& quiz,
    const string& directory
) {

    const fs::path outputPath = fs::path(directory) / "index.html";
    ofstream file(outputPath);

    if (!file.is_open()) {
        throw runtime_error(
            "Cannot create " + outputPath.string()
        );
    }

    const int secondsPerQuestion =
        secondsPerQuestionFor(quiz.difficulty);
    const int totalSeconds = calculateQuizTime(quiz);

    file << R"HTML(<!DOCTYPE html>
<html lang="en">

<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <meta name="color-scheme" content="light">
    <meta name="description" content=")HTML"
         << escapeHTML(quiz.description)
         << R"HTML(">

    <title>)HTML"
         << escapeHTML(quiz.title)
         << R"HTML( | QuizForge</title>

    <link rel="stylesheet" href="style.css">
</head>

<body>
    <a class="skip-link" href="#main-content">Skip to quiz content</a>

    <div class="page-shell">
        <header class="site-header">
            <a class="brand" href="#main-content">
                <span class="brand-mark" aria-hidden="true">Q</span>
                <span class="brand-copy">
                    <span class="brand-name">QuizForge</span>
                    <span class="brand-subtitle">Generated quiz experience</span>
                </span>
            </a>
            <span class="brand-badge">Compiled with C++</span>
        </header>

        <main
            id="main-content"
            class="quiz-container"
            data-question-count=")HTML"
         << quiz.questions.size()
         << R"HTML("
            data-difficulty=")HTML"
         << escapeHTML(quiz.difficulty)
         << R"HTML("
            data-seconds-per-question=")HTML"
         << secondsPerQuestion
         << R"HTML("
            data-total-time=")HTML"
         << totalSeconds
         << R"HTML(">

            <!-- WELCOME SCREEN -->
            <section
                id="welcome-screen"
                class="screen welcome-screen"
                aria-labelledby="welcome-title">

                <div class="welcome-hero">
                    <p class="eyebrow">Interactive knowledge check</p>
                    <h1 id="welcome-title" tabindex="-1">)HTML"
         << escapeHTML(quiz.title)
         << R"HTML(</h1>
                    <p class="lead">)HTML"
         << escapeHTML(quiz.description)
         << R"HTML(</p>
                </div>

                <div class="meta-grid" aria-label="Quiz overview">
                    <div class="meta-card">
                        <span class="meta-label">Questions</span>
                        <strong id="meta-question-count">)HTML"
         << quiz.questions.size()
         << R"HTML(</strong>
                    </div>
                    <div class="meta-card">
                        <span class="meta-label">Total time</span>
                        <strong id="meta-total-time">)HTML"
         << formatDuration(totalSeconds)
         << R"HTML(</strong>
                    </div>
                </div>

                <div class="panel settings-panel">
                    <div class="panel-heading">
                        <div>
                            <p class="eyebrow">BEFORE YOU BEGIN</p>
                            <h2>How this quiz works</h2>
                        </div>
                        <p class="panel-note">
                            Take your time, read each question, and review your choices before you submit.
                        </p>
                    </div>
                    <p class="selection-summary" id="selection-summary"
                       aria-live="polite">Choose one answer per question. Use Previous and Next to move through the quiz. Your answers are submitted automatically when time runs out.</p>

                    <button type="button" id="start-btn"
                            class="btn btn-primary btn-large">
                        Start quiz <span aria-hidden="true">&rarr;</span>
                    </button>
                </div>
            </section>

            <!-- QUIZ SCREEN -->
            <section
                id="quiz-screen"
                class="screen quiz-screen hidden"
                aria-labelledby="question-title">

                <div class="quiz-topbar">
                    <button type="button" id="home-btn"
                            class="btn btn-ghost">
                        &larr; Back to welcome
                    </button>

                    <div id="timer-panel" class="timer" role="timer"
                         aria-label="Time remaining">
                        <svg viewBox="0 0 24 24" aria-hidden="true"
                             focusable="false">
                            <path d="M12 8v4l3 2" />
                            <circle cx="12" cy="12" r="9" />
                        </svg>
                        <span class="timer-label">Time left</span>
                        <strong id="timer">00:00</strong>
                    </div>
                </div>

                <p class="timer-notice" id="timer-notice"
                   role="status" aria-live="polite"></p>

                <div class="progress-heading">
                    <span id="question-counter">Question 1 of 1</span>
                    <span id="progress-percentage">0%</span>
                </div>

                <div id="progress-track" class="progress-track"
                     role="progressbar" aria-label="Quiz progress"
                     aria-valuemin="0" aria-valuemax="100"
                     aria-valuenow="0">
                    <div id="progress-bar"></div>
                </div>

                <div id="question-container" class="question-container"></div>

                <div class="navigation">
                    <button type="button" id="previous-btn"
                            class="btn btn-secondary">
                        &larr; Previous
                    </button>

                    <button type="button" id="next-btn"
                            class="btn btn-primary">
                        Next &rarr;
                    </button>

                    <button type="button" id="submit-btn"
                            class="btn btn-primary hidden">
                        Submit quiz
                    </button>
                </div>
            </section>

            <!-- RESULT SCREEN -->
            <section
                id="result-screen"
                class="screen result-screen hidden"
                aria-labelledby="result-title">

                <div class="result-hero">
                    <p class="eyebrow" id="result-eyebrow">Quiz complete</p>
                    <h2 id="result-title" tabindex="-1">Quiz completed</h2>

                    <div id="score-ring" class="score-ring"
                         style="--score: 0" role="img"
                         aria-label="Final score">
                        <div class="score-content">
                            <strong id="score-percent">0%</strong>
                            <span id="score">0 / 0</span>
                        </div>
                    </div>

                    <p id="result-message" class="result-message"></p>
                </div>

                <div class="stats-grid" aria-label="Result breakdown">
                    <div class="stat stat-correct">
                        <span class="stat-label">Correct</span>
                        <strong id="correct-count">0</strong>
                    </div>
                    <div class="stat stat-incorrect">
                        <span class="stat-label">Incorrect</span>
                        <strong id="incorrect-count">0</strong>
                    </div>
                    <div class="stat stat-unanswered">
                        <span class="stat-label">Unanswered</span>
                        <strong id="unanswered-count">0</strong>
                    </div>
                    <div class="stat">
                        <span class="stat-label">Time taken</span>
                        <strong id="time-taken">0s</strong>
                    </div>
                </div>

                <div class="result-actions">
                    <button type="button" id="restart-btn"
                            class="btn btn-primary">
                        Restart quiz
                    </button>
                    <button type="button" id="result-home-btn"
                            class="btn btn-secondary">
                        Back to welcome
                    </button>
                </div>

                <section class="review" aria-labelledby="review-title">
                    <div class="review-heading">
                        <div>
                            <p class="eyebrow">Review</p>
                            <h3 id="review-title">Answer review</h3>
                        </div>
                        <p>Correct answers are highlighted below.</p>
                    </div>
                    <div id="review-list" class="review-list"></div>
                </section>
            </section>
        </main>

        <footer class="site-footer">
            <span>Built with <strong>QuizForge</strong></span>
        </footer>
    </div>

    <div id="confirm-modal" class="modal hidden" aria-hidden="true">
        <div class="modal-backdrop" data-modal-cancel></div>
        <div class="modal-card" role="dialog" aria-modal="true"
             aria-labelledby="modal-title" aria-describedby="modal-body">
            <div class="modal-icon" aria-hidden="true">?</div>
            <h2 id="modal-title"></h2>
            <p id="modal-body"></p>
            <div class="modal-actions">
                <button type="button" id="modal-cancel-btn"
                        class="btn btn-secondary">Cancel</button>
                <button type="button" id="modal-confirm-btn"
                        class="btn btn-primary">Confirm</button>
            </div>
        </div>
    </div>

    <noscript>
        <p class="noscript">This quiz requires JavaScript to run.</p>
    </noscript>

    <script src="script.js"></script>
</body>

</html>
)HTML";

    file.flush();

    if (!file) {
        throw runtime_error(
            "Failed writing " + outputPath.string()
        );
    }
}

// Generate CSS
void CodeGenerator::generateCSS(const string& directory) {

    const fs::path outputPath = fs::path(directory) / "style.css";
    ofstream file(outputPath);

    if (!file.is_open()) {
        throw runtime_error(
            "Cannot create " + outputPath.string()
        );
    }

    file << R"CSS(:root {
    color-scheme: dark;

    --bg: #070b14;
    --bg-soft: #0a1020;
    --surface: rgba(15, 23, 42, 0.82);
    --surface-strong: #111a2e;
    --surface-raised: #162035;
    --border: rgba(148, 163, 184, 0.16);
    --border-strong: rgba(129, 140, 248, 0.42);
    --text: #f8fafc;
    --text-soft: #cbd5e1;
    --muted: #94a3b8;
    --indigo: #6366f1;
    --indigo-bright: #818cf8;
    --violet: #a78bfa;
    --success: #34d399;
    --danger: #fb7185;
    --warning: #fbbf24;
    --success-soft: rgba(52, 211, 153, 0.12);
    --danger-soft: rgba(251, 113, 133, 0.12);
    --warning-soft: rgba(251, 191, 36, 0.12);
    --radius-sm: 12px;
    --radius-md: 18px;
    --radius-lg: 28px;
    --shadow-lg: 0 30px 80px rgba(2, 6, 23, 0.55);
    --font-sans: "Inter", "Segoe UI", system-ui, -apple-system,
        BlinkMacSystemFont, "Helvetica Neue", Arial, sans-serif;
    --font-mono: "SFMono-Regular", Consolas, "Liberation Mono", monospace;
}

* {
    box-sizing: border-box;
}

html {
    scroll-behavior: smooth;
}

body {
    margin: 0;
    min-height: 100vh;
    font-family: var(--font-sans);
    line-height: 1.55;
    color: var(--text);
    background:
        radial-gradient(1000px 620px at 12% -10%,
            rgba(99, 102, 241, 0.22), transparent 62%),
        radial-gradient(820px 540px at 92% 2%,
            rgba(139, 92, 246, 0.16), transparent 58%),
        linear-gradient(180deg, #080c17 0%, #090f1d 52%, #070b14 100%);
    background-attachment: fixed;
    -webkit-font-smoothing: antialiased;
    text-rendering: optimizeLegibility;
}

body::before {
    content: "";
    position: fixed;
    inset: 0;
    z-index: 0;
    pointer-events: none;
    background-image:
        linear-gradient(rgba(148, 163, 184, 0.035) 1px, transparent 1px),
        linear-gradient(90deg, rgba(148, 163, 184, 0.035) 1px, transparent 1px);
    background-size: 64px 64px;
    mask-image: radial-gradient(circle at 50% 18%, black, transparent 78%);
    -webkit-mask-image:
        radial-gradient(circle at 50% 18%, black, transparent 78%);
}

body.modal-open {
    overflow: hidden;
}

button,
input {
    font: inherit;
}

button {
    cursor: pointer;
}

button:disabled {
    cursor: not-allowed;
}

a {
    color: inherit;
}

.hidden {
    display: none !important;
}

.skip-link {
    position: fixed;
    top: 14px;
    left: 14px;
    z-index: 100;
    padding: 10px 16px;
    border-radius: 999px;
    background: var(--text);
    color: #0f172a;
    font-weight: 700;
    text-decoration: none;
    transform: translateY(-160%);
    transition: transform 0.2s ease;
}

.skip-link:focus {
    transform: translateY(0);
}

.visually-hidden {
    position: absolute !important;
    width: 1px !important;
    height: 1px !important;
    padding: 0 !important;
    margin: -1px !important;
    overflow: hidden !important;
    clip: rect(0, 0, 0, 0) !important;
    white-space: nowrap !important;
    border: 0 !important;
}

.page-shell {
    position: relative;
    z-index: 1;
    width: min(1080px, 100%);
    min-height: 100vh;
    margin: 0 auto;
    padding: 28px 24px 22px;
    display: flex;
    flex-direction: column;
    gap: 22px;
}

.site-header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 20px;
    padding: 4px 6px;
}

.brand {
    display: inline-flex;
    align-items: center;
    gap: 12px;
    text-decoration: none;
}

.brand-mark {
    width: 42px;
    height: 42px;
    display: grid;
    place-items: center;
    border-radius: 13px;
    background: linear-gradient(145deg, var(--indigo-bright), #6d28d9);
    box-shadow:
        0 10px 28px rgba(99, 102, 241, 0.35),
        inset 0 1px 0 rgba(255, 255, 255, 0.2);
    font-size: 20px;
    font-weight: 800;
    letter-spacing: -0.03em;
}

.brand-copy {
    display: flex;
    flex-direction: column;
    line-height: 1.2;
}

.brand-name {
    font-size: 17px;
    font-weight: 750;
    letter-spacing: -0.02em;
}

.brand-subtitle {
    color: var(--muted);
    font-size: 12px;
}

.brand-badge {
    padding: 7px 12px;
    border: 1px solid var(--border);
    border-radius: 999px;
    background: rgba(15, 23, 42, 0.55);
    color: var(--text-soft);
    font-size: 12px;
    letter-spacing: 0.02em;
}

.quiz-container {
    flex: 1;
    display: flex;
    flex-direction: column;
    justify-content: center;
}

.screen {
    position: relative;
    overflow: hidden;
    padding: clamp(24px, 4.2vw, 46px);
    border: 1px solid var(--border);
    border-radius: var(--radius-lg);
    background:
        linear-gradient(155deg,
            rgba(22, 32, 53, 0.92),
            rgba(10, 16, 32, 0.94));
    box-shadow: var(--shadow-lg);
    animation: screen-in 0.35s ease both;
}

.screen::after {
    content: "";
    position: absolute;
    inset: 0 0 auto;
    height: 1px;
    background: linear-gradient(90deg,
        transparent, rgba(165, 180, 252, 0.5), transparent);
    pointer-events: none;
}

@keyframes screen-in {
    from {
        opacity: 0;
        transform: translateY(10px);
    }
    to {
        opacity: 1;
        transform: translateY(0);
    }
}

.eyebrow {
    margin: 0 0 8px;
    color: var(--indigo-bright);
    font-size: 12px;
    font-weight: 700;
    letter-spacing: 0.15em;
    text-transform: uppercase;
}

h1,
h2,
h3,
p {
    margin-top: 0;
}

h1 {
    margin-bottom: 14px;
    font-size: clamp(2rem, 4.3vw, 3.25rem);
    line-height: 1.08;
    letter-spacing: -0.045em;
}

h2 {
    margin-bottom: 10px;
    font-size: clamp(1.4rem, 3vw, 1.9rem);
    line-height: 1.2;
    letter-spacing: -0.03em;
}

h3 {
    margin-bottom: 4px;
    font-size: 1.25rem;
    letter-spacing: -0.02em;
}

.lead {
    max-width: 68ch;
    margin-bottom: 0;
    color: var(--text-soft);
    font-size: clamp(1rem, 1.6vw, 1.12rem);
    line-height: 1.7;
}

.welcome-hero {
    padding-bottom: 30px;
}

.meta-grid {
    display: grid;
    grid-template-columns: repeat(4, minmax(0, 1fr));
    gap: 12px;
    margin-bottom: 22px;
}

.meta-card {
    padding: 17px 18px;
    border: 1px solid var(--border);
    border-radius: var(--radius-sm);
    background: rgba(8, 13, 25, 0.48);
}

.meta-label {
    display: block;
    margin-bottom: 5px;
    color: var(--muted);
    font-size: 12px;
    letter-spacing: 0.02em;
}

.meta-card strong {
    font-size: clamp(1.08rem, 2vw, 1.3rem);
    letter-spacing: -0.02em;
}

.panel {
    padding: clamp(20px, 3vw, 30px);
    border: 1px solid var(--border);
    border-radius: var(--radius-md);
    background: rgba(11, 17, 32, 0.72);
}

.panel-heading {
    display: flex;
    align-items: flex-start;
    justify-content: space-between;
    gap: 24px;
}

.panel-heading h2 {
    margin-bottom: 0;
}

.panel-note {
    max-width: 38ch;
    margin: 2px 0 0;
    color: var(--muted);
    font-size: 13px;
    line-height: 1.55;
    text-align: right;
}

.difficulty-group {
    display: grid;
    grid-template-columns: repeat(3, minmax(0, 1fr));
    gap: 12px;
    margin: 24px 0 18px;
    padding: 0;
    border: 0;
}

.difficulty-option {
    position: relative;
    display: block;
    min-width: 0;
    cursor: pointer;
}

.difficulty-option input {
    position: absolute;
    width: 1px;
    height: 1px;
    opacity: 0;
    pointer-events: none;
}

.difficulty-card {
    display: flex;
    flex-direction: column;
    gap: 8px;
    min-height: 92px;
    padding: 16px;
    border: 1px solid var(--border);
    border-radius: var(--radius-sm);
    background: rgba(15, 23, 42, 0.68);
    transition:
        border-color 0.2s ease,
        background 0.2s ease,
        transform 0.2s ease,
        box-shadow 0.2s ease;
}

.difficulty-option:hover .difficulty-card {
    border-color: var(--border-strong);
    transform: translateY(-2px);
}

.difficulty-top {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 8px;
}

.difficulty-name {
    font-weight: 700;
    letter-spacing: -0.01em;
}

.difficulty-badge {
    padding: 2px 8px;
    border: 1px solid var(--border);
    border-radius: 999px;
    color: var(--muted);
    font-family: var(--font-mono);
    font-size: 11px;
}

.difficulty-detail {
    color: var(--muted);
    font-size: 12px;
    line-height: 1.4;
}

.difficulty-option input:checked + .difficulty-card {
    border-color: rgba(129, 140, 248, 0.8);
    background:
        linear-gradient(145deg,
            rgba(99, 102, 241, 0.2),
            rgba(139, 92, 246, 0.1));
    box-shadow:
        0 12px 32px rgba(79, 70, 229, 0.16),
        inset 0 0 0 1px rgba(129, 140, 248, 0.16);
}

.difficulty-option input:checked + .difficulty-card .difficulty-badge {
    border-color: rgba(165, 180, 252, 0.45);
    background: rgba(99, 102, 241, 0.24);
    color: #e0e7ff;
}

.difficulty-option input:focus-visible + .difficulty-card {
    outline: 2px solid var(--indigo-bright);
    outline-offset: 3px;
}

.settings-row {
    display: flex;
    flex-wrap: wrap;
    gap: 12px;
    margin-bottom: 18px;
}

.toggle {
    position: relative;
    flex: 1 1 260px;
    display: flex;
    align-items: flex-start;
    gap: 12px;
    padding: 14px 16px;
    border: 1px solid var(--border);
    border-radius: var(--radius-sm);
    background: rgba(15, 23, 42, 0.5);
    cursor: pointer;
    transition: border-color 0.2s ease, background 0.2s ease;
}

.toggle:hover {
    border-color: var(--border-strong);
    background: rgba(15, 23, 42, 0.78);
}

.toggle input {
    position: absolute;
    width: 1px;
    height: 1px;
    opacity: 0;
    pointer-events: none;
}

.toggle-track {
    position: relative;
    flex: 0 0 auto;
    width: 40px;
    height: 22px;
    margin-top: 2px;
    border-radius: 999px;
    background: #334155;
    transition: background 0.2s ease;
}

.toggle-thumb {
    position: absolute;
    top: 3px;
    left: 3px;
    width: 16px;
    height: 16px;
    border-radius: 50%;
    background: #cbd5e1;
    transition: transform 0.2s ease, background 0.2s ease;
}

.toggle input:checked + .toggle-track {
    background: var(--indigo);
}

.toggle input:checked + .toggle-track .toggle-thumb {
    transform: translateX(18px);
    background: #ffffff;
}

.toggle input:focus-visible + .toggle-track {
    outline: 2px solid var(--indigo-bright);
    outline-offset: 3px;
}

.toggle-copy {
    display: flex;
    flex-direction: column;
    gap: 2px;
    min-width: 0;
}

.toggle-copy strong {
    font-size: 14px;
    font-weight: 650;
}

.toggle-copy small {
    color: var(--muted);
    font-size: 12px;
    line-height: 1.45;
}

.selection-summary {
    margin: 0 0 18px;
    padding: 12px 15px;
    border-left: 3px solid var(--indigo-bright);
    border-radius: 0 10px 10px 0;
    background: rgba(99, 102, 241, 0.08);
    color: var(--text-soft);
    font-size: 13px;
    line-height: 1.55;
}

.btn {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    gap: 8px;
    min-height: 44px;
    padding: 11px 20px;
    border: 1px solid transparent;
    border-radius: 11px;
    font-size: 14px;
    font-weight: 650;
    line-height: 1.2;
    text-decoration: none;
    transition:
        transform 0.18s ease,
        background 0.18s ease,
        border-color 0.18s ease,
        box-shadow 0.18s ease,
        opacity 0.18s ease;
}

.btn:focus-visible {
    outline: 2px solid var(--indigo-bright);
    outline-offset: 3px;
}

.btn-primary {
    background: linear-gradient(135deg,
        #6366f1 0%, #7c3aed 100%);
    color: #ffffff;
    box-shadow:
        0 10px 24px rgba(79, 70, 229, 0.28),
        inset 0 1px 0 rgba(255, 255, 255, 0.16);
}

.btn-primary:hover:not(:disabled) {
    transform: translateY(-2px);
    box-shadow:
        0 14px 32px rgba(79, 70, 229, 0.36),
        inset 0 1px 0 rgba(255, 255, 255, 0.18);
}

.btn-secondary {
    border-color: var(--border);
    background: rgba(51, 65, 85, 0.72);
    color: var(--text);
}

.btn-secondary:hover:not(:disabled) {
    background: rgba(71, 85, 105, 0.85);
    border-color: rgba(148, 163, 184, 0.3);
}

.btn-ghost {
    border-color: transparent;
    background: transparent;
    color: var(--muted);
    padding-inline: 10px;
}

.btn-ghost:hover:not(:disabled) {
    background: rgba(148, 163, 184, 0.08);
    color: var(--text);
}

.btn-large {
    width: 100%;
    min-height: 52px;
    font-size: 15px;
}

.btn:disabled {
    opacity: 0.38;
    box-shadow: none;
    transform: none;
}

.quiz-topbar {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 16px;
    margin-bottom: 10px;
}

.timer {
    display: inline-flex;
    align-items: center;
    gap: 9px;
    padding: 10px 15px;
    border: 1px solid var(--border);
    border-radius: 999px;
    background: rgba(8, 13, 25, 0.72);
    color: var(--text-soft);
    transition:
        color 0.25s ease,
        border-color 0.25s ease,
        background 0.25s ease,
        box-shadow 0.25s ease;
}

.timer svg {
    width: 18px;
    height: 18px;
    fill: none;
    stroke: currentColor;
    stroke-width: 1.8;
    stroke-linecap: round;
    stroke-linejoin: round;
}

.timer-label {
    color: var(--muted);
    font-size: 12px;
}

.timer strong {
    color: var(--indigo-bright);
    font-family: var(--font-mono);
    font-size: 18px;
    font-variant-numeric: tabular-nums;
    letter-spacing: 0.02em;
}

.timer.is-warning {
    border-color: rgba(251, 191, 36, 0.45);
    background: var(--warning-soft);
    color: var(--warning);
    animation: timer-pulse 2s ease-in-out infinite;
}

.timer.is-warning strong {
    color: var(--warning);
}

.timer.is-critical {
    border-color: rgba(251, 113, 133, 0.55);
    background: var(--danger-soft);
    color: var(--danger);
    animation-duration: 1s;
}

.timer.is-critical strong {
    color: var(--danger);
}

@keyframes timer-pulse {
    0%, 100% { box-shadow: 0 0 0 0 rgba(251, 191, 36, 0); }
    50% { box-shadow: 0 0 0 5px rgba(251, 191, 36, 0.08); }
}

.timer-notice {
    min-height: 20px;
    margin: 0 0 12px;
    color: var(--warning);
    font-size: 12px;
    font-weight: 600;
    letter-spacing: 0.01em;
    text-align: right;
}

.progress-heading {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 16px;
    margin-bottom: 9px;
    color: var(--text-soft);
    font-size: 13px;
    font-weight: 600;
}

#progress-percentage {
    color: var(--indigo-bright);
    font-family: var(--font-mono);
    font-size: 12px;
}

.progress-track {
    height: 8px;
    margin-bottom: 26px;
    border-radius: 999px;
    background: rgba(51, 65, 85, 0.7);
    overflow: hidden;
}

#progress-bar {
    width: 0;
    height: 100%;
    border-radius: inherit;
    background: linear-gradient(90deg, #6366f1, #a78bfa);
    box-shadow: 0 0 14px rgba(129, 140, 248, 0.45);
    transition: width 0.3s ease;
}

.question-container {
    min-height: 240px;
}

.question-title {
    margin-bottom: 22px;
    font-size: clamp(1.35rem, 2.6vw, 1.85rem);
    line-height: 1.4;
    letter-spacing: -0.025em;
}

.question-image {
    display: block;
    max-width: 100%;
    max-height: 440px;
    margin: 0 auto 24px;
    object-fit: contain;
    border-radius: 14px;
    border: 1px solid var(--border);
    background: rgba(8, 13, 25, 0.5);
}

.question-title:focus {
    outline: none;
}

.options-fieldset {
    margin: 0;
    padding: 0;
    border: 0;
}

.options {
    display: grid;
    gap: 10px;
}

.option {
    position: relative;
    display: flex;
    align-items: flex-start;
    gap: 12px;
    padding: 15px 16px;
    border: 1px solid var(--border);
    border-radius: var(--radius-sm);
    background: rgba(15, 23, 42, 0.56);
    color: var(--text-soft);
    cursor: pointer;
    transition:
        border-color 0.18s ease,
        background 0.18s ease,
        transform 0.18s ease,
        color 0.18s ease;
}

.option:hover {
    border-color: var(--border-strong);
    background: rgba(30, 41, 59, 0.72);
    transform: translateX(2px);
}

.option input {
    position: absolute;
    width: 1px;
    height: 1px;
    opacity: 0;
    pointer-events: none;
}

.option-marker {
    position: relative;
    flex: 0 0 auto;
    width: 22px;
    height: 22px;
    margin-top: 1px;
    border: 1.5px solid rgba(148, 163, 184, 0.55);
    border-radius: 50%;
    background: rgba(8, 13, 25, 0.45);
    transition: border-color 0.18s ease, background 0.18s ease;
}

.option-marker::after {
    content: "";
    position: absolute;
    inset: 5px;
    border-radius: 50%;
    background: #ffffff;
    opacity: 0;
    transform: scale(0.4);
    transition: opacity 0.18s ease, transform 0.18s ease;
}

.option input:checked ~ .option-marker {
    border-color: var(--indigo-bright);
    background: var(--indigo);
}

.option input:checked ~ .option-marker::after {
    opacity: 1;
    transform: scale(1);
}

.option.is-selected {
    border-color: rgba(129, 140, 248, 0.75);
    background: linear-gradient(135deg,
        rgba(99, 102, 241, 0.17),
        rgba(139, 92, 246, 0.09));
    color: var(--text);
    box-shadow: inset 0 0 0 1px rgba(129, 140, 248, 0.12);
}

.option:focus-within {
    outline: 2px solid var(--indigo-bright);
    outline-offset: 2px;
}

.option-text {
    flex: 1;
    min-width: 0;
    overflow-wrap: anywhere;
}

.navigation {
    display: flex;
    align-items: center;
    gap: 10px;
    margin-top: 28px;
    padding-top: 22px;
    border-top: 1px solid var(--border);
}

#previous-btn {
    margin-right: auto;
}

.result-hero {
    display: flex;
    flex-direction: column;
    align-items: center;
    text-align: center;
    padding-bottom: 26px;
}

.result-hero h2 {
    margin-bottom: 22px;
    font-size: clamp(1.8rem, 4vw, 2.55rem);
}

.result-hero h2:focus {
    outline: none;
}

.score-ring {
    --score: 0;
    position: relative;
    width: 178px;
    height: 178px;
    margin-bottom: 22px;
    display: grid;
    place-items: center;
    border-radius: 50%;
    background:
        conic-gradient(from -90deg,
            var(--indigo-bright) calc(var(--score) * 1%),
            rgba(148, 163, 184, 0.13) 0);
    box-shadow:
        0 20px 50px rgba(79, 70, 229, 0.2),
        inset 0 0 0 1px rgba(255, 255, 255, 0.04);
}

.score-ring::before {
    content: "";
    position: absolute;
    inset: 12px;
    border-radius: 50%;
    background:
        radial-gradient(circle at 50% 35%,
            rgba(30, 41, 59, 0.94),
            rgba(9, 14, 27, 0.98));
    box-shadow: inset 0 0 0 1px rgba(148, 163, 184, 0.12);
}

.score-content {
    position: relative;
    z-index: 1;
    display: flex;
    flex-direction: column;
    align-items: center;
    line-height: 1;
}

.score-content strong {
    font-size: 2.7rem;
    letter-spacing: -0.06em;
}

.score-content span {
    margin-top: 7px;
    color: var(--muted);
    font-family: var(--font-mono);
    font-size: 13px;
}

.result-message {
    max-width: 62ch;
    margin-bottom: 0;
    color: var(--text-soft);
    font-size: 1.02rem;
}

.stats-grid {
    display: grid;
    grid-template-columns: repeat(4, minmax(0, 1fr));
    gap: 10px;
    margin-bottom: 24px;
}

.stat {
    padding: 14px 15px;
    border: 1px solid var(--border);
    border-radius: var(--radius-sm);
    background: rgba(8, 13, 25, 0.45);
}

.stat-label {
    display: block;
    margin-bottom: 4px;
    color: var(--muted);
    font-size: 11px;
    letter-spacing: 0.04em;
    text-transform: uppercase;
}

.stat strong {
    font-family: var(--font-mono);
    font-size: 1.3rem;
    letter-spacing: -0.03em;
}

.stat-correct strong { color: var(--success); }
.stat-incorrect strong { color: var(--danger); }
.stat-unanswered strong { color: var(--warning); }

.result-actions {
    display: flex;
    flex-wrap: wrap;
    justify-content: center;
    gap: 10px;
    padding-bottom: 34px;
    border-bottom: 1px solid var(--border);
}

.review {
    padding-top: 30px;
}

.review-heading {
    display: flex;
    align-items: flex-end;
    justify-content: space-between;
    gap: 20px;
    margin-bottom: 18px;
}

.review-heading p:last-child {
    max-width: 42ch;
    margin: 0;
    color: var(--muted);
    font-size: 12px;
    text-align: right;
}

.review-list {
    display: grid;
    gap: 12px;
}

.review-item {
    padding: 17px 18px;
    border: 1px solid var(--border);
    border-left: 3px solid var(--muted);
    border-radius: var(--radius-sm);
    background: rgba(8, 13, 25, 0.42);
}

.review-item.correct { border-left-color: var(--success); }
.review-item.incorrect { border-left-color: var(--danger); }
.review-item.unanswered { border-left-color: var(--warning); }

.review-header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 14px;
    margin-bottom: 10px;
}

.review-number {
    color: var(--muted);
    font-size: 11px;
    font-weight: 700;
    letter-spacing: 0.1em;
    text-transform: uppercase;
}

.review-status {
    padding: 3px 9px;
    border: 1px solid var(--border);
    border-radius: 999px;
    font-size: 11px;
    font-weight: 700;
    letter-spacing: 0.02em;
}

.review-item.correct .review-status {
    border-color: rgba(52, 211, 153, 0.35);
    background: var(--success-soft);
    color: var(--success);
}

.review-item.incorrect .review-status {
    border-color: rgba(251, 113, 133, 0.35);
    background: var(--danger-soft);
    color: var(--danger);
}

.review-item.unanswered .review-status {
    border-color: rgba(251, 191, 36, 0.35);
    background: var(--warning-soft);
    color: var(--warning);
}

.review-prompt {
    margin-bottom: 12px;
    color: var(--text);
    font-size: 15px;
    font-weight: 600;
    line-height: 1.5;
}

.review-options {
    display: grid;
    gap: 6px;
}

.review-option {
    display: flex;
    align-items: flex-start;
    gap: 9px;
    padding: 8px 10px;
    border: 1px solid transparent;
    border-radius: 8px;
    color: var(--muted);
    font-size: 13px;
    line-height: 1.45;
}

.review-option.correct {
    border-color: rgba(52, 211, 153, 0.28);
    background: var(--success-soft);
    color: #a7f3d0;
}

.review-option.wrong {
    border-color: rgba(251, 113, 133, 0.25);
    background: var(--danger-soft);
    color: #fecdd3;
}

.review-option-marker {
    flex: 0 0 auto;
    width: 18px;
    height: 18px;
    display: grid;
    place-items: center;
    border: 1px solid rgba(148, 163, 184, 0.4);
    border-radius: 50%;
    font-family: var(--font-mono);
    font-size: 10px;
    line-height: 1;
}

.review-option.correct .review-option-marker {
    border-color: var(--success);
    color: var(--success);
}

.review-option.wrong .review-option-marker {
    border-color: var(--danger);
    color: var(--danger);
}

.review-option-text {
    flex: 1;
    min-width: 0;
    overflow-wrap: anywhere;
}

.review-tags {
    display: flex;
    flex-wrap: wrap;
    gap: 5px;
    margin-left: auto;
}

.review-tag {
    padding: 1px 7px;
    border-radius: 999px;
    background: rgba(255, 255, 255, 0.08);
    font-size: 10px;
    font-weight: 700;
    letter-spacing: 0.02em;
    white-space: nowrap;
}

.site-footer {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 16px;
    padding: 0 6px 4px;
    color: rgba(148, 163, 184, 0.7);
    font-size: 11px;
    letter-spacing: 0.02em;
}

.site-footer strong {
    color: var(--text-soft);
}

.modal {
    position: fixed;
    inset: 0;
    z-index: 50;
    display: grid;
    place-items: center;
    padding: 20px;
}

.modal-backdrop {
    position: absolute;
    inset: 0;
    background: rgba(2, 6, 23, 0.72);
    backdrop-filter: blur(6px);
    -webkit-backdrop-filter: blur(6px);
    animation: fade-in 0.2s ease both;
}

.modal-card {
    position: relative;
    z-index: 1;
    width: min(460px, 100%);
    padding: 28px;
    border: 1px solid var(--border-strong);
    border-radius: var(--radius-md);
    background:
        linear-gradient(150deg,
            rgba(24, 34, 55, 0.98),
            rgba(10, 16, 30, 0.99));
    box-shadow: var(--shadow-lg);
    animation: modal-in 0.24s ease both;
}

@keyframes fade-in {
    from { opacity: 0; }
    to { opacity: 1; }
}

@keyframes modal-in {
    from {
        opacity: 0;
        transform: translateY(12px) scale(0.98);
    }
    to {
        opacity: 1;
        transform: translateY(0) scale(1);
    }
}

.modal-icon {
    width: 42px;
    height: 42px;
    display: grid;
    place-items: center;
    margin-bottom: 18px;
    border: 1px solid rgba(129, 140, 248, 0.3);
    border-radius: 12px;
    background: rgba(99, 102, 241, 0.14);
    color: var(--indigo-bright);
    font-weight: 800;
    font-size: 18px;
}

.modal-card h2 {
    margin-bottom: 8px;
}

.modal-card p {
    margin-bottom: 22px;
    color: var(--text-soft);
    font-size: 14px;
    line-height: 1.65;
}

.modal-actions {
    display: flex;
    flex-wrap: wrap;
    justify-content: flex-end;
    gap: 10px;
}

.noscript {
    position: fixed;
    inset: auto 20px 20px;
    margin: 0;
    padding: 14px 18px;
    border: 1px solid rgba(251, 191, 36, 0.4);
    border-radius: 10px;
    background: #1c1917;
    color: #fde68a;
    text-align: center;
    z-index: 60;
}

@media (max-width: 820px) {
    .meta-grid,
    .stats-grid {
        grid-template-columns: repeat(2, minmax(0, 1fr));
    }

    .panel-heading {
        flex-direction: column;
        gap: 4px;
    }

    .panel-note {
        max-width: none;
        text-align: left;
    }

    .review-heading {
        align-items: flex-start;
        flex-direction: column;
        gap: 4px;
    }

    .review-heading p:last-child {
        text-align: left;
    }
}

@media (max-width: 620px) {
    .page-shell {
        padding: 18px 14px 16px;
        gap: 16px;
    }

    .site-header {
        align-items: flex-start;
    }

    .brand-badge {
        display: none;
    }

    .screen {
        border-radius: 20px;
        padding: 22px 18px;
    }

    .welcome-hero {
        padding-bottom: 24px;
    }

    .meta-grid {
        gap: 8px;
    }

    .meta-card {
        padding: 13px 14px;
    }

    .difficulty-group {
        grid-template-columns: 1fr;
        margin-top: 18px;
    }

    .difficulty-card {
        min-height: 0;
        padding: 13px 14px;
    }

    .settings-row {
        flex-direction: column;
    }

    .toggle {
        flex-basis: 100%;
    }

    .quiz-topbar {
        align-items: flex-start;
        flex-direction: column-reverse;
        gap: 8px;
    }

    .timer {
        align-self: flex-end;
    }

    .timer-notice {
        text-align: left;
    }

    .question-container {
        min-height: 220px;
    }

    .option {
        padding: 13px 14px;
    }

    .navigation {
        flex-wrap: wrap;
    }

    #previous-btn {
        margin-right: 0;
    }

    .navigation .btn {
        flex: 1 1 auto;
    }

    .result-actions {
        flex-direction: column;
    }

    .result-actions .btn {
        width: 100%;
    }

    .score-ring {
        width: 154px;
        height: 154px;
    }

    .score-content strong {
        font-size: 2.3rem;
    }

    .review-option {
        flex-wrap: wrap;
    }

    .review-tags {
        width: 100%;
        margin-left: 27px;
    }

    .site-footer {
        flex-direction: column;
        align-items: flex-start;
        gap: 4px;
    }
}

@media (max-width: 400px) {
    .stats-grid {
        grid-template-columns: 1fr 1fr;
    }

    .meta-grid {
        grid-template-columns: 1fr 1fr;
    }

    .timer-label {
        display: none;
    }

    .navigation {
        flex-direction: column-reverse;
    }

    .navigation .btn {
        width: 100%;
    }
}

@media (prefers-reduced-motion: reduce) {
    html {
        scroll-behavior: auto;
    }

    *,
    *::before,
    *::after {
        animation-duration: 0.01ms !important;
        animation-iteration-count: 1 !important;
        transition-duration: 0.01ms !important;
    }
}

/* QuizForge learner screens: paper canvas, ink panels, citrus signal, vermilion feedback. */
:root {
  color-scheme: light;
  --bg:#f1f0e8; --bg-soft:#e8e9df; --surface:#fffdf6; --surface-strong:#fffdf6;
  --surface-raised:#e8ebdd; --border:#d6d8cd; --border-strong:#8a9d51;
  --text:#17282d; --text-soft:#43575a; --muted:#6f7c78;
  --indigo:#9fbd3f; --indigo-bright:#d7ee69; --violet:#547366;
  --success:#237354; --danger:#bd4735; --warning:#8d6414;
  --success-soft:#edf3dc; --danger-soft:#fff0e9; --warning-soft:#fff5df;
  --radius-sm:7px; --radius-md:10px; --radius-lg:12px;
  --shadow-lg:4px 5px 0 rgba(23,40,45,.07);
}
body { color:var(--text); background:#f1f0e8; background-attachment:scroll; }
body::before { display:none; }
.page-shell { width:min(1120px,100%); padding:24px clamp(16px,3vw,34px) 20px; gap:16px; }
.site-header { padding:2px 3px 8px; }
.brand-mark { color:#17282d; border-radius:4px; background:#d7ee69; box-shadow:none; }
.brand-name { color:#17282d; }
.brand-subtitle { color:#6f7c78; }
.brand-badge { color:#344b49; border-color:#d1d8c5; border-radius:4px; background:#e5e9d9; }
.quiz-container { justify-content:flex-start; }
.screen { padding:clamp(18px,3vw,30px); border:1px solid #d6d8cd; border-radius:8px; background:#fffdf6; box-shadow:3px 4px 0 rgba(23,40,45,.055); }
.screen::after { display:none; }
.eyebrow { color:#526b50; font-size:10px; letter-spacing:.12em; }
h1,h2,h3,.question-title,.review-prompt { color:#17282d; }
.welcome-hero { padding:clamp(26px,4vw,42px) 22px 28px; border-radius:6px; background:#17282d; text-align:left; }
.welcome-hero .eyebrow { color:#d7ee69; }
.welcome-hero h1 { color:#fffdf6; font-size:clamp(2rem,4.2vw,3.15rem); }
.welcome-hero .lead { color:#c8d2c9; }
.meta-grid { grid-template-columns:repeat(2,minmax(0,1fr)); gap:9px; margin:14px 0 17px; }
.meta-card { border-color:#d6d8cd; border-radius:6px; background:#f8f7f0; }
.meta-label { color:#697772; }
.meta-card strong { color:#17282d; }
.panel { border-color:#d6d8cd; border-radius:7px; background:#fffdf6; }
.panel-heading h2 { color:#17282d; }
.panel-note { color:#6f7c78; }
.selection-summary { border-left-color:#d7ee69; border-radius:0 4px 4px 0; background:#f0f3e5; color:#43575a; }
.btn { border-radius:5px; box-shadow:none; }
.btn:focus-visible,.option:focus-within { outline-color:#ef6547; }
.btn-primary { color:#17282d; background:#d7ee69; box-shadow:2px 2px 0 rgba(23,40,45,.12); }
.btn-primary:hover:not(:disabled) { background:#e2f594; box-shadow:2px 3px 0 rgba(23,40,45,.16); }
.btn-secondary { color:#25383c; border-color:#d3d8cf; background:#fffdf6; }
.btn-secondary:hover:not(:disabled) { border-color:#9eaa76; background:#f1f2e8; }
.btn-ghost { color:#52635e; }
.btn-ghost:hover:not(:disabled) { color:#17282d; background:#e8ebdd; }
.quiz-topbar { margin-bottom:12px; }
.timer { color:#43575a; border-color:#d6d8cd; border-radius:5px; background:#fffdf6; }
.timer-label { color:#6f7c78; }
.timer strong { color:#435f39; }
.timer.is-warning,.timer.is-critical { border-color:#e8b4a4; background:#fff0e9; color:#a74031; }
.timer.is-warning strong,.timer.is-critical strong { color:#a74031; }
.timer-notice { color:#9b4633; }
.progress-heading { color:#53635e; }
#progress-percentage { color:#425f37; }
.progress-track { height:6px; background:#dfe2d5; }
#progress-bar { background:#ef6547; box-shadow:none; }
.question-container { min-height:210px; }
.question-title { color:#17282d; font-size:clamp(1.4rem,2.5vw,2rem); line-height:1.38; }
.question-image { border-color:#d6d8cd; border-radius:6px; background:#f8f7f0; }
.option { color:#43575a; border-color:#d9dcd2; border-radius:5px; background:#fffefa; }
.option:hover { border-color:#8a9d51; background:#f8f9ef; transform:translateX(2px); }
.option-marker { border-color:#9ca8a0; border-radius:4px; background:#f8f7f0; }
.option-marker::after { border-radius:1px; background:#17282d; }
.option input:checked ~ .option-marker { border-color:#17282d; background:#d7ee69; }
.option.is-selected { color:#17282d; border-color:#b7ce5c; background:#f0f4dc; box-shadow:inset 3px 0 #d7ee69; }
.navigation { border-top-color:#dfe2d8; }
.result-hero { margin:-6px -6px 20px; padding:25px 18px; border-radius:6px; background:#17282d; }
.result-hero .eyebrow { color:#d7ee69; }
.result-hero h2 { color:#fffdf6; }
.result-message { color:#c8d2c9; }
.score-ring { background:conic-gradient(from -90deg,#ef6547 calc(var(--score)*1%),#415354 0); box-shadow:none; }
.score-ring::before { background:#17282d; box-shadow:inset 0 0 0 1px rgba(255,253,246,.15); }
.score-content strong { color:#fffdf6; }
.score-content span { color:#c4d0c8; }
.stat { border-color:#d8dbd1; border-radius:6px; background:#f8f7f0; }
.stat-label { color:#6f7c78; }
.stat strong { color:#17282d; }
.stat-correct strong { color:#237354; }
.stat-incorrect strong { color:#bd4735; }
.stat-unanswered strong { color:#8d6414; }
.result-actions { border-bottom-color:#dfe2d8; }
.review-heading p:last-child { color:#6f7c78; }
.review-item { border-color:#d8dbd1; border-radius:5px; background:#fffefa; }
.review-number { color:#6f7c78; }
.review-item.correct .review-status { border-color:#c6d99c; background:#edf3dc; color:#345f3f; }
.review-item.incorrect .review-status { border-color:#e8b8ac; background:#fff0e9; color:#9a4137; }
.review-item.unanswered .review-status { border-color:#efd599; background:#fff5df; color:#805b11; }
.review-option { color:#66756f; }
.review-option.correct { border-color:#c9d99a; background:#edf3dc; color:#345f3f; }
.review-option.wrong { border-color:#e8b8ac; background:#fff0e9; color:#99453b; }
.review-option-marker { border-color:#c2cbc2; }
.review-option.correct .review-option-marker { border-color:#237354; color:#237354; }
.review-option.wrong .review-option-marker { border-color:#bd4735; color:#bd4735; }
.review-tag { color:#43575a; background:#eceee4; }
.site-footer { color:#76827d; }
.site-footer strong { color:#43575a; }
.modal-backdrop { background:rgba(17,34,37,.62); backdrop-filter:blur(2px); }
.modal-card { border-color:#d6d8cd; border-radius:7px; background:#fffdf6; box-shadow:4px 5px 0 rgba(23,40,45,.1); }
.modal-icon { color:#17282d; border-color:#c3d65c; border-radius:5px; background:#e7f1b7; }
.modal-card h2 { color:#17282d; }
.modal-card p { color:#52635e; }
.noscript { border-color:#e8b4a4; border-radius:5px; background:#fff0e9; color:#8b382e; }
@media(max-width:820px) {
  .meta-grid,.stats-grid { grid-template-columns:repeat(2,minmax(0,1fr)); }
  .panel-heading { flex-direction:column; gap:5px; }
  .panel-note { max-width:none; text-align:left; }
  .review-heading { align-items:flex-start; flex-direction:column; gap:5px; }
  .review-heading p:last-child { text-align:left; }
}
@media(max-width:620px) {
  .page-shell { padding:14px 12px 16px; gap:13px; }
  .site-header { align-items:center; gap:8px; }
  .screen { padding:15px 13px; border-radius:6px; }
  .welcome-hero { padding:24px 16px 21px; }
  .welcome-hero h1 { font-size:clamp(1.8rem,8vw,2.4rem); }
  .meta-grid { gap:7px; }
  .meta-card { padding:11px 12px; }
  .panel { padding:15px; }
  .quiz-topbar { align-items:center; flex-direction:row; }
  .timer { padding:8px 10px; }
  .result-hero { margin:-2px -1px 16px; padding:20px 12px; }
  .review-item { padding:13px 12px; }
}
)CSS";

    file.flush();

    if (!file) {
        throw runtime_error(
            "Failed writing " + outputPath.string()
        );
    }
}

// Generate JavaScript quiz data and functionality
void CodeGenerator::generateJS(
    const Quiz& quiz,
    const string& directory
) {

    const fs::path outputPath = fs::path(directory) / "script.js";
    ofstream file(outputPath);

    if (!file.is_open()) {
        throw runtime_error(
            "Cannot create " + outputPath.string()
        );
    }

    file << "\"use strict\";\n\n";
    file << "(() => {\n";
    file << "    const quizData = Object.freeze({\n";
    file << "        defaultDifficulty: \"" << escapeJS(quiz.difficulty) << "\",\n";
    file << "        shuffleQuestions: " << (quiz.shuffleQuestions ? "true" : "false") << ",\n";
    file << "        shuffleOptions: " << (quiz.shuffleOptions ? "true" : "false") << ",\n";
    file << "        secondsPerQuestion: Object.freeze({ EASY: 30, MEDIUM: 60, HARD: 90 }),\n";
    file << "        questions: [\n";

    for (size_t i = 0; i < quiz.questions.size(); i++) {

        const Question& question = quiz.questions[i];

        file << "            {\n";
        file << "                prompt: \"" << escapeJS(question.prompt) << "\",\n";
        file << "                image: \"" << escapeJS(question.imageData) << "\",\n";
        file << "                imageAlt: \"" << escapeJS(question.imageAlt) << "\",\n";
        file << "                options: [";

        for (size_t j = 0; j < question.options.size(); j++) {

            if (j > 0) {
                file << ", ";
            }

            file << "\"" << escapeJS(question.options[j]) << "\"";
        }

        file << "],\n";
        file << "                answer: " << question.answerIndex << "\n";
        file << "            }";

        if (i + 1 < quiz.questions.size()) {
            file << ",";
        }

        file << "\n";
    }

    file << "        ]\n";
    file << "    });\n\n";

    file << R"JS(    const elements = {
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
)JS";

    file.flush();

    if (!file) {
        throw runtime_error(
            "Failed writing " + outputPath.string()
        );
    }
}
