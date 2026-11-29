#include "validator.hpp"
#include <cmath>
#include <stdexcept>

result validateReading(const std::string& text, const valid_range_lim& limits) {
    
    result output;

    if(text.empty()){
        return output;
    }

    double number = 0.0;
    std::size_t used = 0;

    try{
        number = std::stod(text, &used);
    } catch (const std::exception&){
        output.reason = reasons::not_a_number;
        return output;
    }
    if (used != text.size()) {
        output.reason = reasons::not_a_number;
        return output;
    }


    if (!std::isfinite(number)) {
        output.reason = reasons::not_a_number;
        return output;
    }


    if (number < limits.min_cm || number > limits.max_cm) {
        output.reason = reasons::out_of_range;
        return output;
    }

    output.reason = reasons::ok;
    output.distance_cm = number;
    return output;
}