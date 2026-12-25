<#
Edition:
##  25/12/2026 by Tsukini

File Name:
##  smoke_windows.ps1

File Description:
##  What the hub itself does on a real Windows (CI), run by the windows-smoke step of x-packages on the installed
##  program (SMOKE_EXE): Start menu entry, the Miscellaneous page without its tools, the web page and, once a
##  catalog is published, settings in a folder with a space and an accent and its own version read from "Apps and
##  features". The install, the update, the window and the uninstall are checked by the setup smoke of libx
#>
$ErrorActionPreference = "Stop"

$exe = $env:SMOKE_EXE
if (-not $exe -or -not (Test-Path $exe)) { throw "SMOKE_EXE is not the installed xsuite.exe: $exe" }
$menu = Join-Path $env:ProgramData "Microsoft\Windows\Start Menu\Programs\xsuite\xsuite.lnk"
if (-not (Test-Path $menu)) { throw "no Start menu entry: $menu" }

function Run([string[]]$Arguments) {
    & $exe @Arguments | Out-Host # the pipe waits for a program without console
    if ($LASTEXITCODE -ne 0) { throw "xsuite $Arguments failed ($LASTEXITCODE)" }
}

# Folders of the hub moved to a path with a space and an accent: the runner is left as it was
$temp = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { $env:TEMP }
$work = Join-Path $temp "xsuite smoke é"
$previous = $env:LOCALAPPDATA
$env:LOCALAPPDATA = $work
$web = $null

try {
    New-Item -ItemType Directory -Force $work | Out-Null
    Run "misc" # without ai-utils nor claude: what is missing is said, the program goes on

    # The program holds no catalog: before its first publication, "list" can only say so
    $listed = & $exe list 2>&1 | Out-String
    $published = $LASTEXITCODE -eq 0
    if (-not $published -and $listed -notmatch "no catalog to show") { throw "xsuite list failed: $listed" }

    if ($published) {
        Run "channel", "xsuite", "pre" # writes settings.toml
        if (-not (Test-Path (Join-Path $work "xsuite\settings.toml"))) { throw "no settings written in: $work" }

        # The hub finds the applications installed by their setup in the registry, outside the PATH: itself here
        $itself = & $exe info xsuite --json | ConvertFrom-Json
        if ($LASTEXITCODE -ne 0) { throw "xsuite info failed ($LASTEXITCODE)" }
        $key = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\xsuite"
        $written = (Get-ItemProperty $key).DisplayVersion
        if ($itself.installed.version -ne $written) { throw "not seen as installed $written ($($itself.installed.version))" }
    } else {
        Write-Host "::warning title=Smoke::no published catalog: settings and installed version not checked"
    }

    # The web page answers on the loopback address
    $output = Join-Path $work "web.log"
    $arguments = "--web", "--no-open", "--port", "0"
    $web = Start-Process -FilePath $exe -ArgumentList $arguments -PassThru -RedirectStandardOutput $output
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
} finally {
    if ($web -and -not $web.HasExited) { Stop-Process -Id $web.Id -Force; $web.WaitForExit() }
    $env:LOCALAPPDATA = $previous
}

Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $work
Write-Host "smoke ok: Start menu, Miscellaneous page, web page$(if ($published) { ', settings, installed version' })"
exit 0 # else the step takes the code of the last program run
