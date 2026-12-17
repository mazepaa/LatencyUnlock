Param([Parameter(Mandatory=$false)][String] $qmodName="")
$modPath = "./mod.json"
& "$PSScriptRoot/validate-modjson.ps1"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$manifest = Get-Content $modPath -Raw | ConvertFrom-Json
if ([string]::IsNullOrWhiteSpace($qmodName)) { $qmodName = $manifest.name }
$files = @($modPath)
foreach ($name in @($manifest.modFiles) + @($manifest.lateModFiles) + @($manifest.libraryFiles)) {
    $candidate = "./build/$name"
    if (-not (Test-Path $candidate)) { $candidate = "./extern/libs/$name" }
    if (-not (Test-Path $candidate)) { Write-Error "Missing QMOD file: $name"; exit 1 }
    $files += $candidate
}
$zip = "$qmodName.zip"
$qmod = "$qmodName.qmod"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path $files -DestinationPath $zip
Move-Item $zip $qmod -Force
