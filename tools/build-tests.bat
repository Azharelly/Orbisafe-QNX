@echo off
g++ -std=c++14 -Wall -Wextra -Isrc tests\test_transitions.cpp src\controller.cpp src\decision.cpp src\validator.cpp -o test_transitions.exe