#include <cerrno>
#include <cstdio>
#include <cstring>
#include <sys/neutrino.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include "controller.hpp"
#include "messages.hpp"
#include "request_handler.hpp"
#include "transition_log.hpp"

union ServerInbox {
    Request request;
    struct _pulse pulse;
};

int main() {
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
    while (running) {
        struct _msg_info info;
        rcvid_t rcvid = MsgReceive(attach->chid, &inbox, sizeof(inbox), &info);
        if (rcvid == -1) {
            printf("MsgReceive failed: %s\n", strerror(errno));
            break;
        }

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

        Reply reply = handler.handle(inbox.request);
        MsgReply(rcvid, EOK, &reply, sizeof(reply));
    }

    name_detach(attach, 0);
    printf("controller: client disconnected, bye\n");
    return 0;
}