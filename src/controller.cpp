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

    const Action action = decide(reading.distance_cm);
    switch (action)
    {
    case Action::Move:
        state_ = State::Move;
        break;
    case Action::Slow:
        state_ = State::Slow;
        break;
    case Action::Stop:
        state_ = State::Stop;
        break;
    }
}