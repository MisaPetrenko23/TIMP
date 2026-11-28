param(
    [switch]$NoMenu,
    [switch]$SkipUnblock
)

# TIMP program shell: unblocks downloaded files, prepares the Firebird
# environment, checks the bundle and starts MFCApplication1.exe.

$root = Split-Path -Parent $PSScriptRoot
$bin = Join-Path $root 'bin'
$exe = Join-Path $bin 'MFCApplication1.exe'
$db = Join-Path $bin 'CAESARCIPHERDB.FDB'
$fbDir = Join-Path $bin 'firebird'
$engine = Join-Path $fbDir 'plugins\engine12.dll'
$client = Join-Path $bin 'fbclient.dll'
$logDir = Join-Path $root 'logs'
$logFile = Join-Path $logDir 'launcher.log'

function Write-Log {
    param([string]$Message)
    if (-not (Test-Path -LiteralPath $logDir)) {
        New-Item -ItemType Directory -Path $logDir -Force | Out-Null
    }
    $line = '{0}  {1}' -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'), $Message
    Add-Content -LiteralPath $logFile -Value $line -Encoding UTF8
}

function Unblock-Bundle {
    Write-Host 'Removing "downloaded from internet" marks...'
    Get-ChildItem -LiteralPath $bin -Recurse -File -ErrorAction SilentlyContinue |
        ForEach-Object {
            Unblock-File -LiteralPath $_.FullName -ErrorAction SilentlyContinue
        }
    Write-Log 'Unblocked bin contents.'
    Write-Host 'Done.'
}

function Test-Setup {
    $required = @($exe, $db, $client, $engine)
    $missing = @()
    foreach ($item in $required) {
        if (-not (Test-Path -LiteralPath $item)) { $missing += $item }
    }

    if ($missing.Count -gt 0) {
        Write-Host 'Missing required files:' -ForegroundColor Red
        $missing | ForEach-Object { Write-Host ('  ' + $_) -ForegroundColor Red }
        Write-Log ('Setup check FAILED. Missing: ' + ($missing -join ', '))
        return $false
    }

    Write-Host 'Setup check: OK (exe, database, fbclient.dll, engine12.dll found).' -ForegroundColor Green
    Write-Log 'Setup check OK.'
    return $true
}

function Check-Database {
    $isql = 'C:\Program Files\RedDatabase\isql.exe'
    if (-not (Test-Path -LiteralPath $isql)) {
        Write-Host 'RedDatabase isql.exe not found. Showing file info only.' -ForegroundColor Yellow
        Get-Item -LiteralPath $db | Select-Object Name, Length, LastWriteTime
        return
    }

    $sql = 'SELECT (SELECT COUNT(*) FROM USERS) AS USERS, (SELECT COUNT(*) FROM SOURCEFILES) AS FILES, (SELECT COUNT(*) FROM ENCRYPTIONOPERATIONS) AS OPS, (SELECT COUNT(*) FROM CRACKANALYSIS) AS ANALYSIS FROM RDB$DATABASE;'
    Write-Host 'Database counts:'
    $sql | & $isql -user SYSDBA -password masterkey $db
    Write-Log 'Database counts requested.'
}

function Start-App {
    if (-not (Test-Setup)) { return }

    $env:FIREBIRD = $fbDir
    Write-Log ('FIREBIRD=' + $env:FIREBIRD)

    try {
        Write-Host 'Starting MFCApplication1.exe...'
        $process = Start-Process -FilePath $exe -WorkingDirectory $bin -PassThru
        Write-Log ('Started PID ' + $process.Id)
        $process.WaitForExit()
        Write-Log ('Exited with code ' + $process.ExitCode)
        Write-Host ('Application closed. Exit code: ' + $process.ExitCode)
    }
    catch {
        Write-Host ('Failed to start application: ' + $_.Exception.Message) -ForegroundColor Red
        Write-Log ('Start failed: ' + $_.Exception.Message)
    }
}

Write-Log 'Launcher started.'

if ($NoMenu) {
    if (-not $SkipUnblock) { Unblock-Bundle }
    Start-App
}
else {
    do {
        Write-Host ''
        Write-Host '===== TIMP program shell ====='
        Write-Host '  1  Run program'
        Write-Host '  2  Unblock downloaded files'
        Write-Host '  3  Check bundle'
        Write-Host '  4  Check database counts'
        Write-Host '  0  Exit'
        $choice = Read-Host 'Select action'

        switch ($choice) {
            '1' { Start-App }
            '2' { Unblock-Bundle }
            '3' { Test-Setup | Out-Null }
            '4' { Check-Database }
            '0' { Write-Host 'Bye.'; Write-Log 'Launcher exited.' }
            default { Write-Host 'Unknown action.' -ForegroundColor Yellow }
        }
    } while ($choice -ne '0')
}
