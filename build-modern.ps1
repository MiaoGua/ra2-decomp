param(
    [ValidateSet('Debug', 'RelWithDebInfo', 'Release')]
    [string]$Config = 'RelWithDebInfo',
    [ValidateSet('Ninja', 'VS')]
    [string]$Generator = 'Ninja',
    [switch]$ConfigureOnly,
    [switch]$Clean,
    [string[]]$BuildArgs = @()
)

$ErrorActionPreference = 'Stop'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) {
    throw "vswhere.exe not found at $vswhere. Please install Visual Studio 2022+ or Build Tools."
}

$vsInstall = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsInstall) {
    throw 'No Visual Studio installation with x86/x64 VC++ tools found.'
}

$vsVersion = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property catalog_productLineVersion
$vsDevCmd = Join-Path $vsInstall 'Common7\Tools\VsDevCmd.bat'
if (-not (Test-Path $vsDevCmd)) {
    throw "VsDevCmd.bat not found at $vsDevCmd"
}

$cmakeCmd = Get-Command cmake.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source
if (-not $cmakeCmd) {
    $cmakeCmd = Join-Path $vsInstall 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
}
$ninjaCmd = Get-Command ninja.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source
if (-not $ninjaCmd) {
    $ninjaCmd = Join-Path $vsInstall 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe'
}

if ($Generator -eq 'Ninja') {
    $preset = switch ($Config) {
        'Debug'          { 'x86-debug' }
        'RelWithDebInfo' { 'x86-relwithdebinfo' }
        'Release'        { 'x86-release' }
    }
    $buildDir = Join-Path $PSScriptRoot "build\modern-$preset"
    if ($Clean -and (Test-Path $buildDir)) {
        Remove-Item -Recurse -Force $buildDir
    }
    $ninjaExtra = ($BuildArgs -join ' ')
    $cmdLine = "chcp 65001 >nul && `"$vsDevCmd`" -no_logo -arch=x86 -host_arch=x64 && `"$cmakeCmd`" --preset $preset -DCMAKE_MAKE_PROGRAM=`"$ninjaCmd`""
    if (-not $ConfigureOnly) {
        $cmdLine += " && `"$cmakeCmd`" --build --preset $preset -- $ninjaExtra"
    }
    & cmd.exe /c $cmdLine
    exit $LASTEXITCODE
} else {
    $vsPreset = if ($vsVersion -eq '18') { 'vs2026-x86' } else { 'vs2022-x86' }
    $buildDir = Join-Path $PSScriptRoot "build\modern-$vsPreset"
    if ($Clean -and (Test-Path $buildDir)) {
        Remove-Item -Recurse -Force $buildDir
    }
    & $cmakeCmd --preset $vsPreset
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    if (-not $ConfigureOnly) {
        & $cmakeCmd --build $buildDir --config $Config @BuildArgs
        exit $LASTEXITCODE
    }
}
