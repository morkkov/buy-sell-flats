#!/bin/bash
cd "$(dirname "$0")"
if [ ! -x ./agency_app ]; then
  c++ -std=c++17 -I src src/entity.cpp src/user.cpp src/main.cpp -o agency_app || exit 1
fi
./agency_app
echo
read -n 1 -s -p "Нажмите любую клавишу..."
