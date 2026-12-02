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

    State state() const;
    Action command() const;
private:
    static constexpr std::uint32_t timeout_ms = 200;

    State state_;
    std::uint32_t last_valid_ms_ = 0;
};