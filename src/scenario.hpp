#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "decision.hpp"
#include "controller.hpp"

enum class ReadingKind{Valid, Invalid, Reset};

struct Row{
    uint32_t time_ms = 0;
    std::string distance_cm = "";
    ReadingKind expected_reading = ReadingKind::Invalid;
    State expected_state = State::SafeMode;
};

std::vector<Row> readScenario(const std::string& ruta);