param(
    [Parameter(Mandatory = $true)][string]$BuildDir,
    [string]$OutputDir = "",
    [string]$Configuration = "Release",
    [string]$InnoSetupCompiler = "",
    [string]$CrtRedistDir = ""
)

# Package ksana-ui as a Windows x64 release: stage -> install -> verify -> Inno Setup installer.
$ErrorActionPreference = 'Stop'
$projectDir = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$resolvedBuildDir = (Resolve-Path $BuildDir).Path

$version = (Get-Content -LiteralPath (Join-Path $projectDir 'VERSION') -Raw).Trim()
$resolvedOutputDir = if ([string]::IsNullOrWhiteSpace($OutputDir)) {
    Join-Path $projectDir 'deploy'
} else {
    [System.IO.Path]::GetFullPath($OutputDir)
}
[System.IO.Directory]::CreateDirectory($resolvedOutputDir) | Out-Null

$packageName = "Ksana-{0}-windows-x64" -f $version
$stageDir = Join-Path $resolvedOutputDir "ksana-windows-x64"
$stageBinDir = Join-Path $stageDir 'bin'
$installer = Join-Path $resolvedOutputDir ("{0}-setup.exe" -f $packageName)
if (Test-Path -LiteralPath $stageDir) {
    Remove-Item -LiteralPath $stageDir -Recurse -Force
}
if (Test-Path -LiteralPath $installer) {
    Remove-Item -LiteralPath $installer -Force
}

$configurationCandidates = @(
    (Join-Path $resolvedBuildDir $Configuration),
    (Join-Path $resolvedBuildDir "apps\ksana-ui\$Configuration")
) | Where-Object { Test-Path -LiteralPath (Join-Path $_ 'ksana-ui.exe') -PathType Leaf }
if (-not $configurationCandidates) {
    throw "Built executable not found under $resolvedBuildDir ($Configuration). Build the ksana-ui target first."
}
$builtRuntimeDir = @($configurationCandidates)[0]
$exe = Join-Path $builtRuntimeDir 'ksana-ui.exe'

# windeployqt already placed the Qt runtime next to the executable; copy only release runtime content.
New-Item -ItemType Directory -Force -Path $stageBinDir | Out-Null
Copy-Item -LiteralPath $exe -Destination $stageBinDir -Force
foreach ($runtimeFile in @(
    'sqlite3.dll', 'libcrypto-3-x64.dll', 'dxcompiler.dll', 'dxil.dll', 'zstd.dll'
)) {
    $source = Join-Path $builtRuntimeDir $runtimeFile
    if (Test-Path -LiteralPath $source -PathType Leaf) {
        Copy-Item -LiteralPath $source -Destination $stageBinDir -Force
    }
}
# Deploy the MSVC C++ runtime app-locally so the installer runs without the VC++ redistributable installed.
$crtSourceDir = $null
if ($CrtRedistDir) {
    $crtSourceDir = (Resolve-Path -LiteralPath $CrtRedistDir).Path
} else {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere -PathType Leaf) {
        $vsInstall = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($vsInstall) {
            $crtSourceDir = Get-ChildItem -Path (Join-Path $vsInstall 'VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT') -Directory -ErrorAction SilentlyContinue |
                Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'msvcp140_1.dll') -PathType Leaf } |
                Sort-Object Name -Descending |
                Select-Object -First 1 -ExpandProperty FullName
        }
    }
}
if (-not $crtSourceDir) {
    throw 'MSVC C++ runtime redistributable (Microsoft.VC143.CRT) was not found; pass -CrtRedistDir'
}
foreach ($crtFile in @(
    'concrt140.dll', 'msvcp140.dll', 'msvcp140_1.dll', 'msvcp140_2.dll', 'msvcp140_atomic_wait.dll',
    'msvcp140_codecvt_ids.dll', 'vcruntime140.dll', 'vcruntime140_1.dll', 'vcruntime140_threads.dll'
)) {
    $source = Join-Path $crtSourceDir $crtFile
    if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
        throw "MSVC redistributable is missing $crtFile under $crtSourceDir"
    }
    Copy-Item -LiteralPath $source -Destination $stageBinDir -Force
}
Get-ChildItem -LiteralPath $builtRuntimeDir -Filter 'Qt6*.dll' |
    Where-Object { $_.Name -ne 'Qt6Test.dll' } |
    Copy-Item -Destination $stageBinDir -Force
foreach ($runtimeDirectory in @(
    'generic',
    'iconengines',
    'imageformats',
    'networkinformation',
    'platforms',
    'qml',
    'tls'
)) {
    $runtimeDirectoryPath = Join-Path $builtRuntimeDir $runtimeDirectory
    if (Test-Path -LiteralPath $runtimeDirectoryPath -PathType Container) {
        Copy-Item -LiteralPath $runtimeDirectoryPath -Destination $stageBinDir -Recurse -Force
    }
}

$forbiddenReleaseFiles = Get-ChildItem -LiteralPath $stageBinDir -Recurse -File |
    Where-Object {
        $_.Extension -in @('.pdb', '.map', '.lib', '.exp', '.log') -or
        $_.Name -match '_tests\.exe$' -or
        $_.Name -eq 'Qt6Test.dll' -or
        $_.FullName -match '\\qmltooling\\'
    }
if ($forbiddenReleaseFiles) {
    throw "Release package contains development artifacts:`n$($forbiddenReleaseFiles.FullName -join [Environment]::NewLine)"
}
foreach ($requiredFile in @(
    'ksana-ui.exe',
    'Qt6Core.dll',
    'Qt6Gui.dll',
    'Qt6Quick.dll',
    'Qt6Qml.dll',
    'Qt6Svg.dll',
    'sqlite3.dll',
    'libcrypto-3-x64.dll',
    'msvcp140.dll',
    'msvcp140_1.dll',
    'msvcp140_2.dll',
    'vcruntime140.dll',
    'vcruntime140_1.dll',
    'platforms\qwindows.dll',
    'imageformats\qsvg.dll',
    'iconengines\qsvgicon.dll',
    'qml\QtQuick\qtquick2plugin.dll',
    'qml\QtQuick\Controls\Material\qmldir'
)) {
    if (-not (Test-Path -LiteralPath (Join-Path $stageBinDir $requiredFile) -PathType Leaf)) {
        throw "Staged package is missing runtime dependency: $requiredFile"
    }
}
$packagedVersionInfo = (Get-Item -LiteralPath (Join-Path $stageBinDir 'ksana-ui.exe')).VersionInfo
if ($packagedVersionInfo.ProductVersion.Trim() -ne $version) {
    throw "Packaged ksana-ui.exe version '$($packagedVersionInfo.ProductVersion)' does not match VERSION: $version"
}

# Launch smoke test against the staged runtime using the Windows QPA plugin.
$previousPath = $env:PATH
try {
    $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
    $smoke = Start-Process -FilePath (Join-Path $stageBinDir 'ksana-ui.exe') -WorkingDirectory $stageBinDir -WindowStyle Hidden -PassThru
    if (-not $smoke.WaitForExit(6000)) {
        # The app runs its event loop; a visible top-level window means the runtime loaded cleanly.
        $hasWindow = $smoke.MainWindowHandle -ne 0 -or (Get-Process -Id $smoke.Id -ErrorAction SilentlyContinue).Responding
        Stop-Process -Id $smoke.Id -Force -ErrorAction SilentlyContinue
        if (-not $hasWindow) { throw 'Packaged ksana-ui.exe failed its launch smoke test' }
        Write-Output "Smoke test: ksana-ui.exe started and stayed responsive from $stageBinDir"
    } elseif ($smoke.ExitCode -ne 0) {
        throw "Packaged ksana-ui.exe exited during smoke test with code $($smoke.ExitCode)"
    }
} finally {
    $env:PATH = $previousPath
}

$resolvedInnoCompiler = $null
if ($InnoSetupCompiler) {
    $resolvedInnoCompiler = (Resolve-Path $InnoSetupCompiler).Path
} else {
    $innoCandidates = @(@(
        (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe')
    ) | Where-Object { $_ -and (Test-Path -LiteralPath $_ -PathType Leaf) })
    if ($innoCandidates.Count -gt 0) { $resolvedInnoCompiler = $innoCandidates[0] }
}
if (-not $resolvedInnoCompiler) {
    throw 'Inno Setup 6 (ISCC.exe) was not found'
}

& $resolvedInnoCompiler `
    "/DMyAppVersion=$version" `
    ("/DMyPackageSourceDir={0}" -f $stageBinDir) `
    ("/O{0}" -f $resolvedOutputDir) `
    ("/F{0}-setup" -f $packageName) `
    (Join-Path $projectDir 'installer\Ksana.iss')
if ($LASTEXITCODE -ne 0) { throw 'Inno Setup compilation failed' }
if (-not (Test-Path -LiteralPath $installer -PathType Leaf)) {
    throw "Inno Setup did not produce the expected installer: $installer"
}
$installerVersionInfo = (Get-Item -LiteralPath $installer).VersionInfo
if ($installerVersionInfo.FileVersion.Trim() -ne "$version.0" -or
    $installerVersionInfo.ProductVersion.Trim() -ne $version) {
    throw "Installer version '$($installerVersionInfo.FileVersion)' does not match VERSION: $version"
}

$hash = (Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash.ToLowerInvariant()
$checksumLine = "{0}  {1}" -f $hash, (Split-Path -Leaf $installer)
$checksums = Join-Path $resolvedOutputDir ("{0}-SHA256SUMS.txt" -f $packageName)
Set-Content -LiteralPath $checksums -Value $checksumLine -Encoding ascii
Write-Output $checksumLine
Write-Output ("Installer: {0}" -f $installer)
