param(
	[string]$Port="",
	[switch]$Erase
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command pio -ErrorAction SilentlyContinue)) {
	Write-Host "PlatformIO Core (pio) not found. Installing via pip..."
	python -m pip install -U platformio --user | Out-Host
}

$env:PLATFORMIO_DISABLE_PROGRESSBAR = 1

$extra = @()
if ($Port) { $extra += "-e"; $extra += "esp32dev"; $extra += "-t"; $extra += "upload"; $extra += "--upload-port"; $extra += $Port }
else { $extra += "-t"; $extra += "upload"; $extra += "-e"; $extra += "esp32dev" }
if ($Erase) { $extra += "--erase" }

pio run $extra | Tee-Object -Variable output | Out-Host
if ($LASTEXITCODE -ne 0) { throw "Upload failed" }
