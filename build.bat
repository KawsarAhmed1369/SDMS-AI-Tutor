@echo off
if exist build_error.txt del build_error.txt
g++ -std=c++17 -Wall -Wextra main.cpp user.cpp utils.cpp devtools.cpp module1.cpp module2.cpp module3.cpp module4.cpp module5.cpp module6.cpp devmenu.cpp routine.cpp tutor.cpp -o sdms 2> build_error.txt
if errorlevel 1 (
    echo.
    echo ===== COMPILE ERROR - prothom 25 line =====
    powershell -NoProfile -Command "Get-Content build_error.txt -TotalCount 25"
    echo.
    echo Pura error build_error.txt file e save hoyeche.
    pause
    exi31t /b 1
)
echo Compile OK
sdms.exe
