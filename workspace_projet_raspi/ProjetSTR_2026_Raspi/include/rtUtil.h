#pragma once

#include <cstdint>

#define NSEC_PER_SEC 1000000000LL

constexpr int64_t OS_MAX_LATENCY_NS = 100'000;

// Conversions entre struct timespec (secondes + nanosecondes) et un nombre
// entier de nanosecondes. Les calculs sur le temps (ajout d'une période,
// différences, comparaisons) se font en nanosecondes, ce qui évite de gérer
// la retenue entre tv_sec et tv_nsec ; on ne repasse en timespec que pour
// les appels système. (overflow après 292 ans environ)

int64_t timespec_to_ns(const struct timespec *ts);

struct timespec ns_to_timespec(int64_t ns);

// Temps actuel de CLOCK_MONOTONIC, en nanosecondes.
// (overflow après 292 ans environ)
// Renvoie 0 en cas de succès, ou une valeur errno.
int now_ns(int64_t *ns);

// Dort jusqu'à un instant absolu de CLOCK_MONOTONIC. Avec des échéances
// absolues (plutôt que des durées relatives), il n'y a pas de dérive : le
// temps de calcul et la latence de réveil ne s'ajoutent pas à la période.
// Renvoie 0 en cas de succès, ou le code d'erreur de clock_nanosleep().
int sleep_until(int64_t deadline_ns);

// Comme sleep_until(), mais en se réveillant volontairement trop tôt (de la
// latence max de l'OS), puis en attendant activement l'échéance : le réveil
// est plus précis, mais le CPU est occupé pendant cette attente active.
// Renvoie 0 en cas de succès, ou une valeur errno
int compensated_sleep_until(int64_t deadline_ns);
