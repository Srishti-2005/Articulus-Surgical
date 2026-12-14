@echo off
setlocal

if not defined VCINSTALLDIR (
    if exist "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars32.bat" (
        call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars32.bat"
    ) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat"
    ) else if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars32.bat" (
        call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars32.bat"
    ) else if exist "C:\Program Files (x86)\Microsoft Visual Studio 12.0\VC\bin\vcvars32.bat" (
        call "C:\Program Files (x86)\Microsoft Visual Studio 12.0\VC\bin\vcvars32.bat"
    ) else (
        echo Could not locate vcvars32.bat. Run from a 32-bit Developer Command Prompt.
        exit /b 1
    )
)

if not exist bin mkdir bin
if not exist bin\obj mkdir bin\obj

set COMMON_SRCS=Common\Canvas.cpp Common\CoordinateMapper.cpp Common\GeometryUtils.cpp Common\GridCanvas.cpp Common\GridModel.cpp
set CFLAGS=/nologo /std:c++17 /EHsc /O2 /W4 /WX /ICommon /DWIN32 /DNDEBUG /D_CONSOLE /DGLUT_DISABLE_ATEXIT_HACK
set LFLAGS=/link /LIBPATH:Common glut32.lib

echo.
echo === Building Problem 1: Circle Rasterization ===
cl %CFLAGS% /Fo:bin\obj\ %COMMON_SRCS% Problem1_CircleRasterization\CircleRasterizer.cpp Problem1_CircleRasterization\MyCanvas.cpp Problem1_CircleRasterization\main.cpp /Fe:bin\Problem1_CircleRasterization.exe %LFLAGS%
if errorlevel 1 exit /b 1

echo.
echo === Building Problem 2: Best-Fit Circle ===
cl %CFLAGS% /Fo:bin\obj\ %COMMON_SRCS% Problem2_BestFitCircle\CircleFitter.cpp Problem2_BestFitCircle\MyCanvas.cpp Problem2_BestFitCircle\main.cpp /Fe:bin\Problem2_BestFitCircle.exe %LFLAGS%
if errorlevel 1 exit /b 1

echo.
echo === Building Extra Credit: Best-Fit Ellipse ===
cl %CFLAGS% /Fo:bin\obj\ %COMMON_SRCS% ExtraCredit_BestFitEllipse\EllipseFitter.cpp ExtraCredit_BestFitEllipse\MyCanvas.cpp ExtraCredit_BestFitEllipse\main.cpp /Fe:bin\ExtraCredit_BestFitEllipse.exe %LFLAGS%
if errorlevel 1 exit /b 1

echo.
echo === Building Unit Tests ===
cl /nologo /std:c++17 /EHsc /W4 /WX /ICommon /Fo:bin\obj\ Common\CoordinateMapper.cpp Common\GeometryUtils.cpp Common\GridModel.cpp Problem1_CircleRasterization\CircleRasterizer.cpp Problem2_BestFitCircle\CircleFitter.cpp ExtraCredit_BestFitEllipse\EllipseFitter.cpp Tests\UnitTests.cpp /Fe:bin\UnitTests.exe
if errorlevel 1 exit /b 1

copy /Y Common\glut32.dll bin\glut32.dll >nul

echo.
echo === Running Unit Tests ===
bin\UnitTests.exe
if errorlevel 1 exit /b 1

echo.
echo Build and test suite completed successfully. Binaries are in bin\
