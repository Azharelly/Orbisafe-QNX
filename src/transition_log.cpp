#include "transition_log.hpp"
#ifdef __QNXNTO__
#include <cstring>
#include <sys/slog2.h>
#endif

const char* stateName(State s)
{
    switch (s)
    {
    case State::Move:
        return "MOVE";
    case State::Slow:
        return "SLOW";
    case State::Stop:
        return "STOP";
    case State::SafeMode:
        return "SAFE_MODE";
    }
    return "UNKNOWN";
}

const char* causeName(Cause c)
{
    switch (c)
    {
    case Cause::ValidFar:
        return "VALID_FAR";
    case Cause::ValidMid:
        return "VALID_MID";
    case Cause::ValidNear:
        return "VALID_NEAR";
    case Cause::Timeout:
        return "TIMEOUT";
    case Cause::Recovered:
        return "RECOVERED";
    case Cause::MissLimit:
        return "MISS_LIMIT";
    case Cause::Undefined:
        return "UNDEFINED";
    }
    return "UNKNOWN";
}

#ifdef __QNXNTO__

namespace
{
slog2_buffer_t slog_handle = nullptr;
}

bool initSlog2()
{
    slog2_buffer_set_config_t cfg;
    std::memset(&cfg, 0, sizeof(cfg));
    cfg.buffer_set_name = "orbisafe";
    cfg.num_buffers = 1;
    cfg.verbosity_level = SLOG2_INFO;
    cfg.buffer_config[0].buffer_name = "transitions";
    cfg.buffer_config[0].num_pages = 1;

    slog2_buffer_t handles[1];
    if (slog2_register(&cfg, handles, 0) == -1)
    {
        return false;
    }
    slog_handle = handles[0];
    return true;
}

void logSlog2(const Transition& t)
{
    if (slog_handle == nullptr)
    {
        return;
    }
    const int severity = (t.to == State::SafeMode) ? SLOG2_WARNING : SLOG2_INFO;
    slog2f(slog_handle, 0, severity, "%s -> %s cause=%s t=%u ms",
           stateName(t.from), stateName(t.to), causeName(t.cause),
           static_cast<unsigned>(t.time_ms));
}

#else

bool initSlog2()
{
    return false;
}

void logSlog2(const Transition&)
{
}

#endif