import { spawn } from "node:child_process";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";

const chromePath = "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe";
const url = "http://127.0.0.1:8765/";
const outputDirectory = path.resolve("docs", "screenshots");
const debugPort = 9333;
const userDataDir = fs.mkdtempSync(path.join(os.tmpdir(), "quizforge-chrome-"));

fs.mkdirSync(outputDirectory, { recursive: true });

const sleep = (milliseconds) =>
    new Promise((resolve) => setTimeout(resolve, milliseconds));

class CdpClient {
    constructor(webSocketUrl) {
        this.webSocketUrl = webSocketUrl;
        this.nextId = 1;
        this.pending = new Map();
    }

    async connect() {
        this.socket = new WebSocket(this.webSocketUrl);

        await new Promise((resolve, reject) => {
            this.socket.addEventListener("open", resolve, { once: true });
            this.socket.addEventListener("error", reject, { once: true });
        });

        this.socket.addEventListener("message", (event) => {
            const message = JSON.parse(event.data);

            if (message.id && this.pending.has(message.id)) {
                const { resolve, reject } = this.pending.get(message.id);
                this.pending.delete(message.id);

                if (message.error) {
                    reject(new Error(JSON.stringify(message.error)));
                }
                else {
                    resolve(message.result);
                }
            }
        });
    }

    send(method, params = {}) {
        const id = this.nextId++;
        const payload = JSON.stringify({ id, method, params });

        return new Promise((resolve, reject) => {
            this.pending.set(id, { resolve, reject });
            this.socket.send(payload);
        });
    }

    close() {
        this.socket.close();
    }
}

async function waitForChrome() {
    for (let attempt = 0; attempt < 80; attempt++) {
        try {
            const response = await fetch(
                `http://127.0.0.1:${debugPort}/json/version`
            );

            if (response.ok) {
                return;
            }
        }
        catch {
            // Chrome is still starting.
        }

        await sleep(150);
    }

    throw new Error("Chrome remote debugging endpoint did not start.");
}

async function evaluate(client, expression) {
    const result = await client.send("Runtime.evaluate", {
        expression,
        returnByValue: true,
        awaitPromise: true
    });

    if (result.exceptionDetails) {
        throw new Error(JSON.stringify(result.exceptionDetails));
    }

    return result.result.value;
}

async function screenshot(client, fileName) {
    const metrics = await client.send("Page.getLayoutMetrics");
    const width = Math.ceil(metrics.cssContentSize.width);
    const height = Math.max(900, Math.ceil(metrics.cssContentSize.height));

    const capture = await client.send("Page.captureScreenshot", {
        format: "png",
        captureBeyondViewport: true,
        fromSurface: true,
        clip: {
            x: 0,
            y: 0,
            width,
            height,
            scale: 1
        }
    });

    const outputPath = path.join(outputDirectory, fileName);

    fs.writeFileSync(outputPath, Buffer.from(capture.data, "base64"));

    console.log(`${fileName}: ${width}x${height}`);
}

const chrome = spawn(chromePath, [
    "--headless=new",
    "--disable-gpu",
    "--hide-scrollbars",
    "--no-sandbox",
    "--no-first-run",
    "--no-default-browser-check",
    "--force-device-scale-factor=1",
    `--remote-debugging-port=${debugPort}`,
    `--user-data-dir=${userDataDir}`,
    "about:blank"
], {
    stdio: "ignore"
});

try {
    await waitForChrome();

    const targetResponse = await fetch(
        `http://127.0.0.1:${debugPort}/json/new?${encodeURIComponent(url)}`,
        { method: "PUT" }
    );

    if (!targetResponse.ok) {
        throw new Error("Could not create a Chrome page target.");
    }

    const target = await targetResponse.json();
    const client = new CdpClient(target.webSocketDebuggerUrl);

    await client.connect();
    await client.send("Page.enable");
    await client.send("Runtime.enable");
    await client.send("Emulation.setDeviceMetricsOverride", {
        width: 1440,
        height: 1200,
        deviceScaleFactor: 1,
        mobile: false
    });

    await sleep(1200);
    await screenshot(client, "welcome.png");

    await evaluate(client, `
        document.getElementById("start-btn").click();
        (() => {
            const target = Array.from(document.querySelectorAll(".option"))
                .find((label) => label.querySelector(".option-text").textContent === "A programming language");
            if (target) target.querySelector('input[name="answer"]').click();
        })();
    `);

    await sleep(900);
    await screenshot(client, "quiz.png");

    await evaluate(client, `
        (() => {
            const choicesByPrompt = {
                "What is C++?": "A programming language",
                "Which keyword declares a value that cannot be modified after initialization?": "const",
                "Which header file provides std::vector?": "<vector>",
                "Which operator is used to access a member through a pointer?": "."
            };

            for (let step = 0; step < 5; step++) {
                const prompt = document.querySelector(".question-title").textContent;
                const choice = choicesByPrompt[prompt];

                if (choice) {
                    const target = Array.from(document.querySelectorAll(".option"))
                        .find((label) => label.querySelector(".option-text").textContent === choice);

                    if (!target) {
                        throw new Error("Could not find the option for: " + prompt);
                    }

                    target.querySelector('input[name="answer"]').click();
                }

                if (step < 4) {
                    document.getElementById("next-btn").click();
                }
            }

            document.getElementById("submit-btn").click();
            document.getElementById("modal-confirm-btn").click();
        })();
    `);

    await sleep(900);
    await screenshot(client, "result.png");

    await client.send("Emulation.setDeviceMetricsOverride", {
        width: 390,
        height: 844,
        deviceScaleFactor: 1,
        mobile: true
    });

    await client.send("Page.navigate", { url });
    await sleep(1200);
    await screenshot(client, "welcome-mobile.png");

    client.close();
}
finally {
    chrome.kill();

    await sleep(500);

    try {
        fs.rmSync(userDataDir, { recursive: true, force: true });
    }
    catch {
        // Temporary Chrome files can be locked briefly on Windows.
    }
}
