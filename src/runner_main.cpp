#include "scenario.hpp"
#include "validator.hpp"
#include <iostream>
#include <string>

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <scenario.csv>\n";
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