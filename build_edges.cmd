@echo off
setlocal
pushd "%~dp0"
set "ref=src"
g++ -std=c++17 -O2 -DPROJECT_EDGE_RASTERIZER -I"%ref%" "%ref%\main.cpp" "%ref%\model.cpp" "%ref%\our_gl.cpp" "%ref%\tgaimage.cpp" src\rasterize_edges.cpp -o render_edges.exe
set "result=%errorlevel%"
popd
exit /b %result%
