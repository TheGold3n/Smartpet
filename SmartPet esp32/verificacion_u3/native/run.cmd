@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %errorlevel%
pushd "%~dp0"
cl /nologo /EHsc /std:c++17 /W3 /Ishim test_native.cpp /Fe:test_native.exe
if errorlevel 1 exit /b %errorlevel%
test_native.exe
set result=%errorlevel%
popd
exit /b %result%
