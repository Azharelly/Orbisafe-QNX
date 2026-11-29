#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "decision.hpp"

struct Row{
    uint32_t time_ms = 0;
    std::string distance_cm = "";
    Action expected = Action ::Stop;
};

std::vector<Row> readScenario(const std::string& ruta);