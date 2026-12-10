#include <cstdio>
#include <cstring>
#include <cerrno>
#include <ha/ham.h>

constexpr const char* entity_name = "orbisafe_controller";
constexpr const char* controller_path = "/tmp/controller";

int main() {
    if (ham_connect(0) == -1) {
        printf("ham_connect failed: %s (is ham running?)\n", strerror(errno));
        return 1;
    }

    ham_entity_t* entity = ham_attach(entity_name, 0, -1, controller_path, 0);
    if (entity == NULL) {
        printf("ham_attach failed: %s\n", strerror(errno));
        return 1;
    }

    ham_condition_t* condition = ham_condition(entity, CONDDEATH, "death", HREARMAFTERRESTART);
    if (condition == NULL) {
        printf("ham_condition failed: %s\n", strerror(errno));
        return 1;
    }

    ham_action_t* action = ham_action_restart(condition, "restart", controller_path, HREARMAFTERRESTART);
    if (action == NULL) {
        printf("ham_action_restart failed: %s\n", strerror(errno));
        return 1;
    }

    printf("ham_watch: HAM starts %s and restarts it if it dies\n", controller_path);
    return 0;
}