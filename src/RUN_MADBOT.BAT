@echo off
setlocal EnableExtensions EnableDelayedExpansion

title madBot 1.0 - Archive Manager
color 0B

:: ==========================================
:: CONFIGURATION
:: ==========================================

set "VERSION=1.0"
set "PROJECT=%~dp0.."
for %%I in ("%PROJECT%") do set "PROJECT=%%~fI"
set "SRC=%PROJECT%\src"
set "BUILD=%PROJECT%\build"
set "TEST=%PROJECT%\testing"
set "INPUT=%TEST%\input"
set "WORK=%TEST%\workspace"
set "EXTRACT=%WORK%\extract"
set "ARC_OUT=%TEST%\archives\ARC"
set "ZIP_OUT=%TEST%\archives\ZIP"
set "RESULTS=%TEST%\results"
set "DOSBOX="

set "FILES="
set "CMD="
set "OP="

:: ==========================================
:: FIND PORTABLE DOSBOX ONLY
:: ==========================================

set "DOSBOX=%PROJECT%\dosbox\DOSBox.exe"

if not exist "!DOSBOX!" set "DOSBOX="

:: ==========================================
:: CHECK REQUIREMENTS
:: ==========================================

if not defined DOSBOX (
    echo.
    echo [ERROR] DOSBox was not found!
    echo Install DOSBox and run this launcher again.
    pause
    goto EXIT
)

if not exist "%SRC%\ARC.EXE" (
    echo.
    echo [ERROR] ARC.EXE was not found in src!
    pause
    goto EXIT
)

:: ==========================================
:: CREATE REQUIRED DIRECTORIES
:: ==========================================

if not exist "%INPUT%" mkdir "%INPUT%"
if not exist "%WORK%" mkdir "%WORK%"
if not exist "%EXTRACT%" mkdir "%EXTRACT%"
if not exist "%ARC_OUT%" mkdir "%ARC_OUT%"
if not exist "%ZIP_OUT%" mkdir "%ZIP_OUT%"
if not exist "%RESULTS%" mkdir "%RESULTS%"

if not exist "%WORK%\ARC.EXE" copy "%SRC%\ARC.EXE" "%WORK%\ARC.EXE" /Y >nul

if not exist "%WORK%\ARC.EXE" (
    echo.
    echo [ERROR] Failed to prepare ARC.EXE!
    pause
    goto EXIT
)

:: ==========================================
:: MAIN MENU
:: ==========================================

:MENU
cls
echo.
echo  ==================================================
echo.
echo                 madBot ARCHIVE MANAGER
echo.
echo                    VERSION %VERSION%
echo.
echo  ==================================================
echo.
echo   [1]  Add Files to ARC
echo   [2]  List Archive Contents
echo   [3]  Extract Archive
echo   [4]  Create ZIP Archive
echo   [5]  Show Available Files
echo   [6]  About madBot
echo   [0]  Exit
echo.
echo  ==================================================
echo.

set "FILES="
set "CMD="
set "OP="
set "CHOICE="

set /p CHOICE=  Select Operation:

if "!CHOICE!"=="0" goto EXIT

if "!CHOICE!"=="1" (
    set "CMD=A"
    set "OP=ADD FILES TO ARC"
    set "EXT=ARC"
    goto INPUT
)

if "!CHOICE!"=="2" (
    set "CMD=L"
    set "OP=LIST ARCHIVE CONTENTS"
    set "EXT=ARC"
    goto INPUT
)

if "!CHOICE!"=="3" (
    set "CMD=X"
    set "OP=EXTRACT ARC ARCHIVE"
    set "EXT=ARC"
    goto INPUT
)

if "!CHOICE!"=="4" (
    set "CMD=Z"
    set "OP=CREATE ZIP ARCHIVE"
    set "EXT=ZIP"
    goto INPUT
)

if "!CHOICE!"=="5" goto SHOWFILES
if "!CHOICE!"=="6" goto ABOUT

echo.
echo [ERROR] Invalid menu choice!
pause
goto MENU

:: ==========================================
:: ARCHIVE INPUT
:: ==========================================

:INPUT
cls
echo.
echo  ==================================================
echo                    !OP!
echo  ==================================================
echo.
echo  Enter archive name without extension.
echo.
echo  Maximum length: 8 characters
echo.

set "AR="
set /p AR=  Archive name:

if not defined AR goto MENU

if /i "!AR:~-4!"==".ARC" set "AR=!AR:~0,-4!"
if /i "!AR:~-4!"==".ZIP" set "AR=!AR:~0,-4!"

if "!AR:~8,1!" NEQ "" (
    echo.
    echo [ERROR] Archive name is too long!
    pause
    goto MENU
)

echo(!AR!| findstr /r /x "[A-Za-z0-9_][A-Za-z0-9_]*" >nul

if errorlevel 1 (
    echo.
    echo [ERROR] Invalid archive name!
    pause
    goto MENU
)

set "AR=!AR!.!EXT!"

if "!CMD!"=="L" goto EXECUTE
if "!CMD!"=="X" goto EXECUTE

goto SELECTFILES

:: ==========================================
:: SELECT FILES
:: ==========================================

:SELECTFILES
cls
echo.
echo  ==================================================
echo                     SELECT FILES
echo  ==================================================
echo.

set /a N=0

for /f "delims=" %%F in ('dir /b /a-d "%INPUT%\*.txt" 2^>nul') do (
    set /a N+=1
    set "FILE_!N!=%%F"
    echo   !N! - %%F
)

echo.
if "!N!"=="0" (
    echo [INFO] No TXT files found.
    pause
    goto MENU
)

echo.
echo  Enter file numbers separated by spaces.
echo.

set "SEL="
set /p SEL=  Your selection:

if not defined SEL goto MENU

set "FILES="
set "INVALID=0"

for %%I in (!SEL!) do (
    set "TOKEN=%%I"
    for /f "delims=0123456789" %%A in ("!TOKEN!") do set "INVALID=1"
)

if "!INVALID!"=="1" (
    echo.
    echo [ERROR] Numbers only!
    pause
    goto MENU
)

for %%I in (!SEL!) do call :APPEND_FILE %%I

if "!INVALID!"=="1" (
    echo.
    echo [ERROR] Invalid selection!
    pause
    goto MENU
)

if not defined FILES goto MENU

goto EXECUTE

:: ==========================================
:: APPEND SELECTED FILE
:: ==========================================

:APPEND_FILE

set "PICK="
call set "PICK=%%FILE_%1%%"

if not defined PICK (
    set "INVALID=1"
    exit /b
)

for %%F in ("!PICK!") do set "BASE=%%~nF"

if "!BASE:~8,1!" NEQ "" (
    set "INVALID=1"
    exit /b
)

for %%F in (!FILES!) do (
    if /i "%%F"=="!PICK!" (
        set "INVALID=1"
        exit /b
    )
)

set "FILES=!FILES! !PICK!"
exit /b

:: ==========================================
:: PREPARE WORKSPACE
:: ==========================================

:PREPARE

if "!CMD!"=="X" goto PREPARE_EXTRACT

del /q "%WORK%\*.TXT" 2>nul
del /q "%WORK%\*.ARC" 2>nul
del /q "%WORK%\*.ZIP" 2>nul

copy "%SRC%\ARC.EXE" "%WORK%\ARC.EXE" /Y >nul

if "!CMD!"=="A" (
    for %%F in (!FILES!) do copy "%INPUT%\%%F" "%WORK%\%%F" /Y >nul
)

if "!CMD!"=="Z" (
    for %%F in (!FILES!) do copy "%INPUT%\%%F" "%WORK%\%%F" /Y >nul
)

if "!CMD!"=="L" (
    if exist "%ARC_OUT%\!AR!" copy "%ARC_OUT%\!AR!" "%WORK%\!AR!" /Y >nul
)

if "!CMD!"=="A" (
    if exist "%ARC_OUT%\!AR!" copy "%ARC_OUT%\!AR!" "%WORK%\!AR!" /Y >nul
)

if "!CMD!"=="Z" (
    if exist "%ZIP_OUT%\!AR!" copy "%ZIP_OUT%\!AR!" "%WORK%\!AR!" /Y >nul
)

exit /b

:: ==========================================
:: PREPARE EXTRACTION WORKSPACE
:: ==========================================

:PREPARE_EXTRACT

del /q "%EXTRACT%\*.TXT" 2>nul
del /q "%EXTRACT%\*.ARC" 2>nul
del /q "%EXTRACT%\*.ZIP" 2>nul

copy "%SRC%\ARC.EXE" "%EXTRACT%\ARC.EXE" /Y >nul

if exist "%ARC_OUT%\!AR!" (
    copy "%ARC_OUT%\!AR!" "%EXTRACT%\!AR!" /Y >nul
) else (
    echo.
    echo [ERROR] Archive not found:
    echo %ARC_OUT%\!AR!
    pause
    goto MENU
)

exit /b

:: ==========================================
:: EXECUTE OPERATION
:: ==========================================

:EXECUTE

call :PREPARE

if "!CMD!"=="X" (
    set "RUN_DIR=%EXTRACT%"
) else (
    set "RUN_DIR=%WORK%"
)

cls
echo.
echo  ==================================================
echo                    madBot PROCESS
echo  ==================================================
echo.
echo  Version   : madBot %VERSION%
echo  Operation : !OP!
echo  Archive   : !AR!
if defined FILES echo  Files     : !FILES!
echo.
echo  Initializing DOSBox...
echo  DOSBox Path: !DOSBOX!
echo.
echo  ==================================================
echo.

:: ==========================================
:: DOSBOX STAGING DIRECTORY (NO SPACES IN PATH)
:: ==========================================

set "DOS_STAGE=%SystemDrive%\MADBOT_DOSBOX_STAGE"
if not exist "!DOS_STAGE!" mkdir "!DOS_STAGE!"
del /q "!DOS_STAGE!\*.*" 2>nul
for /d %%D in ("!DOS_STAGE!\*") do rd /s /q "%%D" 2>nul

:: Copy prepared files to the space-free staging path
copy "%RUN_DIR%\*.*" "!DOS_STAGE!\" /Y >nul

"%DOSBOX%" -userconf ^
-c "mount c !DOS_STAGE!" ^
-c "c:" ^
-c "ARC !CMD! !AR! !FILES!" ^
-c "pause"

:: Copy results back to the actual project workspace
copy "!DOS_STAGE!\*.*" "%RUN_DIR%\" /Y >nul

:: ==========================================
:: SAVE ARCHIVES
:: ==========================================

if "!CMD!"=="A" (
    if exist "%WORK%\!AR!" copy "%WORK%\!AR!" "%ARC_OUT%\!AR!" /Y >nul
)

if "!CMD!"=="Z" (
    if exist "%WORK%\!AR!" copy "%WORK%\!AR!" "%ZIP_OUT%\!AR!" /Y >nul
)

:: ==========================================
:: SAVE EXTRACTED FILES
:: ==========================================

if "!CMD!"=="X" (
    powershell -NoProfile -ExecutionPolicy Bypass -Command "$files = Get-ChildItem '!DOS_STAGE!' -Filter '*.TXT' -File; $count = 0; foreach ($f in $files) { Copy-Item $f.FullName -Destination '!RESULTS!' -Force; if (Test-Path (Join-Path '!RESULTS!' $f.Name)) { $count++ } }; if ($count -gt 0) { Write-Host ''; Write-Host '[SUCCESS]' $count 'file(s) copied to Results.' } else { Write-Host ''; Write-Host '[WARNING] No extracted TXT files were copied to Results.' }"
)
echo.
echo  ==================================================
echo                  SESSION FINISHED
echo  ==================================================
echo.
pause
goto MENU

:: ==========================================
:: SHOW AVAILABLE FILES
:: ==========================================

:SHOWFILES
cls
echo.
echo  ==================================================
echo                 AVAILABLE TXT FILES
echo  ==================================================
echo.
echo  Input directory:
echo  %INPUT%
echo.
echo  --------------------------------------------------

if not exist "%INPUT%\*.txt" (
    echo [INFO] No TXT files found.
) else (
    dir /b /a-d "%INPUT%\*.txt"
)

echo.
echo  ==================================================
echo.
pause
goto MENU

:: ==========================================
:: ABOUT SCREEN
:: ==========================================

:ABOUT
cls
echo.
echo  ==================================================
echo                    ABOUT madBot
echo  ==================================================
echo.
echo                  madBot ARCHIVE MANAGER
echo.
echo                       Version %VERSION%
echo.
echo  DESCRIPTION
echo.
echo  madBot is a lightweight command-line archiving
echo  utility developed using 8086 Assembly Language.
echo.
echo  FEATURES
echo.
echo  * Create ARC archives.
echo  * List archive contents.
echo  * Extract archived files.
echo  * Create ZIP archives.
echo  * RLE compression support.
echo  * CRC32 integrity checking.
echo.
echo  TECHNOLOGY
echo.
echo  Language       : 8086 Assembly
echo  Environment    : DOSBox
echo  Interface      : Windows Batch
echo.
echo  Thank you for using madBot!
echo.
echo  ==================================================
echo.
pause
goto MENU

:: ==========================================
:: EXIT
:: ==========================================

:EXIT
cls
echo.
echo  ==================================================
echo.
echo                 THANK YOU FOR USING
echo.
echo                       madBot
echo.
echo                    Version %VERSION%
echo.
echo                    Goodbye!
echo.
echo  ==================================================
echo.
endlocal
exit /b
C:\Users\engfa>