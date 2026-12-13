@echo off
rem Builds Sprint Indoors ^& Hotel Fast Travel and its release.
rem   build\payload\     the mod's files (SprintIndoorsHotelFastTravel.asi, .ini, .luau)
rem   build\setup\       SprintIndoorsHotelFastTravel-Setup.exe (the GUI installer, with the files inside)
rem   release\SprintIndoorsHotelFastTravel-<version>.zip, and SprintIndoorsHotelFastTravel-Setup.exe on its own
rem   (each with a .sha256)
rem Needs: Visual Studio 2022+ (or Build Tools) with the C++ workload, and the .NET SDK 8+.
setlocal EnableExtensions
cd /d "%~dp0"

set /p VERSION=<VERSION
for /f "tokens=1-3 delims=." %%a in ("%VERSION%") do ( set "VMAJ=%%a" & set "VMIN=%%b" & set "VPAT=%%c" )
echo %VERSION%| findstr /r /x "[0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*" >nul || ( echo VERSION must be MAJOR.MINOR.PATCH, like 1.2.3 & exit /b 1 )
echo Sprint Indoors ^& Hotel Fast Travel %VERSION%

rem ---- MSVC environment --------------------------------------------------------------------------
where cl >nul 2>nul
if not errorlevel 1 goto have_cl
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto no_msvc
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto no_msvc
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || exit /b 1
rem Some installs leave the Universal CRT out of INCLUDE/LIB: add it from the Windows SDK.
if defined UCRTVersion goto have_cl
if not defined WindowsSdkDir goto have_cl
set "INCLUDE=%INCLUDE%;%WindowsSdkDir%include\%WindowsSDKVersion%ucrt"
set "LIB=%LIB%;%WindowsSdkDir%lib\%WindowsSDKVersion%ucrt\x64"
goto have_cl
:no_msvc
echo MSVC not found. Install Visual Studio Build Tools with "Desktop development with C++".
exit /b 1
:have_cl

if exist build rmdir /s /q build
mkdir build\obj build\payload build\setup || exit /b 1

rem ---- Plugin ------------------------------------------------------------------------------------
> build\version.h (
  echo #pragma once
  echo #define MOD_VER_MAJOR %VMAJ%
  echo #define MOD_VER_MINOR %VMIN%
  echo #define MOD_VER_PATCH %VPAT%
  echo #define MOD_VERSION_STR "%VERSION%"
)
rc /nologo /I build /fo build\obj\version.res src\plugin\version.rc || exit /b 1
cl /nologo /std:c++20 /O2 /MT /EHsc /W4 /WX /LD /DUNICODE /D_UNICODE /I build ^
   src\plugin\SprintIndoorsHotelFastTravel.cpp build\obj\version.res /Fo:build\obj\ /Fe:build\payload\SprintIndoorsHotelFastTravel.asi ^
   /link /DLL /NOIMPLIB /NOEXP kernel32.lib user32.lib || exit /b 1
del /q build\payload\SprintIndoorsHotelFastTravel.lib build\payload\SprintIndoorsHotelFastTravel.exp 2>nul
copy /y config\SprintIndoorsHotelFastTravel.ini build\payload\ >nul || exit /b 1
copy /y config\SprintIndoorsHotelFastTravel-hotels.ini build\payload\ >nul || exit /b 1
copy /y src\vise\sprint_indoors_hotel_fast_travel.luau build\payload\ >nul || exit /b 1

rem ---- Installer ---------------------------------------------------------------------------------
dotnet build src\installer\SprintIndoorsHotelFastTravelSetup.csproj -c Release -nologo -v quiet ^
  -p:Version=%VERSION% -p:OutDir="%CD%\build\setup\\" -p:PayloadDir="%CD%\build\payload\\" || exit /b 1

rem ---- Release zip -------------------------------------------------------------------------------
set "STAGE=build\release\SprintIndoorsHotelFastTravel-%VERSION%"
mkdir "%STAGE%\manual-install\mods" "%STAGE%\manual-install\scripts" || exit /b 1
copy /y build\setup\SprintIndoorsHotelFastTravel-Setup.exe "%STAGE%\" >nul || exit /b 1
copy /y build\payload\SprintIndoorsHotelFastTravel.asi "%STAGE%\manual-install\mods\" >nul
copy /y build\payload\SprintIndoorsHotelFastTravel.ini "%STAGE%\manual-install\mods\" >nul
copy /y build\payload\SprintIndoorsHotelFastTravel-hotels.ini "%STAGE%\manual-install\mods\" >nul
copy /y build\payload\sprint_indoors_hotel_fast_travel.luau "%STAGE%\manual-install\scripts\" >nul
copy /y docs\README-release.txt "%STAGE%\README.txt" >nul || exit /b 1
copy /y LICENSE "%STAGE%\LICENSE.txt" >nul || exit /b 1
rem release\ holds only this build's downloads (CI publishes every file in it).
if exist release rmdir /s /q release
mkdir release || exit /b 1
powershell -NoProfile -ExecutionPolicy Bypass -File tools\make-zip.ps1 -Source "%STAGE%" -Zip "%CD%\release\SprintIndoorsHotelFastTravel-%VERSION%.zip" || exit /b 1
rem The setup on its own too: most players only need it (the mod's files are inside).
copy /y build\setup\SprintIndoorsHotelFastTravel-Setup.exe release\ >nul || exit /b 1
powershell -NoProfile -ExecutionPolicy Bypass -File tools\write-sha256.ps1 -File "release\SprintIndoorsHotelFastTravel-%VERSION%.zip" || exit /b 1
powershell -NoProfile -ExecutionPolicy Bypass -File tools\write-sha256.ps1 -File "release\SprintIndoorsHotelFastTravel-Setup.exe" || exit /b 1

echo.
echo Built release\SprintIndoorsHotelFastTravel-%VERSION%.zip and release\SprintIndoorsHotelFastTravel-Setup.exe
