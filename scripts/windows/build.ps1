param(
	[switch]$VerboseOutput
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command pio -ErrorAction SilentlyContinue)) {
	Write-Host "PlatformIO Core (pio) not found. Installing via pip..."
	python -m pip install -U platformio --user | Out-Host
}

$env:PLATFORMIO_DISABLE_PROGRESSBAR = 1

if ($VerboseOutput) { $env:PLATFORMIO_SETTING_ENABLE_PROMPTS = "false" }

pio run | Tee-Object -Variable output | Out-Host
if ($LASTEXITCODE -ne 0) { throw "Build failed" }
