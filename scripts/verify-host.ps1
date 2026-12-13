$qemu = "C:\Program Files\qemu\qemu-system-x86_64.exe"

if (-not (Test-Path $qemu)) {
    Write-Host "FAIL: QEMU is not installed."
    exit 1
}

& $qemu --version
if ($LASTEXITCODE -ne 0) {
    Write-Host "FAIL: QEMU executable did not respond."
    exit 1
}

$qcc = Get-Command qcc -ErrorAction SilentlyContinue
if ($qcc) {
    Write-Host "PASS: qcc=$($qcc.Source)"
} else {
    Write-Host "BLOCKED: qcc is unavailable until QNX SDP 8.0 is licensed and sourced."
}

node scripts\validate_source.mjs
