param(
    [ValidateSet('Debug', 'RelWithDebInfo', 'Release')]
    [string]$Config = 'RelWithDebInfo',
    [ValidateSet('Ninja', 'VS')]
    [string]$Generator = 'Ninja',
    [ValidateSet('x86', 'x64')]
    [string]$Arch = 'x86',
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

$archName = $Arch.ToLowerInvariant()
if ($Generator -eq 'Ninja') {
    $preset = "$archName-$($Config.ToLowerInvariant())"
} else {
    $vsYear = if ($vsVersion -eq '18') { '2026' } else { '2022' }
    $preset = "vs$vsYear-$archName"
}
$buildRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot 'build'))
$buildDir = [IO.Path]::GetFullPath((Join-Path $buildRoot "modern-$preset"))
if ($Clean -and (Test-Path -LiteralPath $buildDir)) {
    if ([IO.Path]::GetDirectoryName($buildDir) -ne $buildRoot) {
        throw "Invalid clean directory $buildDir"
    }
    Remove-Item -LiteralPath $buildDir -Recurse -Force
}
$savedEnvironment = @{}
$originalCodePage = (& chcp.com) -replace '^.*?(\d+)\s*$', '$1'
try {
    if ($Generator -eq 'Ninja') {
        & chcp.com 65001 > $null
        $vsArch = if ($archName -eq 'x64') { 'amd64' } else { 'x86' }
        $devEnvironment = & cmd.exe /d /c "call `"$vsDevCmd`" -no_logo -arch=$vsArch -host_arch=x64 >nul & if errorlevel 1 (exit /b 1) else (set)"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        foreach ($entry in $devEnvironment) {
            $separator = $entry.IndexOf('=')
            if ($separator -gt 0) {
                $name = $entry.Substring(0, $separator)
                $value = $entry.Substring($separator + 1)
                $previous = [Environment]::GetEnvironmentVariable($name, 'Process')
                if ($value -cne $previous) {
                    $savedEnvironment[$name] = $previous
                    [Environment]::SetEnvironmentVariable($name, $value, 'Process')
                }
            }
        }
        & $cmakeCmd -S $PSScriptRoot --preset $preset "-DCMAKE_MAKE_PROGRAM=$ninjaCmd"
    } else {
        & $cmakeCmd -S $PSScriptRoot --preset $preset
    }
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    if (-not $ConfigureOnly) {
        $toolArgs = @(foreach ($arg in $BuildArgs) {
            if ($arg -match '^-j\s+(\d+)$') { '-j'; $Matches[1] } else { $arg }
        })
        if ($Generator -eq 'VS') {
            & $cmakeCmd --build $buildDir --config $Config @toolArgs
        } else {
            & $cmakeCmd --build $buildDir --config $Config -- @toolArgs
        }
        exit $LASTEXITCODE
    }
} finally {
    foreach ($name in $savedEnvironment.Keys) {
        [Environment]::SetEnvironmentVariable($name, $savedEnvironment[$name], 'Process')
    }
    if ($Generator -eq 'Ninja' -and $originalCodePage -match '^\d+$') {
        & chcp.com $originalCodePage > $null
    }
}
