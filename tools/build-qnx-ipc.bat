@echo off
call q++ -Vgcc_ntox86_64 -o build\controller src\controller_main.cpp src\request_handler.cpp src\decision.cpp src\validator.cpp src\controller.cpp src\transition_log.cpp -lslog2
call q++ -Vgcc_ntox86_64 -o build\simulator src\simulator_main.cpp src\scenario.cpp src\decision.cpp src\validator.cpp src\controller.cpp src\transition_log.cpp -lslog2
call q++ -Vgcc_ntox86_64 -o build\ham_watch src\ham_watch.cpp -lham