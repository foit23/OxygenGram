[CmdletBinding()]
param(
    [ValidateRange(1,32)][int]$Jobs=2,
    [switch]$SkipPrepare
)
$ErrorActionPreference='Stop'
if ($env:OS -ne 'Windows_NT' -or ![Environment]::Is64BitOperatingSystem) { throw 'Windows x64 is required.' }
$repo=(Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if ($repo -match '[%!"&|<>^()]') { throw 'Use a checkout path without cmd metacharacters.' }
function Run([string]$Program,[string[]]$CommandArgs) {
    & $Program @CommandArgs
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with code $LASTEXITCODE" }
}
foreach($tool in @('git','python','cmake')) {
    if (!(Get-Command $tool -ErrorAction SilentlyContinue)) {
        throw "Missing $tool. Install Git, Python 3 and CMake (3.25 or newer) before running."
    }
}
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) { throw 'Install Visual Studio 2026 with Desktop development with C++.' }
$instances=@(& $vswhere -products '*' -version '[18.0,19.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
if ($LASTEXITCODE -ne 0) { throw 'vswhere failed.' }
$vcvars=$null
foreach($instance in $instances) {
    $candidate=Join-Path $instance 'VC\Auxiliary\Build\vcvars64.bat'
    if(Test-Path -LiteralPath $candidate) {$vcvars=$candidate;break}
}
if(!$vcvars){throw 'No x64 Visual C++ environment found.'}
if($vcvars -match '[%!"&|<>^]'){throw 'Unsupported Visual Studio installation path.'}
$envLines=& $env:ComSpec /d /s /c ('"call "'+$vcvars+'" 10.0.26100.0 -vcvars_ver=14.44 >nul && set"')
if($LASTEXITCODE -ne 0){throw 'Install MSVC 14.44 and Windows SDK 10.0.26100.0 via Visual Studio Installer.'}
foreach($line in $envLines) {
    if($line -match '^([^=]+)=(.*)$'){[Environment]::SetEnvironmentVariable($Matches[1],$Matches[2],'Process')}
}
if($env:VSCMD_ARG_TGT_ARCH -ne 'x64' -or $env:VCToolsVersion -notlike '14.44*'){
    throw 'Expected MSVC 14.44 x64 environment.'
}
$env:CARGO_INCREMENTAL='0'
# Avoid global git configuration changes; dependency cherry-picks can use
# these per-process author values if the current user has none configured.
if(!(git -C $repo config user.name)){ $env:GIT_AUTHOR_NAME='OxygenGram local build';$env:GIT_COMMITTER_NAME=$env:GIT_AUTHOR_NAME }
if(!(git -C $repo config user.email)){ $env:GIT_AUTHOR_EMAIL='local-build@example.invalid';$env:GIT_COMMITTER_EMAIL=$env:GIT_AUTHOR_EMAIL }
Push-Location $repo
try {
    Run git @('submodule','update','--init','--recursive')
    if(!$SkipPrepare){
        Run (Join-Path $repo 'Telegram\build\prepare\win.bat') @('skip-release','silent')
    }
    $wait=Join-Path $repo '.agents\skills\process-inbox\scripts\workspace.py'
    if(Test-Path -LiteralPath $wait){Run python @($wait,'build-wait')}
    Push-Location (Join-Path $repo 'Telegram')
    try {
        Run '.\configure.bat' @('x64','-D','TDESKTOP_API_TEST=ON',
            '-D','CMAKE_CONFIGURATION_TYPES=Debug','-D','DESKTOP_APP_DISABLE_AUTOUPDATE=ON',
            '-D','DESKTOP_APP_DISABLE_CRASH_REPORTS=ON','-D','DESKTOP_APP_ENABLE_LTO=OFF')
    } finally {Pop-Location}
    if(Test-Path -LiteralPath $wait){Run python @($wait,'build-wait')}
    Run cmake @('--build','out','--config','Debug','--target','Telegram','--parallel',"$Jobs")
    $exe=Join-Path $repo 'out\Debug\OxygenGram.exe'
    if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw "No executable at $exe"}
    Write-Host "Built: $exe"
    Get-FileHash -LiteralPath $exe -Algorithm SHA256
    Write-Host 'Test API credentials are limited. Do not distribute this build.'
    Write-Host 'Use a separate profile via -workdir, and keep the official client closed for the first smoke test.'
} finally {Pop-Location}
