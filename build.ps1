param([string]$Compiler = "g++")
$ErrorActionPreference = "Stop"
Push-Location $PSScriptRoot
try {
  New-Item -ItemType Directory -Force -Path build | Out-Null
  & $Compiler -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude -Itests src/main.cpp -o build/ride.exe
  if ($LASTEXITCODE -ne 0) { throw "Compilation failed" }
  & ./build/ride.exe test
  if ($LASTEXITCODE -ne 0) { throw "Tests failed" }
} finally { Pop-Location }
