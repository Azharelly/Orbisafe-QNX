#include "scenario.hpp"   
#include <iostream>       
#include <string>          

int main(int argc, char* argv[]) {             
    if (argc < 2) {                            
        std::cerr << "Usage: " << argv[0] << " <scenario.csv>\n"; 
        return 1;                             
    }

    const std::string path = argv[1];          
    const std::vector<Row> rows = readScenario(path); 

    if (rows.empty()) {                      
        std::cout << "FAIL " << path << " (no rows)\n";
        return 1;
    }

    int failures = 0;                        

    for (const Row& row : rows) {              
        const double distance = std::stod(row.distance_cm);  
        const Action result = decide(distance);             

        if (result != row.expected) {          
            std::cout << "Mismatch at " << row.time_ms << " ms, distance "
                      << row.distance_cm << " cm\n";        
            failures++;                       
        }
    }

    if (failures == 0) {                     
        std::cout << "PASS " << path << '\n';
        return 0;                             
    }

    std::cout << "FAIL " << path << '\n';
    return 1;                                 
}