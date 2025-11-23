# PowerShell wrapper to ensure venv, install deps, run generator
# Usage (from project):
#   .\generate_cli_docx.ps1
# Or to bypass policy:
#   powershell -ExecutionPolicy Bypass -File .\generate_cli_docx.ps1

$RepoRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$ToolsDir = $RepoRoot
$VenvDir = Join-Path $RepoRoot '.venv_cli_docgen'
$VenvPy = Join-Path $VenvDir 'Scripts\python.exe'
$Generator = Join-Path $ToolsDir 'generate_cli_docx.py'

Write-Host "Tools dir: $ToolsDir"

# Find system python
$sysPython = $null
foreach ($name in @('C:/msys64/ucrt64/bin/python3.12.exe','python3.12','python3','python')) {
    try {
        $cmd = Get-Command $name -ErrorAction Stop
        if ($cmd) { $sysPython = $cmd.Source; break }
    } catch { }
}

if (-not $sysPython) {
    Write-Error "Python not found in PATH and default locations. Please install Python or add it to PATH."
    exit 1
}
Write-Host "Using system Python: $sysPython"

# Create venv if missing
if (-not (Test-Path $VenvPy)) {
    Write-Host "Creating virtual environment in $VenvDir..."
    & $sysPython -m venv $VenvDir
    if ($LASTEXITCODE -ne 0) { Write-Error "Failed to create venv"; exit 2 }
}

# Ensure pip and upgrade inside venv
$VenvPip = Join-Path $VenvDir 'Scripts\pip.exe'
if (-not (Test-Path $VenvPip)) {
    Write-Host "Bootstrapping pip in venv..."
    & $VenvPy -m ensurepip --upgrade
    if ($LASTEXITCODE -ne 0) { Write-Warning "ensurepip returned non-zero; continuing" }
}

# Upgrade pip and install deps
Write-Host "Upgrading pip and installing python-docx Pillow into venv (user not used)..."
& $VenvPy -m pip install --upgrade pip
if ($LASTEXITCODE -ne 0) { Write-Warning "pip upgrade failed" }
& $VenvPy -m pip install python-docx Pillow
if ($LASTEXITCODE -ne 0) { Write-Error "Failed to install required packages in venv"; exit 3 }

# Run generator
Write-Host "Running generator: $Generator"
& $VenvPy $Generator
$rc = $LASTEXITCODE
if ($rc -ne 0) { Write-Error "Generator script exited with code $rc"; exit $rc }

Write-Host "Done. Output DOCX should be in the same folder as the markdown file."