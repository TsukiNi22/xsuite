<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  smoke_windows.ps1

File Description:
##  Test of the setup on a real Windows (CI): silent install, --version, --help, the catalog of the program, settings
##  in a folder with a space and an accent, the web page answers, the window stays open, the hub sees itself,
##  silent uninstall, nothing left. A folder holding a file of the user is refused, a file added in the folder
##  of the program stays after the uninstall
#>
[CmdletBinding()]
param([Parameter(Mandatory = $true)][string]$Setup)
$ErrorActionPreference = "Stop"

$folder = Join-Path $env:ProgramFiles "xsuite"
$exe = Join-Path $folder "xsuite.exe"
$menu = Join-Path $env:ProgramData "Microsoft\Windows\Start Menu\Programs\xsuite"
$keys = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\xsuite", "HKLM:\Software\xsuite"

function Run([string[]]$Arguments) {
    & $exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "xsuite $Arguments failed ($LASTEXITCODE)" }
}

# A folder that holds something else is refused, nothing written (/D= is last and never quoted)
$taken = Join-Path $env:TEMP "xsuite taken é"
$kept = Join-Path $taken "kept.txt"
New-Item -ItemType Directory -Force $taken | Out-Null
Set-Content $kept "of the user"
$refused = Start-Process -FilePath $Setup -ArgumentList "/S", "/D=$taken" -Wait -PassThru
if ($refused.ExitCode -ne 2) { throw "a folder that is not empty is not refused ($($refused.ExitCode))" }
if (-not (Test-Path $kept)) { throw "deleted by the refused setup: $kept" }
if (Test-Path (Join-Path $taken "xsuite.exe")) { throw "installed in a folder that is not empty: $taken" }
if (Test-Path $keys[0]) { throw "written by the refused setup: $($keys[0])" }
Remove-Item -Recurse -Force $taken

$install = Start-Process -FilePath $Setup -ArgumentList "/S" -Wait -PassThru
if ($install.ExitCode -ne 0) { throw "the setup failed ($($install.ExitCode))" }
if (-not (Test-Path $exe)) { throw "not installed: $exe" }
if (-not (Test-Path (Join-Path $menu "xsuite.lnk"))) { throw "no Start menu entry" }
Run "--version"
Run "--help"

# The settings written then read again, in a folder with a space and an accent
$work = Join-Path $env:TEMP "xsuite smoke é"
$previous = $env:LOCALAPPDATA
$env:LOCALAPPDATA = $work
Run "channel", "xsuite", "pre" # writes settings.toml
Run "list" # reads it, the catalog of the program
if (-not (Test-Path (Join-Path $work "xsuite\settings.toml"))) { throw "no settings written in: $work" }

# The hub finds the applications installed by their setup in the registry, outside the PATH: itself here
$itself = & $exe info xsuite --json | ConvertFrom-Json
if ($LASTEXITCODE -ne 0) { throw "xsuite info failed ($LASTEXITCODE)" }
$written = (Get-ItemProperty $keys[0]).DisplayVersion
if ($itself.installed.version -ne $written) { throw "not seen as installed $written ($($itself.installed.version))" }

# The web page answers on the loopback address
$output = Join-Path $work "web.log"
$web = Start-Process -FilePath $exe -ArgumentList "--web", "--no-open", "--port", "0" -PassThru -RedirectStandardOutput $output
$url = $null
for ($i = 0; $i -lt 90 -and -not $url; ++$i) {
    Start-Sleep -Seconds 1
    if ($web.HasExited) { throw "the web server ended by itself ($($web.ExitCode))" }
    $found = Select-String -Path $output -Pattern "http://127\.0\.0\.1:\S+" -ErrorAction SilentlyContinue
    if ($found) { $url = $found.Matches[0].Value }
}
if (-not $url) { throw "no address printed by the web server" }
$page = Invoke-WebRequest -Uri $url -UseBasicParsing -SessionVariable session -TimeoutSec 30
if ($page.StatusCode -ne 200) { throw "the web page answers $($page.StatusCode)" }
Stop-Process -Id $web.Id -Force
$web.WaitForExit()

# The window: still there after a few seconds (a missing dll or plugin ends it at once)
$window = Start-Process -FilePath $exe -ArgumentList "--gui" -PassThru
Start-Sleep -Seconds 8
if ($window.HasExited) { throw "the window closed by itself ($($window.ExitCode))" }
Stop-Process -Id $window.Id -Force
$window.WaitForExit()

$env:LOCALAPPDATA = $previous
Remove-Item -Recurse -Force $work

# The uninstaller runs from a copy of itself and returns at once: its last key is waited for. A file added by the
# user in the folder of the program stays, alone
$added = Join-Path $folder "added by the user.txt"
Set-Content $added "of the user"
Start-Process -FilePath (Join-Path $folder "uninstall.exe") -ArgumentList "/S" -Wait
for ($i = 0; $i -lt 60 -and (Test-Path $keys[1]); ++$i) { Start-Sleep -Seconds 1 }
$left = @($menu) + $keys | Where-Object { Test-Path $_ }
if ($left) { throw "left after the uninstall: $($left -join ', ')" }
if (-not (Test-Path $added)) { throw "deleted by the uninstaller: $added" }
$others = @(Get-ChildItem -Recurse -Force $folder | Where-Object { $_.FullName -ne $added })
if ($others) { throw "left after the uninstall: $($others.FullName -join ', ')" }
Remove-Item -Recurse -Force $folder
Write-Host "setup ok: folder refused, install, run, uninstall"
exit 0 # the last native command may have failed on purpose: not the result of the test
