#pragma once
#include <string>

enum class reasons{ok, empty, not_a_number, out_of_range};

struct valid_range_lim{
    double min_cm = 2.0;
    double max_cm = 400.0;
};

struct result{
    reasons reason = reasons::empty;
    double distance_cm = 0.0;
};

result validateReading(const std::string& text, const valid_range_lim& limits = valid_range_lim{});