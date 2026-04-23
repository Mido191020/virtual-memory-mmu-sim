Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

Write-Host "--- Running Regression Checks ---"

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

# Regression 1: m3 batch stats are deterministic for current built-in scenario
$m3Output = "1`n0" | .\build\paging_sim_m3.exe

$hitsLine = ($m3Output | Select-String -Pattern '^TLB Hits:' | Select-Object -Last 1).Line
$missesLine = ($m3Output | Select-String -Pattern '^TLB Misses:' | Select-Object -Last 1).Line

if (-not $hitsLine -or -not $missesLine) {
    Write-Error "[FAIL] Could not parse m3 TLB stats."
    exit 1
}

$hits = [int]($hitsLine -replace 'TLB Hits:\s*', '')
$misses = [int]($missesLine -replace 'TLB Misses:\s*', '')

if ($hits -ne 1 -or $misses -ne 5) {
    Write-Error "[FAIL] Unexpected m3 stats. Expected Hits=1 Misses=5, got Hits=$hits Misses=$misses."
    exit 1
}

Write-Host "[PASS] m3 deterministic stats check (Hits=1, Misses=5)."

# Regression 2: m4 still performs one eviction in built-in scenario
$m4Output = .\build\paging_sim_m4.exe
$evictLine = ($m4Output | Select-String -Pattern '\[EVICT\]' | Select-Object -Last 1).Line

if (-not $evictLine) {
    Write-Error "[FAIL] m4 eviction trace not found."
    exit 1
}

Write-Host "[PASS] m4 eviction trace check."

# Regression 3: m3 OOM path still surfaces explicit out-of-RAM error
$stressLines = New-Object System.Collections.Generic.List[string]
for ($i = 0; $i -lt 33; $i++) {
    $address = ('0x{0:X}' -f (($i + 1) * 4096))
    $stressLines.Add("2")
    $stressLines.Add("W 1 $address")
    $stressLines.Add("Z")
}
$stressLines.Add("0")
$stressInput = $stressLines -join "`n"
$stressOutput = $stressInput | .\build\paging_sim_m3.exe
$oomLine = ($stressOutput | Select-String -Pattern 'CRITICAL ERROR: Out of RAM!' | Select-Object -Last 1).Line
if (-not $oomLine) {
    Write-Error "[FAIL] m3 OOM path did not emit expected error."
    exit 1
}
Write-Host "[PASS] m3 OOM behavior check."

# Regression 4: repeated m4 runs consistently emit an eviction trace
for ($run = 1; $run -le 3; $run++) {
    $runOut = .\build\paging_sim_m4.exe
    $runEvict = ($runOut | Select-String -Pattern '\[EVICT\]' | Select-Object -Last 1).Line
    if (-not $runEvict) {
        Write-Error "[FAIL] m4 eviction trace missing on run $run."
        exit 1
    }
}
Write-Host "[PASS] repeated m4 eviction trace check."
Write-Host "--- Regression Checks Passed ---"
