@echo off
for /r . %%i in (*) do if /i "%%~xi"==".bin" copy /y "%%i" "HEX"



rem 复制子目录一起

rem xcopy "RVMDK\*.bin" /s "HEX" /y

rem  pause

rem @echo off
rem start "" cmd %0