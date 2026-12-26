@echo off
REM ============================================================================
REM  N32L406 Keil Build Script
REM  Usage: build.bat          (build project)
REM         build.bat clean    (clean then build)
REM         build.bat rebuild  (rebuild all)
REM ============================================================================

set KEIL_UV4=C:\Keil_v5\UV4\UV4.exe
set PROJECT=%~dp0N32L406.uvprojx
set BUILD_LOG=%~dp0build_log.txt

if not exist "%KEIL_UV4%" (
    echo [ERROR] Keil UV4 not found: %KEIL_UV4%
    exit /b 1
)

if not exist "%PROJECT%" (
    echo [ERROR] Project file not found: %PROJECT%
    exit /b 1
)

if "%1"=="clean" (
    echo [INFO] Cleaning project...
    "%KEIL_UV4%" -j0 -c "%PROJECT%" -o "%BUILD_LOG%"
    if errorlevel 1 (
        echo [FAILED] Clean command failed.
        if exist "%BUILD_LOG%" type "%BUILD_LOG%"
        exit /b 1
    )
    echo Build log: %BUILD_LOG%
    type "%BUILD_LOG%"
    echo [SUCCESS] Clean completed.
    exit /b 0
)

if "%1"=="rebuild" (
    echo [INFO] Rebuilding project...
    "%KEIL_UV4%" -j0 -r "%PROJECT%" -o "%BUILD_LOG%"
) else (
    echo [INFO] Building N32L406 project...
    "%KEIL_UV4%" -j0 -b "%PROJECT%" -o "%BUILD_LOG%"
)

echo.
echo ========================================
echo          BUILD LOG
echo ========================================
type "%BUILD_LOG%"
echo ========================================

findstr /C:"0 Error(s)" "%BUILD_LOG%" >nul 2>&1
if %errorlevel%==0 (
    echo.
    echo [SUCCESS] Build completed with 0 errors.
    exit /b 0
) else (
    echo.
    echo [FAILED] Build has errors! Check log above.
    exit /b 1
)
