#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <sys/neutrino.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include "messages.hpp"
#include "scenario.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: %s <scenario.csv>\n", argv[0]);
        return 1;
    }

    const std::string path = argv[1];
    const std::vector<Row> rows = readScenario(path);
    if (rows.empty()) {
        printf("FAIL %s (no rows)\n", path.c_str());
        return 1;
    }

    const int coid = name_open(controller_service, 0);
    if (coid == -1) {
        printf("name_open failed: %s\n", strerror(errno));
        return 1;
    }

    int failures = 0;
    std::uint32_t sequence = 0;
    for (const Row& row : rows) {
        Request request;
        std::memset(&request, 0, sizeof(request));
        request.sequence = ++sequence;
        request.timestamp_ms = row.time_ms;
        if (row.expected_reading == ReadingKind::Reset) {
            request.type = msg_reset;
        } else {
            request.type = msg_reading;
            std::strncpy(request.raw, row.distance_cm.c_str(), raw_size - 1);
        }

        Reply reply;
        if (MsgSend(coid, &request, sizeof(request), &reply, sizeof(reply)) == -1) {
            printf("MsgSend failed: %s\n", strerror(errno));
            failures++;
            break;
        }

        bool ok = reply.status == status_ok
               && reply.state == static_cast<std::uint16_t>(row.expected_state);
        if (row.expected_reading != ReadingKind::Reset) {
            const std::uint16_t expected_valid =
                row.expected_reading == ReadingKind::Valid ? 1 : 0;
            ok = ok && reply.valid == expected_valid;
        }
        if (!ok) {
            printf("Mismatch at %u ms, distance %s cm\n",
                   static_cast<unsigned>(row.time_ms), row.distance_cm.c_str());
            failures++;
        }
    }

    name_close(coid);
    if (failures == 0) {
        printf("PASS %s\n", path.c_str());
        return 0;
    }
    printf("FAIL %s\n", path.c_str());
    return 1;
}