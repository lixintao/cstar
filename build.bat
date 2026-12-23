@echo off
rem Build the C* compiler and simulator (cstar.exe) with Microsoft Visual C++.
rem
rem   build.bat          release build: build\cstar.exe
rem   build.bat asan     AddressSanitizer build (finds memory errors): build\asan\cstar.exe
rem
rem Needs Visual Studio (Community is enough) with "Desktop development with C++".
rem On macOS and Linux use CMake instead (see README.md).
setlocal
set VCVARS=
for %%V in (18 2022 2019) do (
  for %%E in (Community Professional Enterprise BuildTools) do (
    if exist "C:\Program Files\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat" (
      if not defined VCVARS set "VCVARS=C:\Program Files\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat"
    )
    if exist "C:\Program Files (x86)\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat" (
      if not defined VCVARS set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat"
    )
  )
)
if not defined VCVARS (
  echo Visual Studio with C++ was not found.
  exit /b 1
)
call "%VCVARS%" >nul 2>&1
cd /d "%~dp0"
set SRC=src\common\*.cpp src\compiler\*.cpp src\interpreter\*.cpp
set INC=/Isrc\common /Isrc\compiler /Isrc\interpreter
if not exist build mkdir build
set RC=0
if /i "%1"=="asan" (
  if not exist build\asan mkdir build\asan
  cl /nologo /std:c++17 /EHsc /Zi /Od /fsanitize=address /W0 %INC% /Fobuild\asan\ /Fdbuild\asan\ /Fe:build\asan\cstar.exe %SRC% > build\asan\build.log 2>&1
  if errorlevel 1 set RC=1
  for /f "delims=" %%D in ('where clang_rt.asan_dynamic-x86_64.dll 2^>nul') do copy /y "%%D" build\asan\ >nul
) else (
  cl /nologo /std:c++17 /EHsc /O2 /W0 %INC% /Fobuild\ /Fe:build\cstar.exe %SRC% > build\build.log 2>&1
  if errorlevel 1 set RC=1
)
if not "%RC%"=="0" (
  echo BUILD FAILED, see build\build.log
  findstr /c:" error " build\build.log build\asan\build.log 2>nul
  exit /b 1
)
echo build OK
exit /b 0
