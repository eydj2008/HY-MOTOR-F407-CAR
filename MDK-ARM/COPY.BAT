@echo off

rem 如果没有HEX  建立目录HEX

if not exist HEX md HEX

copy %1  ".\HEX"

for /r . %%i in (*) do if /i "%%~xi"==".bin" copy /y "%%i" "HEX"

rem pause
