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
    std::string expected;

    if(!std::getline(ss, time_ms,',')||!std::getline(ss,distance_cm,',')||!std::getline(ss,expected)){
        std::cerr <<"Error: bad row in " << ruta << ": " <<line << '\n';
        return {};
    }
    Row row;
    row.time_ms = std::stoul(time_ms);
    row.distance_cm = distance_cm;

    if(expected == "MOVE"){
        row.expected =  Expected::Move;
    }
    else if(expected == "SLOW"){
        row.expected = Expected::Slow;
    }
    else if(expected == "STOP"){
        row.expected = Expected::Stop;
    }
    else if(expected == "INVALID"){
        row.expected = Expected::Invalid;
    }
    else{
        std::cerr <<"Error: unknown action in " << ruta << ": " << expected << '\n';
        return {};
    }
    rows.push_back(row);
}
return rows;

}