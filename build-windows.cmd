@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 (
 echo Install CMake and Visual Studio with Desktop development with C++.
 exit /b 1
)
cmake -S . -B build-msvc -A x64
if errorlevel 1 exit /b 1
cmake --build build-msvc --config Release
if errorlevel 1 exit /b 1
ctest --test-dir build-msvc -C Release --output-on-failure
if errorlevel 1 exit /b 1
if not exist build mkdir build
copy /y build-msvc\Release\NetPulse.exe build\NetPulse.exe >nul
echo Built: %CD%\build\NetPulse.exe
where makensis >nul 2>nul
if not errorlevel 1 (
 makensis installer.nsi
 if errorlevel 1 exit /b 1
 echo Installer: %CD%\build\NetPulse-Setup.exe
) else (
 echo Optional: install NSIS 3 and run makensis installer.nsi to build the installer.
)
endlocal
