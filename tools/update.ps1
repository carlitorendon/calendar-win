# Downloads the latest released Calendar.exe from GitHub into build\ (next to where build.cmd puts it),
# so computers without Visual Studio get the same layout as the ones that build. Run from any directory:
#   powershell -File tools\update.ps1          (or pwsh)
#   powershell -File tools\update.ps1 -Force   (replace even a local build that's the same version or newer)
# Invoke-WebRequest doesn't add the "downloaded from the internet" mark, so SmartScreen won't prompt.
param(
    [string]$Dir = (Join-Path $PSScriptRoot '..\build'),
    [switch]$Force
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue' # the progress bar makes Windows PowerShell 5.1 downloads very slow
[Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12

$repo = 'carlitorendon/calendar-win'
$Dir = [IO.Path]::GetFullPath($Dir)
$exe = Join-Path $Dir 'Calendar.exe'

# "1.2.3", "1.2.3-4-gabc1234" or "0.0.0-dev" -> [version] 1.2.3
function Get-NumericVersion([string]$text) {
    if ($text -match '^v?(\d+)\.(\d+)\.(\d+)') { return [version]"$($Matches[1]).$($Matches[2]).$($Matches[3])" }
    return [version]'0.0.0'
}

$release = Invoke-RestMethod "https://api.github.com/repos/$repo/releases/latest" -Headers @{ 'User-Agent' = 'calendar-win-update' }
$latest = $release.tag_name.TrimStart('v')
$asset = $release.assets | Where-Object name -eq 'Calendar.exe' | Select-Object -First 1
if (-not $asset) { throw "Release $($release.tag_name) has no Calendar.exe." }

if (Test-Path $exe) {
    $current = (Get-Item $exe).VersionInfo.ProductVersion
    if (-not $current) { $current = '0.0.0' }
    if (-not $Force -and (Get-NumericVersion $current) -ge (Get-NumericVersion $latest)) {
        if ($current -eq $latest) { Write-Host "Calendar $current is up to date." }
        else { Write-Host "Local build $current is the same as or newer than release $latest; use -Force to replace it." }
        return
    }
    Write-Host "Updating Calendar $current -> $latest"
} else {
    Write-Host "Installing Calendar $latest to $Dir"
}

New-Item -ItemType Directory -Force $Dir | Out-Null
$tmp = "$exe.download"
Invoke-WebRequest $asset.browser_download_url -OutFile $tmp -UseBasicParsing
$got = (Get-Item $tmp).VersionInfo.ProductVersion
if ($got -ne $latest) { Remove-Item $tmp; throw "Downloaded exe reports version '$got', expected '$latest'." }

# A running exe can't be replaced, so close this copy first (it's a flyout, so nothing is lost).
Get-Process Calendar -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe } | ForEach-Object {
    Write-Host 'Closing the running Calendar.'
    $_ | Stop-Process -Force
    $_.WaitForExit(5000) | Out-Null
}
Move-Item $tmp $exe -Force
Write-Host "Calendar $latest is in $exe"
