#include <cstdlib>
#include <time.h>

// Busy loop for the given seconds (default 20), then exit
int main(int argc, char* argv[]) {
    const long seconds = argc >= 2 ? std::atol(argv[1]) : 20;
    struct timespec start;
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &start);
    do {
        clock_gettime(CLOCK_MONOTONIC, &now);
    } while (now.tv_sec - start.tv_sec < seconds);
    return 0;
}