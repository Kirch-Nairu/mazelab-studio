param([ValidateSet('uno','nano')][string]$Board='uno',[string]$Port='')
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
if (-not (Get-Command arduino-cli -ErrorAction SilentlyContinue)) { throw 'Arduino CLI is required. Run scripts/setup.ps1.' }
$fqbn=if($Board -eq 'uno'){'arduino:avr:uno'}else{'arduino:avr:nano'}
arduino-cli compile --fqbn $fqbn firmware/MazeLab
if($LASTEXITCODE -ne 0){throw 'Compilation failed'}
if($Port){arduino-cli upload -p $Port --fqbn $fqbn firmware/MazeLab;if($LASTEXITCODE -ne 0){throw 'Upload failed'}}
