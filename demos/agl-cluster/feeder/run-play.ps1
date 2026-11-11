# run-play.ps1 -- the run part of the demo's run.bat: blueprint --play plus
# the feeder, ended together.
#
# A batch file cannot clean up reliably: answering Y to Ctrl+C's "Terminate
# batch job" prompt skips every line after the feeder. PowerShell runs a
# finally block on Ctrl+C, and blueprint is stopped by its process ID, not
# found again by window title.
#
# blueprint shares this console (-NoNewWindow), so Ctrl+C reaches it and the
# feeder alike; its output goes to the log files. The feeder runs with
# --exit-with-blueprint, so closing blueprint's window ends the feeder too.

param(
    [Parameter(Mandatory = $true)] [string] $Blueprint,
    [Parameter(Mandatory = $true)] [string] $Design,
    [Parameter(Mandatory = $true)] [string] $Feeder,
    [Parameter(Mandatory = $true)] [int]    $Port,
    [Parameter(Mandatory = $true)] [string] $Logs
)

$ErrorActionPreference = 'Stop'

$bp = Start-Process -FilePath $Blueprint `
    -ArgumentList @('--play', "`"$Design`"", '--api-port', "$Port") `
    -NoNewWindow -PassThru `
    -RedirectStandardOutput (Join-Path $Logs 'blueprint.log') `
    -RedirectStandardError  (Join-Path $Logs 'blueprint.err.log')

$code = 1
try {
    # The feeder connects as soon as the port is bound and waits for the Data
    & $Feeder --port $Port --source sim --exit-with-blueprint
    $code = $LASTEXITCODE
}
finally {
    if (-not $bp.HasExited) {
        # /T: anything blueprint started goes too
        & taskkill.exe /PID $bp.Id /T /F 2>&1 | Out-Null
    }
}
exit $code
