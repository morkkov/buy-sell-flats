@echo off
chcp 65001 >nul
if not exist agency_app.exe (
  g++ -std=c++17 -I src src/entity.cpp src/user.cpp src/main.cpp -o agency_app.exe
  if errorlevel 1 (
    echo Ошибка компиляции. Установите MinGW или запустите compile.bat
    pause
    exit /b 1
  )
)
agency_app.exe
pause
