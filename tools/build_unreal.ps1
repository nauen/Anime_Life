param(
    [ValidateSet("Editor", "Server", "Game")]
    [string]$Target = "Editor",
    [ValidateSet("Win64", "Linux")]
    [string]$Platform = "Win64",
    [ValidateSet("Development", "DebugGame", "Shipping")]
    [string]$Configuration = "Development"
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$project = Join-Path $root "Unreal/AnimeLife.uproject"
$engine = $env:UE_ENGINE_ROOT
if (-not $engine) {
    throw "Set UE_ENGINE_ROOT to the installed Unreal Engine 5.5 root (directory containing Engine/Build/BatchFiles)."
}
$batchFiles = Join-Path $engine "Engine/Build/BatchFiles"
if ($IsWindows -or $env:OS -eq "Windows_NT") {
    $script = Join-Path $batchFiles "Build.bat"
    if (-not (Test-Path $script)) { throw "Unreal Build.bat not found: $script" }
    $build = "AnimeLife$Target"
    if ($Target -eq "Game") { $build = "AnimeLife" }
    & $script $build $Platform $Configuration "-Project=$project" "-WaitMutex" "-NoHotReloadFromIDE"
} else {
    $script = Join-Path $batchFiles "RunUAT.sh"
    if (-not (Test-Path $script)) { throw "Unreal RunUAT.sh not found: $script" }
    $build = "AnimeLife$Target"
    if ($Target -eq "Game") { $build = "AnimeLife" }
    & $script BuildCookRun "-project=$project" "-platform=$Platform" "-clientconfig=$Configuration" "-build" "-skipcook" "-skipstage" "-nop4" "-unattended"
}
if ($LASTEXITCODE -ne 0) { throw "Unreal build failed (exit code $LASTEXITCODE)." }
Write-Host "Unreal build command completed successfully."
