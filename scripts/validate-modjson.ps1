$mod = "./mod.json"
$template = "./mod.template.json"
if (Test-Path $template) {
    $update = -not (Test-Path $mod)
    if (-not $update) { $update = (Get-Item $template).LastWriteTime -gt (Get-Item $mod).LastWriteTime }
    if ($update) {
        qpm qmod manifest
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
} elseif (-not (Test-Path $mod)) {
    Write-Error "mod.json and mod.template.json were not present"
    exit 1
}
if (-not (Test-Path $mod)) { Write-Error "QPM did not generate mod.json"; exit 1 }
