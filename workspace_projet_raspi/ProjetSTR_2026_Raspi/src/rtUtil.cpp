#include "rtUtil.h"
#include <ctime>
#include <cerrno>

int now_ns(int64_t* out_ns) {
    if (!out_ns) {
        return EINVAL;
    }

    struct timespec ts {};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return errno;
    }

    *out_ns = static_cast<int64_t>(ts.tv_sec) * 1'000'000'000LL + ts.tv_nsec;
    return 0;
}

int sleep_until(int64_t deadline_ns) {
    // Si l'échéance est déjà passée ou négative, on ne dort pas
    if (deadline_ns <= 0) {
        return 0;
    }

    struct timespec ts {};
    ts.tv_sec  = deadline_ns / 1'000'000'000LL;
    ts.tv_nsec = deadline_ns % 1'000'000'000LL;

    int err = 0;
    // Boucle pour reprendre le sommeil si interrompu par un signal (EINTR)
    do {
        err = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, nullptr);
    } while (err == EINTR);

    return err;
}

int compensated_sleep_until(int64_t deadline_ns) {
    int err = sleep_until(deadline_ns - OS_MAX_LATENCY_NS);
    if (err != 0) {
        return err;
    }

    // On s'est réveillé en avance : attente active jusqu'à l'échéance
    int64_t t_ns = 0;
    do {
        err = now_ns(&t_ns);
        if (err != 0) {
            return err;
        }
    } while (t_ns < deadline_ns);

    return 0;
}
