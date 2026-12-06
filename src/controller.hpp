#pragma once
#include <cstdint>
#include "decision.hpp"
#include "validator.hpp"

enum class State{Move, Slow, Stop, SafeMode};

class Controller {
public:
    explicit Controller(State initial = State::SafeMode);

    void onReading(const result& reading, std::uint32_t now_ms);
    void checkTimeout(std::uint32_t now_ms);
    void onReset();

    State state() const;
    Action command() const;
private:
    static constexpr double margin_cm = 5.0;
    static constexpr std::uint32_t timeout_ms = 200;
    static constexpr unsigned recovery_readings = 5;

    static int severity(State s);
    
    State state_;
    std::uint32_t last_valid_ms_ = 0;
    unsigned valid_count_ = 0;
    bool reset_received_ = false;
};