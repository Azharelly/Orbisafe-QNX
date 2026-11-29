#include <iostream>
#include <cassert>
#include "validator.hpp"

int main(){
    assert(validateReading("50").reason == reasons::ok);
    assert(validateReading("-5").reason == reasons::out_of_range);
    assert(validateReading("1000").reason == reasons::out_of_range);
    assert(validateReading("").reason == reasons::empty);
    assert(validateReading("abc").reason == reasons::not_a_number);
    assert(validateReading("2.0").reason == reasons::ok);
    assert(validateReading("50xyz").reason == reasons::not_a_number);
    assert(validateReading("400").reason == reasons::ok);
    assert(validateReading("nan").reason == reasons::not_a_number);
    assert(validateReading("50").distance_cm == 50.0);

    std::cout << "All tests passed\n";
    return 0;
}