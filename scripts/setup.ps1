$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
if (-not (Get-Command node -ErrorAction SilentlyContinue)) { throw 'Install Node.js 20 or newer.' }
npm install
if (Get-Command arduino-cli -ErrorAction SilentlyContinue) {
  arduino-cli core update-index
  arduino-cli core install arduino:avr
} else { Write-Host 'Install Arduino CLI from https://arduino.github.io/arduino-cli/latest/installation/ then run: arduino-cli core install arduino:avr' }
Write-Host 'Setup complete. Run scripts/launch.ps1.'
