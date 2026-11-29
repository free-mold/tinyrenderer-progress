@echo off
setlocal
pushd "%~dp0.."
set "ref=src"
g++ -std=c++17 -O2 -I"%ref%" experiments\check_edges.cpp src\rasterize_edges.cpp "%ref%\our_gl.cpp" "%ref%\tgaimage.cpp" -o results\check_edges.exe
if errorlevel 1 exit /b 1
cd results
check_edges.exe
set "status=%errorlevel%"
popd
exit /b %status%
