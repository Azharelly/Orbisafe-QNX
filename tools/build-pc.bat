@echo off
REM Usage: tools\build-pc.bat   (builds runner.exe for the PC)
g++ -std=c++14 -Wall -Wextra src\runner_main.cpp src\scenario.cpp src\decision.cpp src\validator.cpp src\controller.cpp src\transition_log.cpp -o runner.exe