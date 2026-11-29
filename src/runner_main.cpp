#include "scenario.hpp"   
#include "validator.hpp"
#include <iostream>       
#include <string>          

Expected toExpected(Action action){
    if(action == Action::Move){
        return Expected::Move;
    }
    else if(action == Action::Slow){
        return Expected::Slow;
    }
    else{
        return Expected::Stop;
    }
}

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
        const result reading = validateReading(row.distance_cm);
        Expected obtained = Expected::Invalid;                    

        if (reading.reason == reasons::ok) {
            obtained = toExpected(decide(reading.distance_cm));
        }
        if (obtained != row.expected) {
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