param(
    [string]$QnxImage = ""
)

$ErrorActionPreference = "Stop"
$qemu = "C:\Program Files\qemu\qemu-system-x86_64.exe"

if (-not (Test-Path $qemu)) {
    throw "QEMU was not found at $qemu."
}

if ([string]::IsNullOrWhiteSpace($QnxImage)) {
    Write-Host "No QNX image supplied."
    Write-Host "Run mkqnximage --run inside the licensed QNX SDP 8.0 shell, or pass -QnxImage <image-folder>."
    exit 2
}

Write-Host "QNX Detring QEMU launcher"
& $qemu -name "QNX Detring" -m 512 -smp 2 -accel tcg -display sdl -monitor stdio
