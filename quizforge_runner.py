#!/usr/bin/env python3
"""Local bridge between Creator Studio and the QuizForge compiler."""

from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit
import json
import re
import subprocess
import webbrowser
import zipfile

ROOT = Path(__file__).resolve().parent
COMPILER = ROOT / "build" / "quizforge.exe"
PORT = 8765
MAX_SOURCE_BYTES = 4 * 1024 * 1024


class QuizForgeHandler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(ROOT), **kwargs)

    def do_POST(self):
        if urlsplit(self.path).path != "/api/compile":
            self.send_error(404)
            return

        try:
            length = int(self.headers.get("Content-Length", "0"))
            if length <= 0 or length > MAX_SOURCE_BYTES:
                raise ValueError("Quiz source is empty or larger than 4 MB.")
            source = self.rfile.read(length).decode("utf-8-sig")
            generated = ROOT / "generated"
            source_dir = generated / "sources"
            source_dir.mkdir(parents=True, exist_ok=True)

            match = re.search(r'^QUIZ\s+"((?:[^"\\]|\\.)*)"', source, re.MULTILINE)
            title = match.group(1) if match else "quiz"
            slug = re.sub(r"[^A-Za-z0-9_-]+", "-", title).strip("-_")[:60] or "quiz"
            quiz_file = source_dir / f"{slug}.quiz"
            output_dir = generated / slug
            quiz_file.write_text(source, encoding="utf-8")

            if not COMPILER.is_file():
                raise RuntimeError("QuizForge is not built yet. Run the build command from the setup instructions first.")
            compiled = subprocess.run(
                [str(COMPILER), str(quiz_file), "--output", str(output_dir), "--no-ast", "--quiet"],
                cwd=ROOT,
                capture_output=True,
                text=True,
                timeout=60,
            )
            if compiled.returncode:
                raise RuntimeError((compiled.stderr or compiled.stdout or "The compiler could not build this quiz.").strip())

            archive = generated / f"{slug}.zip"
            with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as package:
                for name in ("index.html", "style.css", "script.js"):
                    package.write(output_dir / name, arcname=name)

            self.send_json(200, {"url": f"/generated/{slug}/index.html", "slug": slug})
        except (ValueError, UnicodeDecodeError, OSError, subprocess.SubprocessError, RuntimeError) as error:
            self.send_json(400, {"error": str(error)})

    def send_json(self, status, payload):
        data = json.dumps(payload).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def log_message(self, format, *args):
        print("[QuizForge] " + format % args)


if __name__ == "__main__":
    address = f"http://127.0.0.1:{PORT}/creator.html"
    server = ThreadingHTTPServer(("127.0.0.1", PORT), QuizForgeHandler)
    print("QuizForge Runner is ready.")
    print(f"Creator Studio: {address}")
    print("Keep this window open while creating quizzes. Press Ctrl+C to stop.")
    webbrowser.open(address)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nQuizForge Runner stopped.")
    finally:
        server.server_close()
