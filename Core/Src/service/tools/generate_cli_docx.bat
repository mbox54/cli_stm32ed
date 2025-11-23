@echo off
REM Batch wrapper to create venv, install deps and run generator (Windows)
SET TOOLDIR=%~dp0
PUSHD %TOOLDIR%
IF EXIST .venv_cli_docgen\Scripts\python.exe (
    SET VENVPY=.venv_cli_docgen\Scripts\python.exe
) ELSE (
    REM try to create venv with python in PATH
    where python >nul 2>nul
    IF ERRORLEVEL 1 (
        echo Python not found in PATH. Please install Python or run from PowerShell.
        POPD
        EXIT /B 1
    )
    python -m venv .venv_cli_docgen
    IF ERRORLEVEL 1 (
        echo Failed to create virtual environment
        POPD
        EXIT /B 2
    )
    SET VENVPY=.venv_cli_docgen\Scripts\python.exe
)
%VENVPY% -m ensurepip --upgrade
%VENVPY% -m pip install --upgrade pip
%VENVPY% -m pip install python-docx Pillow
%VENVPY% generate_cli_docx.py
IF ERRORLEVEL 1 (
    echo Generator script failed
    POPD
    EXIT /B 3
)
POPD
EXIT /B 0
