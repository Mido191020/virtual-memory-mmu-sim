Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

Write-Host "--- Running PowerShell Smoke Tests ---"

$repoRoot = Split-Path -Parent $PSScriptRoot
Set-Location $repoRoot

$gpp = Get-Command g++ -ErrorAction SilentlyContinue
if (-not $gpp) {
    Write-Error "g++ not found in PATH."
    exit 1
}

if (-not (Test-Path ".\build")) {
    New-Item -ItemType Directory -Path ".\build" | Out-Null
}

g++ -std=c++17 .\src\main_m3.cpp -o .\build\paging_sim_m3.exe
g++ -std=c++17 .\src\main_m4.cpp -o .\build\paging_sim_m4.exe

try {
    "0" | .\build\paging_sim_m3.exe | Out-Null
    Write-Host "[PASS] Milestone 3 runs successfully."
} catch {
    Write-Error "[FAIL] Milestone 3 crashed."
    exit 1
}

try {
    .\build\paging_sim_m4.exe | Out-Null
    Write-Host "[PASS] Milestone 4 runs successfully."
} catch {
    Write-Error "[FAIL] Milestone 4 crashed."
    exit 1
}

Write-Host "--- All Tests Passed ---"
