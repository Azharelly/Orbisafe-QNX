#include "controller.hpp"

Controller::Controller(State initial) : state_(initial) {}

State Controller::state() const
{
    return state_;
}

Action Controller::command() const
{
    switch (state_)
    {
    case State::Move:
        return Action::Move;
    case State::Slow:
        return Action::Slow;
    case State::Stop:
    case State::SafeMode:
        return Action::Stop;
    }
    return Action::Stop;
}

void Controller::onReset()
{
    if (state_ == State::SafeMode)
    {
        reset_received_ = true;
    }
}

void Controller::checkTimeout(std::uint32_t now_ms)
{
    if (now_ms - last_valid_ms_ > timeout_ms)
    {
        if (state_ != State::SafeMode)
        {
            state_ = State::SafeMode;
            reset_received_ = false;
        }
        valid_count_ = 0;
    }
}

namespace
{
    State toState(Action action)
    {
        switch (action)
        {
        case Action::Move:
            return State::Move;
        case Action::Slow:
            return State::Slow;
        case Action::Stop:
            return State::Stop;
        }
        return State::Stop;
    }
}

void Controller::onReading(const result &reading, std::uint32_t now_ms)
{
    checkTimeout(now_ms);
    if (reading.reason != reasons::ok)
    {
        if (state_ == State::SafeMode)
        {
            valid_count_ = 0;
        }
        return;
    }
    last_valid_ms_ = now_ms;

    if (state_ == State::SafeMode)
    {
        valid_count_++;
        if (valid_count_ < recovery_readings || !reset_received_)
        {
            return;
        }
        valid_count_ = 0;
        reset_received_ = false;
    }

    const State previous = state_;
    State next = toState(decide(reading.distance_cm));

    if (previous != State::SafeMode && severity(next) < severity(previous))
    {
        Params raised;
        raised.stop_cm += margin_cm;
        raised.slow_cm += margin_cm;
        next = toState(decide(reading.distance_cm, raised));
    }
    state_ = next;
}

int Controller::severity(State s)
{
    switch (s)
    {
    case State::Move:
        return 0;
    case State::Slow:
        return 1;
    case State::Stop:
        return 2;
    case State::SafeMode:
        return 3;
    }
    return 3;
}