@echo off
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
cl /nologo /EHsc /Fo"%TEMP%\gekko4.obj" /Fe"%TEMP%\gekko4.exe" "%~dp0core.cpp" || exit /b 1
"%TEMP%\gekko4.exe"
