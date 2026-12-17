Param(
    [Parameter(Mandatory=$false)][Switch] $clean,
    [Parameter(Mandatory=$false)][Switch] $help
)
if ($help) { Write-Output "Build LatencyUnlock native library."; exit }
if ($clean -and (Test-Path "build")) { Remove-Item build -Recurse -Force }
if (-not (Test-Path "build")) { New-Item -Path build -ItemType Directory | Out-Null }
cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -B build
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build build
exit $LASTEXITCODE
