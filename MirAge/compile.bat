@echo off
rem ---------------------------------------------------------------------------
rem  MirAge build script for Windows (x64)
rem
rem  Requirements, one of:
rem    - MinGW-w64 g++ on the PATH (https://winlibs.com or https://www.msys2.org)
rem    - Visual Studio 2017 or later, "Desktop development with C++" workload
rem  CUDA builds need Visual Studio, because nvcc uses its compiler.
rem  CUDA and OpenCL builds also need the CUDA Toolkit.
rem
rem  Compiler selection: cl.exe on the PATH (Developer Command Prompt), else
rem  g++ on the PATH, else the latest Visual Studio installation.
rem
rem  Usage:
rem    compile.bat          show the build menu
rem    compile.bat 1..4     1 = CUDA, 2 = OpenCL, 3 = No GPU, 4 = Quit
rem
rem  Output: mirage.exe
rem ---------------------------------------------------------------------------
setlocal
cd /d "%~dp0"

set FILES=src\analyser\Analyser.cpp src\analyser\AnalyserHighestScore.cpp src\analyser\AnalyserPrepareGPU.cpp src\output\Screen.cpp src\common\Enum.cpp src\platform\SignalHandler.cpp src\platform\Hardware.cpp src\platform\MultiThreading.cpp src\sequences\Sequences.cpp src\hashmap\Hashmap.cpp src\hashmap\HashmapLoad.cpp src\hashmap\HashmapSave.cpp src\output\LogToScreen.cpp src\common\Files.cpp src\output\Display.cpp src\matrix\MatrixCPU.cpp src\output\LogManager.cpp src\common\Configuration.cpp src\matrix\MatrixGPU.cpp src\matrix\MatrixResult.cpp src\matrix\GPUDevice.cpp src\platform\MultiNodePlatform.cpp src\MirAge.cpp
set FILE_CUDA=src\matrix\MatrixGPUCU.cu

rem Compiler and linker options
set CFLAGS=/nologo /MP /O2 /Oi /Ot /GL /EHsc /MD /std:c++14 /bigobj /DWIN32 /DNDEBUG /D_CONSOLE /D_LIB /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS /D_SCL_SECURE_NO_WARNINGS
set LFLAGS=/LTCG
set GXXFLAGS=-O3 -std=c++14 -DUNICODE -D_UNICODE -static

rem Select build variant
set desiredCompileMethod=%1
if "%desiredCompileMethod%"=="" (
    echo.
    echo You can choose to build MirAge with CUDA, OpenCL or no GPU support
    echo Make sure you installed the right libraries for CUDA or OpenCL.
    echo.
    echo How to install CUDA?              Please visit https://developer.nvidia.com/cuda-downloads
    echo How to install OpenCL for Nvidia? Please visit https://developer.nvidia.com/cuda-downloads
    echo.
    echo Please enter the number you need and press RETURN.
    echo.
    echo      1^) CUDA
    echo      2^) OpenCL
    echo      3^) No GPU [Default]
    echo.
    echo      4^) Quit
    echo.
    set /p desiredCompileMethod=Enter your choice:
)
if "%desiredCompileMethod%"=="4" exit /b 0
set HARDWARE_CONTROL=NOGPU
if "%desiredCompileMethod%"=="1" set HARDWARE_CONTROL=CUDA
if "%desiredCompileMethod%"=="2" set HARDWARE_CONTROL=OPENCL

rem Select compiler
set COMPILER=
where cl.exe >nul 2>nul && set COMPILER=MSVC
if defined COMPILER goto compiler_found
if "%HARDWARE_CONTROL%"=="CUDA" goto find_msvc
where g++ >nul 2>nul && set COMPILER=MINGW
if defined COMPILER goto compiler_found
:find_msvc
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
call :findvs
where cl.exe >nul 2>nul && set COMPILER=MSVC
if defined COMPILER goto compiler_found
echo.
if "%HARDWARE_CONTROL%"=="CUDA" goto no_msvc_for_cuda
echo Error: no C++ compiler found.
echo Install MinGW-w64 and add its bin folder to the PATH, or install Visual Studio
echo with the "Desktop development with C++" workload.
exit /b 1
:no_msvc_for_cuda
echo Error: cl.exe not found. CUDA builds require Visual Studio with the
echo "Desktop development with C++" workload, or the Build Tools for Visual Studio.
exit /b 1
:compiler_found

if not "%HARDWARE_CONTROL%"=="NOGPU" if "%CUDA_PATH%"=="" (
    echo.
    echo Error: CUDA_PATH is not set. The CUDA Toolkit is required for CUDA and OpenCL builds.
    exit /b 1
)

rem Delete old application
if exist mirage.exe del mirage.exe

rem Compile
echo.
echo Compiling MirAge with '%HARDWARE_CONTROL%' support using %COMPILER%. Please wait..
if "%COMPILER%"=="MINGW" goto build_mingw

if not exist obj mkdir obj
if "%HARDWARE_CONTROL%"=="CUDA" (
    nvcc -O3 -c -D__CUDA__ -DWIN32 -DNDEBUG -std=c++14 -Xcompiler "/EHsc /MD" %FILE_CUDA% -o obj\MatrixGPUCU.obj || goto failed
    cl %CFLAGS% /D__CUDA__ /I"%CUDA_PATH%\include" /Foobj\ %FILES% obj\MatrixGPUCU.obj /Fe:mirage.exe /link %LFLAGS% /LIBPATH:"%CUDA_PATH%\lib\x64" cudart.lib || goto failed
)
if "%HARDWARE_CONTROL%"=="OPENCL" (
    cl %CFLAGS% /D__OPENCL__ /I"%CUDA_PATH%\include" /Foobj\ %FILES% /Fe:mirage.exe /link %LFLAGS% /LIBPATH:"%CUDA_PATH%\lib\x64" OpenCL.lib || goto failed
)
if "%HARDWARE_CONTROL%"=="NOGPU" (
    cl %CFLAGS% /Foobj\ %FILES% /Fe:mirage.exe /link %LFLAGS% || goto failed
)
goto succeeded

:build_mingw
if "%HARDWARE_CONTROL%"=="OPENCL" (
    g++ %GXXFLAGS% -D__OPENCL__ -I"%CUDA_PATH%\include" %FILES% -L"%CUDA_PATH%\lib\x64" -lOpenCL -o mirage.exe || goto failed
)
if "%HARDWARE_CONTROL%"=="NOGPU" (
    g++ %GXXFLAGS% %FILES% -o mirage.exe || goto failed
)

:succeeded
if not exist mirage.exe goto failed
echo.
echo Build succeeded: mirage.exe
exit /b 0

:failed
echo.
echo Build failed.
exit /b 1

rem Locate the latest Visual Studio with C++ tools and load its x64 environment
:findvs
if not exist "%VSWHERE%" exit /b 0
set "VSDIR="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if defined VSDIR call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
exit /b 0
