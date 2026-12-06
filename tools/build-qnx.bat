@echo off
REM Usage: run qnxsdp-env.bat first, then tools\build-qnx.bat
if not exist build mkdir build
call q++ -Vgcc_ntox86_64 -o build\runner src\runner_main.cpp src\scenario.cpp src\decision.cpp src\validator.cpp src\controller.cpp src\transition_log.cpp -lslog2