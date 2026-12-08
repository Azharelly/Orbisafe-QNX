#include <cerrno>
#include <cstdio>
#include <cstring>
#include <sys/neutrino.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <time.h>
#include <cstdlib>
#include <unistd.h>
#include <vector>
#include "controller.hpp"
#include "messages.hpp"
#include "request_handler.hpp"
#include "transition_log.hpp"


union ServerInbox {
    Request request;
    struct _pulse pulse;
};

constexpr std::uint64_t deadline_ns = 5ULL * 1000000ULL;  // 5 ms
constexpr std::uint64_t silence_ns = 200ULL * 1000000ULL;  // 200 ms

static std::uint64_t nowNs() {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return static_cast<std::uint64_t>(t.tv_sec) * 1000000000ULL
         + static_cast<std::uint64_t>(t.tv_nsec);
}

struct Sample {
    std::uint32_t sequence;
    std::uint64_t latency_us;
};

int main(int argc, char* argv[]) {
    // Test only (T08): delay <count> messages starting at sequence <from>
    const unsigned long delay_from = argc >= 3 ? std::strtoul(argv[1], NULL, 10) : 0;
    const unsigned long delay_count = argc >= 3 ? std::strtoul(argv[2], NULL, 10) : 0;
    name_attach_t* attach = name_attach(NULL, controller_service, 0);
    if (attach == NULL) {
        printf("name_attach failed: %s\n", strerror(errno));
        return 1;
    }

    Controller controller;
    const bool slog_ready = initSlog2();
    controller.setTransitionHandler([&](const Transition& t) {
        if (slog_ready) {
            logSlog2(t);
        }
    });
    RequestHandler handler(controller);

    printf("controller: waiting on \"%s\"\n", controller_service);

    ServerInbox inbox;
    bool running = true;

    std::uint32_t last_timestamp_ms = 0;
    std::vector<Sample> samples;

    while (running) {
        struct _msg_info info;
        TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_RECEIVE, NULL, &silence_ns, NULL);
        rcvid_t rcvid = MsgReceive(attach->chid, &inbox, sizeof(inbox), &info);
        if (rcvid == -1) {
            if (errno == ETIMEDOUT) {
                if (controller.state() != State::SafeMode) {
                    printf("silence: no message for 200 ms\n");
                }
                controller.onSilence(last_timestamp_ms + 200);
                continue;
            }
            printf("MsgReceive failed: %s\n", strerror(errno));
            break;
        }

        const std::uint64_t received_ns = nowNs();

        if (rcvid == 0) {
            if (inbox.pulse.code == _PULSE_CODE_DISCONNECT) {
                ConnectDetach(inbox.pulse.scoid);
                running = false;
            }
            continue;
        }

        if (static_cast<std::size_t>(info.msglen) < sizeof(Request)) {
            MsgError(rcvid, EBADMSG);
            continue;
        }

        last_timestamp_ms = inbox.request.timestamp_ms;

        Reply reply = handler.handle(inbox.request);
        if (reply.status == status_ok) {
            if (inbox.request.sequence >= delay_from && inbox.request.sequence < delay_from + delay_count) {
                usleep(10000);  // 10 ms, over the deadline
            }
            const std::uint64_t elapsed_ns = nowNs() - inbox.request.sent_ns;
            const bool missed = elapsed_ns > deadline_ns;
            
            if (missed) {
                printf("deadline miss: sequence %u, %llu us\n",
                       static_cast<unsigned>(inbox.request.sequence),
                       static_cast<unsigned long long>(elapsed_ns / 1000ULL));
            }
            controller.onDeadline(missed, inbox.request.timestamp_ms);
            reply.state = static_cast<std::uint16_t>(controller.state());
            reply.command = static_cast<std::uint16_t>(controller.command());
        }

        samples.push_back({inbox.request.sequence, (nowNs() - received_ns) / 1000ULL});

        MsgReply(rcvid, EOK, &reply, sizeof(reply));
    }

    const char* latency_path = std::getenv("LATENCY_CSV");
    if (latency_path != NULL) {
        FILE* out = fopen(latency_path, "w");
        if (out != NULL) {
            fprintf(out, "sequence,latency_us\n");
            for (const Sample& s : samples) {
                fprintf(out, "%u,%llu\n", static_cast<unsigned>(s.sequence),
                        static_cast<unsigned long long>(s.latency_us));
            }
            fclose(out);
        }
    }

    name_detach(attach, 0);
    printf("controller: client disconnected, bye\n");
    return 0;
}