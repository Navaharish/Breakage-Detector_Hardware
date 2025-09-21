param(
	[string]$Port = ""
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command pio -ErrorAction SilentlyContinue)) {
	Write-Host "PlatformIO Core (pio) not found. Installing via pip..."
	python -m pip install -U platformio --user | Out-Host
}

$env:PLATFORMIO_DISABLE_PROGRESSBAR = 1

$extra = @()
if ($Port) { $extra += "--port"; $extra += $Port }

pio device monitor --baud 115200 @extra
