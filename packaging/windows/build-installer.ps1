param(
    [string]$Version = "2.0.0",
    [switch]$SkipInstallDeps
)

$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Set-Location $RepoRoot

$MsysRoot = "C:\msys64"
$UcrtBin  = Join-Path $MsysRoot "ucrt64\bin"
$MsysBash = Join-Path $MsysRoot "usr\bin\bash.exe"

if (-not (Test-Path $MsysBash)) {
    throw "MSYS2 bash not found at $MsysBash"
}

if (-not $SkipInstallDeps) {
    Write-Host "=== Installing MSYS2 UCRT64 build dependencies ==="
    $env:MSYSTEM = "UCRT64"
    $env:CHERE_INVOKING = "1"
    $pacmanCmd = "pacman -Sy --noconfirm && pacman -S --needed --noconfirm " +
        "mingw-w64-ucrt-x86_64-toolchain " +
        "mingw-w64-ucrt-x86_64-cmake " +
        "mingw-w64-ucrt-x86_64-ninja " +
        "mingw-w64-ucrt-x86_64-qt6-base " +
        "mingw-w64-ucrt-x86_64-qt6-charts " +
        "mingw-w64-ucrt-x86_64-sqlite3 " +
        "mingw-w64-ucrt-x86_64-gsl"
    & $MsysBash -lc $pacmanCmd
    if ($LASTEXITCODE -ne 0) { throw "MSYS2 pacman failed with exit code $LASTEXITCODE" }
}

$OldPath = $env:PATH
$env:PATH = "$UcrtBin;$MsysRoot\usr\bin;$OldPath"

try {
    Write-Host "=== Configuring, building & testing DSEv2 ($Version) ==="
    Remove-Item -Recurse -Force "dist", "dist-installer" -ErrorAction SilentlyContinue

    cmake -S . -B build -G Ninja `
        -DCMAKE_BUILD_TYPE=Release `
        -DCMAKE_PREFIX_PATH="C:/msys64/ucrt64" `
        -DDSEV2_HIDE_CONSOLE=ON `
        -DDSEV2_DEPLOY_QT_RUNTIME=ON
    if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

    cmake --build build --parallel
    if ($LASTEXITCODE -ne 0) { throw "CMake build failed" }

    ctest --test-dir build --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "CTest failed" }

    cmake --install build --prefix dist
    if ($LASTEXITCODE -ne 0) { throw "CMake install failed" }

    Write-Host "=== Bundling transitive MSYS2 UCRT64 runtime DLLs ==="
    $DistBin = Join-Path $RepoRoot "dist\bin"
    $Queue = [System.Collections.Generic.Queue[string]]::new()
    $Seen  = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)

    Get-ChildItem -Path (Join-Path $RepoRoot "dist") -Recurse -Include *.exe,*.dll | ForEach-Object {
        if ($Seen.Add($_.FullName)) { $Queue.Enqueue($_.FullName) }
    }

    while ($Queue.Count -gt 0) {
        $Bin = $Queue.Dequeue()
        $Lines = & objdump -p $Bin 2>$null | Select-String "DLL Name:"
        foreach ($Line in $Lines) {
            if ($Line.Line -match "DLL Name:\s+(\S+)") {
                $DllName = $Matches[1]
                $SrcDll  = Join-Path $UcrtBin $DllName
                $DstDll  = Join-Path $DistBin $DllName
                if ((Test-Path $SrcDll) -and (-not (Test-Path $DstDll))) {
                    Copy-Item $SrcDll $DstDll -Force
                    if ($Seen.Add($DstDll)) { $Queue.Enqueue($DstDll) }
                }
            }
        }
    }

    Write-Host "=== Smoke-testing standalone dist/bin/DSEv2.exe ==="
    $env:PATH = "C:\Windows\System32;C:\Windows"
    $Proc = Start-Process -FilePath (Join-Path $DistBin "DSEv2.exe") -WorkingDirectory $DistBin -PassThru
    Start-Sleep -Seconds 3
    if ($Proc.HasExited) {
        $Code = $Proc.ExitCode
        if ($Code -ne 0) { throw "DSEv2.exe exited prematurely with code $Code" }
    } else {
        $null = $Proc.CloseMainWindow()
        if ($Proc.WaitForExit(5000)) {
            if ($Proc.ExitCode -ne 0) { throw "DSEv2.exe exited cleanly with non-zero code $($Proc.ExitCode)" }
        } else {
            # Headless CI sessions may not deliver WM_CLOSE; survival for 3s already confirms DLL load.
            $Proc.Kill()
        }
    }

    $SmokeDbDir = Join-Path $env:APPDATA "DSEv2\DSEv2"
    if (Test-Path $SmokeDbDir) {
        Remove-Item -Path (Join-Path $SmokeDbDir "stock_market.db*") -Force -ErrorAction SilentlyContinue
    }
    Get-ChildItem $RepoRoot -Filter "stock_market.db*" | Remove-Item -Force -ErrorAction SilentlyContinue
} finally {
    $env:PATH = $OldPath
}

Write-Host "=== Generating build/DSEv2.ico from images/logo.png ==="
$PngBytes = [System.IO.File]::ReadAllBytes((Join-Path $RepoRoot "images\logo.png"))
if ($PngBytes.Length -lt 24) { throw "Invalid images/logo.png" }
$Width  = ($PngBytes[16] -shl 24) -bor ($PngBytes[17] -shl 16) -bor ($PngBytes[18] -shl 8) -bor $PngBytes[19]
$Height = ($PngBytes[20] -shl 24) -bor ($PngBytes[21] -shl 16) -bor ($PngBytes[22] -shl 8) -bor $PngBytes[23]
$IcoW = if ($Width -ge 256) { [byte]0 } else { [byte]$Width }
$IcoH = if ($Height -ge 256) { [byte]0 } else { [byte]$Height }

$IcoPath = Join-Path $RepoRoot "build\DSEv2.ico"
$Fs = [System.IO.File]::Open($IcoPath, [System.IO.FileMode]::Create)
$Bw = [System.IO.BinaryWriter]::new($Fs)
try {
    # ICONDIR header (6 bytes)
    $Bw.Write([uint16]0)
    $Bw.Write([uint16]1)
    $Bw.Write([uint16]1)
    # ICONDIRENTRY (16 bytes)
    $Bw.Write($IcoW)
    $Bw.Write($IcoH)
    $Bw.Write([byte]0)
    $Bw.Write([byte]0)
    $Bw.Write([uint16]1)
    $Bw.Write([uint16]32)
    $Bw.Write([uint32]$PngBytes.Length)
    $Bw.Write([uint32]22)
    $Bw.Write($PngBytes)
} finally {
    $Bw.Dispose()
    $Fs.Dispose()
}

Write-Host "=== Locating Inno Setup 6 (ISCC.exe) ==="
$Iscc = @(
    "C:\Program Files (x86)\Inno Setup 6\ISCC.exe",
    "C:\Program Files\Inno Setup 6\ISCC.exe"
) | Where-Object { Test-Path $_ } | Select-Object -First 1

if (-not $Iscc) {
    $Cmd = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if ($Cmd) { $Iscc = $Cmd.Source }
}

if (-not $Iscc) {
    Write-Host "Installing Inno Setup via Chocolatey..."
    choco install innosetup -y --no-progress
    if ($LASTEXITCODE -ne 0) { throw "Failed to install Inno Setup" }
    $Iscc = @(
        "C:\Program Files (x86)\Inno Setup 6\ISCC.exe",
        "C:\Program Files\Inno Setup 6\ISCC.exe"
    ) | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $Iscc) { throw "ISCC.exe not found after installation" }
}

New-Item -ItemType Directory -Path (Join-Path $RepoRoot "dist-installer") -Force | Out-Null

Write-Host "=== Compiling Windows Setup Installer ==="
& $Iscc "/DMyAppVersion=$Version" (Join-Path $PSScriptRoot "DSEv2.iss")
if ($LASTEXITCODE -ne 0) { throw "ISCC compilation failed with exit code $LASTEXITCODE" }

Write-Host "=== Creating Portable Windows Zip ==="
$ZipPath = Join-Path $RepoRoot "dist-installer\DSEv2-$Version-windows-x86_64-portable.zip"
Compress-Archive -Path (Join-Path $RepoRoot "dist\*") -DestinationPath $ZipPath -Force

Get-ChildItem (Join-Path $RepoRoot "dist-installer") | Format-Table Name, Length
