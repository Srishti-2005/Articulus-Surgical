<#
.SYNOPSIS
    Screen-recording and demo-video build script for the Articulus C++ Assignment.
.DESCRIPTION
    Supports two modes:
      -Mode Synthesize (default): Compiles and runs Tests\GenerateDemoVideo.cpp using
          MSVC + Windows Media Foundation + GDI+ to produce Documentation\Articulus_Demo.mp4
          and screenshots in Documentation\Screenshots\.
      -Mode RecordLive: Launches each compiled GLUT executable sequentially and captures
          the desktop/window using ffmpeg (if installed on PATH).
#>
param(
    [ValidateSet("Synthesize", "RecordLive")]
    [string]$Mode = "Synthesize",
    [string]$OutputPath = "Documentation\Articulus_Demo.mp4",
    [int]$DurationSecondsPerApp = 20
)

$ErrorActionPreference = "Stop"

if ($Mode -eq "Synthesize") {
    Write-Host "Building and running C++ Media Foundation demo video generator..."
    $vcvars = @(
        "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars32.bat",
        "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat",
        "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars32.bat"
    ) | Where-Object { Test-Path $_ } | Select-Object -First 1

    if (-not $vcvars) {
        throw "Could not find vcvars32.bat. Run from a 32-bit Visual Studio Developer Command Prompt."
    }

    if (-not (Test-Path "bin")) { New-Item -ItemType Directory -Path "bin" | Out-Null }
    if (-not (Test-Path "bin\obj")) { New-Item -ItemType Directory -Path "bin\obj" | Out-Null }
    if (-not (Test-Path "Documentation\Screenshots")) {
        New-Item -ItemType Directory -Path "Documentation\Screenshots" -Force | Out-Null
    }

    $cmd = "`"$vcvars`" && cl /nologo /std:c++17 /EHsc /O2 /W4 /WX /ICommon /Fo:bin\obj\ " +
           "Common\CoordinateMapper.cpp Common\GeometryUtils.cpp Common\GridModel.cpp " +
           "Problem1_CircleRasterization\CircleRasterizer.cpp Problem2_BestFitCircle\CircleFitter.cpp " +
           "ExtraCredit_BestFitEllipse\EllipseFitter.cpp Tests\GenerateDemoVideo.cpp " +
           "/Fe:bin\GenerateDemoVideo.exe /link gdiplus.lib mfplat.lib mfreadwrite.lib mfuuid.lib ole32.lib user32.lib && " +
           "bin\GenerateDemoVideo.exe `"$OutputPath`""

    cmd /c $cmd
    if ($LASTEXITCODE -ne 0) {
        throw "Demo video generation failed with exit code $LASTEXITCODE"
    }
    Write-Host "Video created: $OutputPath"
    exit 0
}

# RecordLive mode: requires ffmpeg on PATH
$ffmpeg = Get-Command ffmpeg -ErrorAction SilentlyContinue
if (-not $ffmpeg) {
    throw "ffmpeg was not found on PATH. Install ffmpeg or run with -Mode Synthesize."
}

$apps = @(
    "bin\Problem1_CircleRasterization.exe",
    "bin\Problem2_BestFitCircle.exe",
    "bin\ExtraCredit_BestFitEllipse.exe"
)
foreach ($app in $apps) {
    if (-not (Test-Path $app)) {
        throw "Missing executable: $app. Run build_all.bat first."
    }
}

$segments = @()
$idx = 1
foreach ($app in $apps) {
    $seg = "bin\segment_$idx.mp4"
    $segments += $seg
    Write-Host "Launching $app - interact with the window now (recording $DurationSecondsPerApp s)..."
    $proc = Start-Process -FilePath $app -PassThru
    Start-Sleep -Milliseconds 700
    & ffmpeg -y -f gdigrab -framerate 30 -t $DurationSecondsPerApp -i desktop -pix_fmt yuv420p -c:v libx264 -preset veryfast $seg
    if (-not $proc.HasExited) {
        $proc.CloseMainWindow() | Out-Null
        Start-Sleep -Milliseconds 300
        if (-not $proc.HasExited) { $proc.Kill() }
    }
    $idx++
}

$concatFile = "bin\concat.txt"
$segments | ForEach-Object { "file '$((Resolve-Path $_).Path)'" } | Set-Content -Path $concatFile -Encoding ASCII
& ffmpeg -y -f concat -safe 0 -i $concatFile -c copy $OutputPath
Write-Host "Recorded live demo video: $OutputPath"
