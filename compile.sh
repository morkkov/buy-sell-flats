#!/bin/sh
cd "$(dirname "$0")"
c++ -std=c++17 -I src src/entity.cpp src/user.cpp src/main.cpp -o agency_app
echo "Собрано: ./agency_app"
