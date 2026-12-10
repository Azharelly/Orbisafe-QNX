#include <cstdio>
#include <cstdint>
#include "controller.hpp"

namespace
{
    int failures = 0;

    const char* name(State s)
    {
        switch (s)
        {
        case State::Move:     return "MOVE";
        case State::Slow:     return "SLOW";
        case State::Stop:     return "STOP";
        case State::SafeMode: return "SAFE_MODE";
        }
        return "UNKNOWN";
    }

    void check(const char* cell, State got, State expected)
    {
        if (got != expected)
        {
            std::printf("FAIL %s: got %s, expected %s\n", cell, name(got), name(expected));
            failures++;
        }
    }

    result valid(double cm)
    {
        result r;
        r.reason = reasons::ok;
        r.distance_cm = cm;
        return r;
    }

    result invalid()
    {
        result r;
        r.reason = reasons::out_of_range;
        return r;
    }

    // Events. Time stays at 100 ms (no timeout) except for TIMEOUT.
    void validFar(Controller& c)  { c.onReading(valid(100.0), 100); }
    void validMid(Controller& c)  { c.onReading(valid(50.0), 100); }
    void validNear(Controller& c) { c.onReading(valid(10.0), 100); }
    void bad(Controller& c)  { c.onReading(invalid(), 100); }
    void timeout(Controller& c) { c.checkTimeout(1000); }
    void reset(Controller& c)   { c.onReset(); }
    void missLimit(Controller& c)
    {
        c.onDeadline(true, 100);
        c.onDeadline(true, 100);
        c.onDeadline(true, 100);
    }

    using Event = void (*)(Controller&);
    const Event events[7] = {validFar, validMid, validNear, bad, timeout, reset, missLimit};
    const char* const event_names[7] = {
        "VALID_FAR", "VALID_MID", "VALID_NEAR", "INVALID", "TIMEOUT", "RESET", "MISS_LIMIT"};

   
    const State rows[3] = {State::Move, State::Slow, State::Stop};
    const State expected[3][7] = {
        
        {State::Move, State::Slow, State::Stop, State::Move, State::SafeMode, State::Move, State::SafeMode},
        {State::Move, State::Slow, State::Stop, State::Slow, State::SafeMode, State::Slow, State::SafeMode},
        {State::Move, State::Slow, State::Stop, State::Stop, State::SafeMode, State::Stop, State::SafeMode},
    };

    void validReadings(Controller& c, int n){
        for (int i = 0; i < n; i++){
            validFar(c);
        }
    }

    void safeModeRow(){
        for (int e = 0; e < 7; e++){
            Controller c;
            events[e](c);
            char cell[64];
            std::snprintf(cell, sizeof cell, "SAFE_MODE + %s", event_names[e]);
            check(cell, c.state(), State::SafeMode);
        }

        {   
            Controller c;
            validFar(c); reset(c); validReadings(c, 3);
            check("SAFE_MODE count + 1 (4 of 5)", c.state(), State::SafeMode);
            validFar(c);
            check("SAFE_MODE count + 1 (5 of 5)", c.state(), State::Move);
        }
        {   
            Controller c;
            reset(c); validReadings(c, 4); bad(c); validReadings(c, 4);
            check("SAFE_MODE INVALID count = 0", c.state(), State::SafeMode);
            validFar(c);
            check("SAFE_MODE INVALID flag kept", c.state(), State::Move);
        }
        {   
            Controller c;
            reset(c); validReadings(c, 4); timeout(c);
            for (int i = 0; i < 4; i++) c.onReading(valid(100.0), 1100);
            check("SAFE_MODE TIMEOUT count = 0", c.state(), State::SafeMode);
            c.onReading(valid(100.0), 1100);
            check("SAFE_MODE TIMEOUT flag kept", c.state(), State::Move);
        }
        {   
            Controller c;
            validReadings(c, 5);
            check("SAFE_MODE no RESET", c.state(), State::SafeMode);
            reset(c); validFar(c);
            check("SAFE_MODE RESET flag set", c.state(), State::Move);
        }
        {   
            Controller c;
            reset(c); validReadings(c, 4); c.onReading(valid(72.0), 100);
            check("SAFE_MODE leave plain thresholds", c.state(), State::Move);
        }
    }
}

int main(){
    for (int r = 0; r < 3; r++){
        for (int e = 0; e < 7; e++){
            Controller c(rows[r]);
            events[e](c);
            char cell[64];
            std::snprintf(cell, sizeof cell, "%s + %s", name(rows[r]), event_names[e]);
            check(cell, c.state(), expected[r][e]);
        }
    }
    safeModeRow();

    
    for (int e = 0; e < 3; e++)
    {
        Controller c(static_cast<State>(99));
        events[e](c);
        char cell[64];
        std::snprintf(cell, sizeof cell, "UNKNOWN + %s", event_names[e]);
        check(cell, c.state(), State::SafeMode);
    }

    if (failures == 0){
        std::printf("PASS: 28 cells and rule 4 checks\n");
        return 0;
    }
    std::printf("FAILED: %d checks\n", failures);
    return 1;
}