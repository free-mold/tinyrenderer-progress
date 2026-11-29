@echo off
setlocal
pushd "%~dp0"
call build_edges.cmd
if errorlevel 1 exit /b 1
if not exist results\materials mkdir results\materials
cd results\materials
..\..\render_edges.exe ..\..\assets\MaterialDemo\panels.obj
set "status=%errorlevel%"
popd
exit /b %status%
