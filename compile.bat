@echo off
chcp 65001 >nul
g++ -std=c++17 -I src src/entity.cpp src/user.cpp src/main.cpp -o agency_app.exe
if errorlevel 1 (
  echo Ошибка компиляции
  pause
  exit /b 1
)
echo Собрано: agency_app.exe
pause
