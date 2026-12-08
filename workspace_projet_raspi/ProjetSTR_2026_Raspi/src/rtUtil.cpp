#include "rtUtil.h"
#include <ctime>
#include <cerrno>

int64_t timespec_to_ns(const struct timespec *ts)
{
    return (int64_t)ts->tv_sec * NSEC_PER_SEC + ts->tv_nsec;
}

struct timespec ns_to_timespec(int64_t ns)
{
    struct timespec ts = {
        .tv_sec = ns / NSEC_PER_SEC,
        .tv_nsec = ns % NSEC_PER_SEC,
    };
    return ts;
}

int now_ns(int64_t *ns)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return errno;
    }
    *ns = timespec_to_ns(&ts);
    return 0;
}

int sleep_until(int64_t deadline_ns)
{
    const struct timespec deadline = ns_to_timespec(deadline_ns);
    int err;
    // Interrompu par un signal : avec TIMER_ABSTIME, il suffit de se rendormir
    // jusqu'à la même échéance (pas de temps restant à calculer).
    do {
        err = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &deadline, NULL);
    } while (err == EINTR);
    return err;
}

int compensated_sleep_until(int64_t deadline_ns)
{
    int err = sleep_until(deadline_ns - OS_MAX_LATENCY_NS);
    if (err != 0) {
        return err;
    }

    // On s'est réveillé en avance : attente active
    // jusqu'à l'échéance
    int64_t t_ns = 0;
    do {
        err = now_ns(&t_ns);
        if (err != 0) {
            return err;
        }
    } while (t_ns < deadline_ns);
    return 0;
}
