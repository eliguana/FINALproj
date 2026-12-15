@echo off
rem Builds the console game, the tests, and the GUI with the g++ that came with raylib.
rem Run it from this folder:   .\build.bat
set "PATH=C:\raylib\w64devkit\bin;%PATH%"

echo Building console game...
g++ -std=c++17 -Wall -Wextra main.cpp -o monopoly.exe || goto :fail

echo Building tests...
g++ -std=c++17 -Wall -Wextra tests.cpp -o tests.exe || goto :fail

echo Building GUI...
g++ -std=c++17 -Wall gui_main.cpp -o monopoly_gui.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm || goto :fail

echo.
echo Build finished. You can now run:
echo   .\monopoly_gui.exe
echo   .\monopoly.exe
echo   .\tests.exe
goto :eof

:fail
echo.
echo BUILD FAILED. Copy the error text above and send it to Claude.
exit /b 1
