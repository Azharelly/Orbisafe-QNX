#pragma once
#include <cstdint>
#include <functional>
#include "decision.hpp"
#include "validator.hpp"

enum class State{Move, Slow, Stop, SafeMode};
enum class Cause{ValidFar, ValidMid, ValidNear, Timeout, Recovered, MissLimit, Undefined};


struct Transition{
    std::uint32_t time_ms;
    State from;
    State to;
    Cause cause;
};

using TransitionHandler = std::function<void(const Transition&)>;

class Controller {
public:
    explicit Controller(State initial = State::SafeMode);

    void onReading(const result& reading, std::uint32_t now_ms);
    void checkTimeout(std::uint32_t now_ms);
    void onReset();
    void onDeadline(bool missed, std::uint32_t now_ms);
    void onSilence(std::uint32_t now_ms);
    void setTransitionHandler(TransitionHandler handler);

    State state() const;
    Action command() const;
private:
    static constexpr double margin_cm = 5.0;
    static constexpr std::uint32_t timeout_ms = 200;
    static constexpr unsigned recovery_readings = 5;
    static constexpr unsigned miss_limit = 3;
    static int severity(State s);
    static bool isKnown(State s);
    void changeState(State to, Cause cause, std::uint32_t now_ms);

    State state_;
    std::uint32_t last_valid_ms_ = 0;
    unsigned valid_count_ = 0;
    bool reset_received_ = false;
    unsigned miss_count_ = 0;
    TransitionHandler handler_;
};