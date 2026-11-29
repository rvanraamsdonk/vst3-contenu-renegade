# Runs every few minutes from Task Scheduler (switch on with: build.cmd -Auto).
# When main on GitHub has a commit that is not installed yet and Cubase is closed, it runs build.ps1
# (pull, build, test, install) and shows a Windows notification. Log: build\auto-build.log.
$ErrorActionPreference = 'Continue'
$repo = $PSScriptRoot
Set-Location $repo

$state = Join-Path $repo 'build'
New-Item -ItemType Directory -Force $state | Out-Null
$log       = Join-Path $state 'auto-build.log'
$doneFile  = Join-Path $state 'auto-build.installed'   # commit that is installed
$failFile  = Join-Path $state 'auto-build.failed'      # commit whose build failed (not retried)
$waitFile  = Join-Path $state 'auto-build.waiting'     # commit we already said is waiting for Cubase

function Read-State($file) { if (Test-Path $file) { (Get-Content $file -Raw).Trim() } else { '' } }

function Notify($title, $text) {
    try {
        Add-Type -AssemblyName System.Windows.Forms, System.Drawing
        $icon = New-Object System.Windows.Forms.NotifyIcon
        $icon.Icon = [System.Drawing.SystemIcons]::Information
        $icon.Visible = $true
        $icon.ShowBalloonTip(8000, $title, $text, [System.Windows.Forms.ToolTipIcon]::Info)
        Start-Sleep -Seconds 9
        $icon.Dispose()
    } catch { }
}

# One run at a time.
$mutex = New-Object System.Threading.Mutex($false, 'RenegadeAutoBuild')
if (-not $mutex.WaitOne(0)) { exit 0 }
try {
    git fetch --quiet origin main 2>$null
    if ($LASTEXITCODE) { exit 0 }                       # offline: try again next time
    $remote = (git rev-parse origin/main).Trim()
    $short  = $remote.Substring(0, 7)

    if ($remote -eq (Read-State $doneFile) -or $remote -eq (Read-State $failFile)) { exit 0 }

    if (Get-Process -Name 'Cubase*' -ErrorAction SilentlyContinue) {
        if ($remote -ne (Read-State $waitFile)) {
            Set-Content $waitFile $remote
            Notify 'Renegade: new version ready' "Version $short installs by itself once Cubase is closed."
        }
        exit 0
    }

    "`n=== $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')  building $short" | Add-Content $log
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $repo 'build.ps1') *>> $log
    if ($LASTEXITCODE -eq 0) {
        Set-Content $doneFile $remote
        Notify 'Renegade updated' "Version $short is installed. Start Cubase to use it."
    } else {
        Set-Content $failFile $remote
        Notify 'Renegade: automatic build failed' "Version $short did not build. Details: build\auto-build.log"
    }
} finally {
    $mutex.ReleaseMutex()
}
