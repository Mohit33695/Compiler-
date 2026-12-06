@echo off
cd /d "%~dp0"
python quizforge_runner.py
if errorlevel 1 pause
