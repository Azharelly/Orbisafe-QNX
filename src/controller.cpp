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

void Controller::setTransitionHandler(TransitionHandler handler)
{
    handler_ = handler;
}

void Controller::changeState(State to, Cause cause, std::uint32_t now_ms)
{
    if (to == state_)
    {
        return;
    }
    const Transition t{now_ms, state_, to, cause};
    state_ = to;
    if (handler_)
    {
        handler_(t);
    }
}

void Controller::onReset()
{
    if (state_ == State::SafeMode)
    {
        reset_received_ = true;
    }
}

void Controller::onSilence(std::uint32_t now_ms)
{
    if (state_ != State::SafeMode)
    {
        changeState(State::SafeMode, Cause::Timeout, now_ms);
        reset_received_ = false;
    }
    valid_count_ = 0;
}

void Controller::checkTimeout(std::uint32_t now_ms)
{
    if (now_ms - last_valid_ms_ > timeout_ms)
    {
        onSilence(now_ms);
    }
}

void Controller::onDeadline(bool missed, std::uint32_t now_ms)
{
    if (!missed)
    {
        miss_count_ = 0;
        return;
    }
    miss_count_++;
    if (miss_count_ < miss_limit)
    {
        return;
    }
    miss_count_ = 0;
    if (state_ != State::SafeMode)
    {
        changeState(State::SafeMode, Cause::MissLimit, now_ms);
        valid_count_ = 0;
        reset_received_ = false;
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

    Cause causeFor(State s)
    {
        switch (s)
        {
        case State::Move:
            return Cause::ValidFar;
        case State::Slow:
            return Cause::ValidMid;
        case State::Stop:
            return Cause::ValidNear;
        case State::SafeMode:
            return Cause::Timeout;
        }
        return Cause::Timeout;
    }
}

void Controller::onReading(const result &reading, std::uint32_t now_ms)
{
        if (!isKnown(state_)){
        changeState(State::SafeMode, Cause::Undefined, now_ms);
        valid_count_ = 0;
        reset_received_ = false;
        return;
    }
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

    const Cause cause = (previous == State::SafeMode) ? Cause::Recovered : causeFor(next);
    changeState(next, cause, now_ms);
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


bool Controller::isKnown(State s)
{
    switch (s)
    {
    case State::Move:
    case State::Slow:
    case State::Stop:
    case State::SafeMode:
        return true;
    }
    return false;
}