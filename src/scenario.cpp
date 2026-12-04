#include "scenario.hpp"
#include <fstream>
#include <iostream>
#include <vector>
#include <sstream>

std::vector<Row> readScenario(const std::string& ruta) {
    std::vector<Row> rows;

    std::ifstream file(ruta);

    if(!file.is_open()){
        std::cerr << "Error: cannot open " << ruta << '\n';  
        return rows;
   }

   std::string header;
   if(!std::getline (file, header)){
        std::cerr << "Error: empty file " << ruta << '\n';    
        return rows;
    }

std::string line;
while(std::getline (file, line)){
    if(!line.empty() && line.back() == '\r'){
        line.pop_back();
    }
    std::stringstream ss(line);
    std::string time_ms;
    std::string distance_cm;
    std::string reading;
    std::string state;

    if(!std::getline(ss, time_ms,',')||!std::getline(ss,distance_cm,',')||!std::getline(ss,reading,',')||!std::getline(ss,state)){
        std::cerr <<"Error: bad row in " << ruta << ": " <<line << '\n';
        return {};
    }
    Row row;
    row.time_ms = std::stoul(time_ms);
    row.distance_cm = distance_cm;

    
if (reading == "VALID") {
    row.expected_reading = ReadingKind::Valid;
}
else if (reading == "INVALID") {
    row.expected_reading = ReadingKind::Invalid;
}
else if (reading == "RESET"){
    row.expected_reading = ReadingKind::Reset;
}
else {
    std::cerr <<"Error: unknown reading in " << ruta << "; "<<reading << '\n';
    return{};
}
    if(state == "MOVE"){
        row.expected_state =  State::Move;
    }
    else if(state == "SLOW"){
        row.expected_state = State::Slow;
    }
    else if(state == "STOP"){
        row.expected_state = State::Stop;
    }
    else if(state == "SAFE_MODE"){
        row.expected_state = State::SafeMode;
    }
    else{
        std::cerr <<"Error: unknown state in " << ruta << ": " << state << '\n';
        return {};
    }
    rows.push_back(row);
}
return rows;

}