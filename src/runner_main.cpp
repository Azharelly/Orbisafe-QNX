#include "scenario.hpp"
#include "validator.hpp"
#include "transition_log.hpp"
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <scenario.csv> [transitions.csv]\n";
        return 1;
    }

    const std::string path = argv[1];
    const std::vector<Row> rows = readScenario(path);

    if (rows.empty())
    {
        std::cout << "FAIL " << path << " (no rows)\n";
        return 1;
    }

    Controller controller(State::Move);
    std::ofstream log_file;
    if (argc >= 3)
    {
        log_file.open(argv[2]);
        if (!log_file.is_open())
        {
            std::cerr << "Error: cannot open " << argv[2] << '\n';
            return 1;
        }
        log_file << "time_ms,from,to,cause\n";
    }
    const bool slog_ready = initSlog2();

    controller.setTransitionHandler([&](const Transition &t)
                                    {
        if (log_file.is_open()) {
            log_file << t.time_ms << ',' << stateName(t.from) << ','
                     << stateName(t.to) << ',' << causeName(t.cause) << '\n';
        }
        if (slog_ready) {
            logSlog2(t);
        } });
    int failures = 0;

    for (const Row &row : rows)
    {
        ReadingKind got_reading = ReadingKind::Reset;
        if (row.expected_reading == ReadingKind::Reset)
        {
            controller.onReset();
        }
        else
        {
            const result reading = validateReading(row.distance_cm);
            controller.onReading(reading, row.time_ms);
            got_reading = ReadingKind::Invalid;
            if (reading.reason == reasons::ok)
            {
                got_reading = ReadingKind::Valid;
            }
        }

        if (got_reading != row.expected_reading || controller.state() != row.expected_state)
        {
            std::cout << "Mismatch at " << row.time_ms << " ms, distance "
                      << row.distance_cm << " cm\n";
            failures++;
        }
    }

    if (failures == 0)
    {
        std::cout << "PASS " << path << '\n';
        return 0;
    }

    std::cout << "FAIL " << path << '\n';
    return 1;
}