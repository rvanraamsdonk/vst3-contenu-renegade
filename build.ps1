# Build Renegade on Windows and install the VST3 for Cubase.
#   build.cmd            pull main, build, test, install
#   build.cmd -Setup     one-time (asks for admin): make the install folder writable for you
#   build.cmd -NoPull    build the code as it is on disk
#   build.cmd -NoTests   skip the tests
#   build.cmd -Auto      switch on automatic builds: every 5 minutes, when main has changed and Cubase is closed
#   build.cmd -AutoOff   switch automatic builds off
param([switch]$Setup, [switch]$NoPull, [switch]$NoTests, [switch]$Auto, [switch]$AutoOff)

$ErrorActionPreference = 'Stop'
$repo     = $PSScriptRoot
$vst3Root = Join-Path $env:CommonProgramFiles 'VST3'
$dest     = Join-Path $vst3Root 'Renegade'
$built    = Join-Path $repo 'build\Renegade_artefacts\Release\VST3\Renegade.vst3'

function Step($text) { Write-Host "`n== $text" -ForegroundColor Cyan }
function Fail($text) { Write-Host "`nFAILED: $text" -ForegroundColor Red; exit 1 }

if ($Setup) {
    # Runs elevated: create the folder, give this user modify rights, remove a hand-copied install.
    $cmd = "New-Item -ItemType Directory -Force '$dest' | Out-Null; " +
           "icacls '$dest' /grant '${env:USERDOMAIN}\${env:USERNAME}:(OI)(CI)M' | Out-Null; " +
           "if (Test-Path '$vst3Root\Renegade.vst3') { Remove-Item -Recurse -Force '$vst3Root\Renegade.vst3' }; " +
           "if (Test-Path '$vst3Root\Scoundrel') { Remove-Item -Recurse -Force '$vst3Root\Scoundrel' }"   # the name before 1.0
    Start-Process powershell -Verb RunAs -Wait -ArgumentList '-NoProfile', '-Command', $cmd
    Unregister-ScheduledTask -TaskName 'Scoundrel auto build' -Confirm:$false -ErrorAction SilentlyContinue   # old name
    if (Test-Path $dest) { Write-Host "Install folder ready: $dest" -ForegroundColor Green }
    else { Fail "setup did not create $dest" }
    exit 0
}

$taskName = 'Renegade auto build'
if ($AutoOff) {
    Unregister-ScheduledTask -TaskName $taskName -Confirm:$false -ErrorAction SilentlyContinue
    Write-Host 'Automatic builds are off.' -ForegroundColor Green
    exit 0
}
if ($Auto) {
    if (-not (Test-Path $dest)) { Fail "install folder missing. Run '.\build.cmd -Setup' once first." }
    $action   = New-ScheduledTaskAction -Execute 'wscript.exe' -Argument "`"$repo\auto-build.vbs`"" -WorkingDirectory $repo
    $trigger  = New-ScheduledTaskTrigger -Once -At (Get-Date).AddMinutes(1) -RepetitionInterval (New-TimeSpan -Minutes 5)
    $settings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -StartWhenAvailable `
                    -MultipleInstances IgnoreNew -ExecutionTimeLimit (New-TimeSpan -Hours 1)
    Register-ScheduledTask -TaskName $taskName -Action $action -Trigger $trigger -Settings $settings -Force | Out-Null
    Write-Host "Automatic builds are on: every 5 minutes this PC checks main and, when Cubase is closed, builds and installs." -ForegroundColor Green
    Write-Host "Log: $repo\build\auto-build.log    Switch off: .\build.cmd -AutoOff"
    exit 0
}

# CMake: the one on PATH, else the copy that comes with Visual Studio / Build Tools, else C:\Program Files\CMake.
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        $vs = & $vswhere -latest -products * -property installationPath
        $bin = Join-Path "$vs" 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
        if (Test-Path $bin) { $env:PATH = "$bin;$env:PATH" }
    }
}
$cmakeDefault = Join-Path $env:ProgramFiles 'CMake\bin'
if (-not (Get-Command cmake -ErrorAction SilentlyContinue) -and (Test-Path $cmakeDefault)) { $env:PATH = "$cmakeDefault;$env:PATH" }
foreach ($tool in 'git', 'cmake') {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) { Fail "$tool not found. See 'Build on your own PC' in README.md." }
}
if (-not (Test-Path $dest)) { Fail "install folder missing. Run '.\build.cmd -Setup' once first." }

Set-Location $repo

if (-not $NoPull) {
    Step 'Get latest main'
    git pull --ff-only
    if ($LASTEXITCODE) { Fail 'git pull (local changes or not on main?)' }
}

Step 'Build'
if (-not (Test-Path 'build\CMakeCache.txt')) {
    cmake -B build -A x64
    if ($LASTEXITCODE) { Fail 'configure' }
}
cmake --build build --config Release --parallel
if ($LASTEXITCODE) { Fail 'build' }

if (-not $NoTests) {
    Step 'Tests'
    ctest --test-dir build -C Release --output-on-failure
    if ($LASTEXITCODE) { Fail 'tests' }
}

Step 'Install'
if (Get-Process -Name 'Cubase*' -ErrorAction SilentlyContinue) {
    Fail 'Cubase is running and locks the plugin. Close it and run .\build.cmd -NoPull.'
}
$target = Join-Path $dest 'Renegade.vst3'
if (Test-Path $target) { Remove-Item -Recurse -Force $target }
Copy-Item -Recurse $built $target
Copy-Item -Force (Join-Path $repo 'docs\Renegade-Manual.pdf') $dest   # the menu's "Owner's manual" opens it

$commit = git rev-parse --short HEAD
Write-Host "`nInstalled Renegade ($commit) to $target" -ForegroundColor Green
