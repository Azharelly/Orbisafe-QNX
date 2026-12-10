#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>
#include <time.h>
#include <vector>
#include <sys/neutrino.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <cstdlib>
#include <unistd.h>
#include "messages.hpp"
#include "scenario.hpp"

constexpr long period_ns = 50L * 1000000L;

static void addNs(struct timespec& t, long ns) {
    t.tv_nsec += ns;
    while (t.tv_nsec >= 1000000000L) {
        t.tv_nsec -= 1000000000L;
        t.tv_sec++;
    }
}

static long elapsedUs(const struct timespec& from, const struct timespec& to) {
    return (to.tv_sec - from.tv_sec) * 1000000L + (to.tv_nsec - from.tv_nsec) / 1000L;
}

static int reconnect(int coid) {
    name_close(coid);
    for (int i = 0; i < 50; i++) {
        const int new_coid = name_open(controller_service, 0);
        if (new_coid != -1) {
            return new_coid;
        }
        usleep(100000);
    }
    return -1;
}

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

    int coid = name_open(controller_service, 0);
    if (coid == -1) {
        printf("name_open failed: %s\n", strerror(errno));
        return 1;
    }

    const bool periodic = argc >= 3 && std::strcmp(argv[2], "--periodic") == 0;
    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);

    const struct timespec start = next;
    long max_late_us = 0;

    const char* latency_path = argc >= 4 ? argv[3] : NULL;
    std::vector<long> latencies_us;

    // Test only: PAUSE_AT=<sequence> stays silent 500 ms before that message
    const char* pause_env = std::getenv("PAUSE_AT");
    const unsigned long pause_at = pause_env ? std::strtoul(pause_env, NULL, 10) : 0;
    const char* kill_env = std::getenv("KILL_AT");
    const unsigned long kill_at = kill_env ? std::strtoul(kill_env, NULL, 10) : 0;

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
        if (request.sequence == pause_at) {
            usleep(500000);  // 500 ms
        }

               if (request.sequence == kill_at) {
            std::system("slay controller");
            usleep(200000);
        }

        Reply reply;
        struct timespec sent_at;
        struct timespec received_at;
        long rc = -1;
        for (int attempt = 0; attempt < 2 && rc == -1; attempt++) {
            if (attempt == 1) {
                printf("MsgSend failed: %s, reconnecting\n", strerror(errno));
                coid = reconnect(coid);
                if (coid == -1) {
                    break;
                }
                printf("reconnected\n");
            }
            clock_gettime(CLOCK_MONOTONIC, &sent_at);
            request.sent_ns = static_cast<std::uint64_t>(sent_at.tv_sec) * 1000000000ULL + static_cast<std::uint64_t>(sent_at.tv_nsec);
            rc = MsgSend(coid, &request, sizeof(request), &reply, sizeof(reply));
            clock_gettime(CLOCK_MONOTONIC, &received_at);
        }
        if (rc == -1) {
            printf("MsgSend failed: %s\n", strerror(errno));
            failures++;
            break;
        }
        latencies_us.push_back(elapsedUs(sent_at, received_at));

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
        
        if (periodic) {
            addNs(next, period_ns);
            clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
            struct timespec woke;
            clock_gettime(CLOCK_MONOTONIC, &woke);
            const long late_us = elapsedUs(next, woke);
            if (late_us > max_late_us) {
                max_late_us = late_us;
            }
        }
    }

        if (periodic) {
        struct timespec end;
        clock_gettime(CLOCK_MONOTONIC, &end);
        const long expected_ms = static_cast<long>(sequence) * (period_ns / 1000000L);
        const long elapsed_ms = elapsedUs(start, end) / 1000L;
        printf("cycles %u, expected %ld ms, elapsed %ld ms, drift %ld ms, max wake-up delay %ld us\n",
               static_cast<unsigned>(sequence), expected_ms, elapsed_ms,
               elapsed_ms - expected_ms, max_late_us);
    }

        if (latency_path != NULL) {
        FILE* out = fopen(latency_path, "w");
        if (out != NULL) {
            fprintf(out, "sequence,latency_us\n");
            for (std::size_t i = 0; i < latencies_us.size(); i++) {
                fprintf(out, "%u,%ld\n", static_cast<unsigned>(i + 1), latencies_us[i]);
            }
            fclose(out);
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