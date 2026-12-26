@echo off
setlocal
set "VH=%~dp0third_party\vicehook"
set "VISE=%~dp0third_party\vise"
set "MINHOOK=%~dp0third_party\minhook"
set "ES=%~dp0third_party\extendedshops"
if not exist "%GAME_DIR%\packs.rpf" (echo Set GAME_DIR to the game directory & exit /b 1)
if not exist "%SIXNG_INDEX%\ped_models.json" (echo Set SIXNG_INDEX to the SixNG index directory & exit /b 1)
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "DEV=%%i"
call "%DEV%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist "%~dp0build" mkdir "%~dp0build"
cd /d "%~dp0build" || exit /b 1
lib /nologo /def:"%VH%\ViceHook.def" /machine:x64 /out:MorphMenuVH.lib || exit /b 1
node "%~dp0kit-index.cjs" || exit /b 1
if not exist MorphKitSlots.inc exit /b 1
node "%~dp0variants.cjs" || exit /b 1
node "%~dp0layers.cjs" || exit /b 1
node "%~dp0outfit-index.cjs" "%SIXNG_INDEX%" "%GAME_DIR%" "%CD%" || exit /b 1
set CL=/nologo /std:c++17 /EHsc /O2 /MT /utf-8 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I"%VH%\sdk\inc" /I"%VISE%" /I"%MINHOOK%\include" /I"%ES%" /I.
set "LINK=user32.lib shell32.lib ole32.lib"
cl /c /TC "%MINHOOK%\src\buffer.c" "%MINHOOK%\src\hook.c" "%MINHOOK%\src\trampoline.c" "%MINHOOK%\src\hde\hde64.c" || exit /b 1
lib /nologo /out:MorphMinHook.lib buffer.obj hook.obj trampoline.obj hde64.obj || exit /b 1
cl /DCHECK_MENU "%~dp0Menu.cpp" /Fe:CheckMenu.exe /link /OPT:REF MorphMenuVH.lib MorphMinHook.lib || exit /b 1
.\CheckMenu.exe || exit /b 1
cl /LD "%~dp0Menu.cpp" /Fe:MorphMenu.asi /link MorphMenuVH.lib MorphMinHook.lib || exit /b 1
dumpbin /imports:ViceHook.dll MorphMenu.asi
