@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "result=1"
where cmake >nul 2>nul
if errorlevel 1 (
    for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath`) do (
        set "PATH=%%v\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%PATH%"
    )
)
cmake -S . -B build-vs -G "Visual Studio 17 2022" -A x64 || goto done
cmake --build build-vs --config Release || goto done
ctest --test-dir build-vs -C Release --output-on-failure || goto done
echo 2| build-vs\Release\campus_demo.exe || goto done
build-vs\Release\mst_demo.exe --trace samples\page34.txt samples\page39.txt samples\cycle.txt || goto done
set "result=0"
:done
popd
if /i not "%~1"=="--no-pause" pause
exit /b %result%
