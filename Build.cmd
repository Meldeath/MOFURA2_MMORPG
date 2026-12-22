@echo off
cd /d "%~dp0"
if not exist Engine\CMakeLists.txt git submodule update --init Engine || exit /b 1
cmake -S Engine -B Engine/build -A x64 -DFETCHCONTENT_UPDATES_DISCONNECTED=ON "-DCMAKE_PROJECT_Mofura2Backend_INCLUDE=%CD%/Tools/Project.cmake" || exit /b 1
cmake --build Engine/build --config Release --target Starfall --parallel 10
