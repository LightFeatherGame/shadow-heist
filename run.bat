@echo off
setlocal
cd /d "%~dp0"

set "EXE=build\ShadowHeist.exe"
set "ENGINE=deps\lightfeather-engine"
set "CXX=clang++"
set "TARGET_FLAG="
set "EXTRA_LIBS=-lwinpthread"
set "CXXFLAGS=-std=c++17 -O2 -DUNICODE -D_UNICODE -Wall -Wextra -Wpedantic -Iinclude -I%ENGINE%\include -I%ENGINE%\deps\lightfeather-math\include -I%ENGINE%\deps\lightfeather-input\include -I%ENGINE%\deps\lightfeather-renderer\include -I%ENGINE%\deps\lightfeather-data\include -I%ENGINE%\deps\lightfeather-ui\include"
set "SOURCES=src\main.cpp src\stealth_game.cpp src\game_config.cpp src\game_simulation.cpp src\game_render.cpp src\game_ui.cpp src\audio.cpp %ENGINE%\src\lightfeather_engine.cpp %ENGINE%\deps\lightfeather-renderer\src\lightfeather_renderer.cpp %ENGINE%\deps\lightfeather-input\src\lightfeather_input.cpp %ENGINE%\deps\lightfeather-input\src\lightfeather_input_gamepad.cpp %ENGINE%\deps\lightfeather-data\src\lightfeather_data.cpp %ENGINE%\deps\lightfeather-ui\src\lightfeather_ui.cpp %ENGINE%\deps\lightfeather-ui\src\lightfeather_font.cpp"

set "NEED_BUILD=0"
if not exist "%EXE%" set "NEED_BUILD=1"
if /I "%~1"=="rebuild" set "NEED_BUILD=1"
if /I "%~1"=="build" set "NEED_BUILD=1"

if "%NEED_BUILD%"=="0" (
    powershell -NoProfile -Command "$exe=(Get-Item '%EXE%').LastWriteTime; $src=Get-ChildItem -Path src,include,'%ENGINE%\src','%ENGINE%\include','%ENGINE%\deps' -Recurse -Include *.cpp,*.h,*.hpp | Where-Object { $_.LastWriteTime -gt $exe }; if($src){ exit 1 } else { exit 0 }" >nul 2>nul
    if errorlevel 1 set "NEED_BUILD=1"
)

if not "%NEED_BUILD%"=="1" goto run

echo [ShadowHeist] Building (clang++)...
if not exist build mkdir build

where %CXX% >nul 2>nul
if errorlevel 1 (
    for /d %%D in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\MartinStorsjo.LLVM-MinGW.UCRT_*") do (
        if exist "%%D\llvm-mingw-*-ucrt-x86_64\bin\clang++.exe" (
            for /d %%B in ("%%D\llvm-mingw-*-ucrt-x86_64\bin") do set "PATH=%%B;%PATH%"
        )
    )
)
where %CXX% >nul 2>nul
if errorlevel 1 (
    if exist "C:\msys64\clang64\bin\clang++.exe" set "PATH=C:\msys64\clang64\bin;%PATH%"
)
where %CXX% >nul 2>nul
if errorlevel 1 (
    if exist "C:\llvm-mingw\bin\clang++.exe" set "PATH=C:\llvm-mingw\bin;%PATH%"
)
where %CXX% >nul 2>nul
if errorlevel 1 (
    if exist "C:\Program Files\LLVM\bin\clang++.exe" set "PATH=C:\Program Files\LLVM\bin;%PATH%"
)
where %CXX% >nul 2>nul
if errorlevel 1 (
    echo [ShadowHeist] clang++ not found. Install LLVM/Clang and add to PATH.
    exit /b 1
)

if exist "C:\msys64\ucrt64\bin" (
    set "PATH=C:\msys64\ucrt64\bin;%PATH%"
    set "TARGET_FLAG=--target=x86_64-w64-mingw32"
)

%CXX% %TARGET_FLAG% %CXXFLAGS% %SOURCES% -o "%EXE%" -ld3d11 -ldxgi -ld3dcompiler -ldinput8 -ldxguid -ldwrite -lwinmm %EXTRA_LIBS% -mwindows -static-libgcc -static-libstdc++
if errorlevel 1 (
    echo [ShadowHeist] Build failed.
    exit /b 1
)
echo [ShadowHeist] Build OK.

:run
echo [ShadowHeist] Starting...
start "" "%EXE%"


