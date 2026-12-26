@echo off
setlocal
cd /d "%~dp0"

echo [1/2] Kompiluji zdroje (resource.rc)...
windres -c 65001 resource.rc -O coff -o resource.o
if errorlevel 1 (
    echo CHYBA pri kompilaci resource.rc!
    exit /b 1
)

echo [2/2] Kompiluji peekTrigger.exe...
g++ -std=c++17 -O2 -s -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-parameter -municode -mwindows ^
    main.cpp resource.o -o peekTrigger.exe ^
    -Wl,--gc-sections -static -static-libgcc -static-libstdc++ ^
    -ld3d11 -ldxgi -ld3dcompiler_47 -ldwmapi -lgdi32 -luser32 -lshell32 -lcomctl32 -ladvapi32 -lole32
if errorlevel 1 (
    echo CHYBA pri kompilaci peekTrigger.exe!
    exit /b 1
)

echo Hotovo! Vystup: %cd%\peekTrigger.exe
for %%F in (peekTrigger.exe) do echo Velikost: %%~zF bajtu
endlocal
