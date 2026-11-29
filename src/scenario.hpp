#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "decision.hpp"

enum class Expected{Move, Slow, Stop, Invalid};

struct Row{
    uint32_t time_ms = 0;
    std::string distance_cm = "";
    Expected expected = Expected ::Stop;
};

std::vector<Row> readScenario(const std::string& ruta);