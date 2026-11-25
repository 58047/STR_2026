#pragma once

#include <cstdint>

// Latence maximale estimée de l'OS Linux (ex: 100 µs = 100 000 ns)
// À ajuster selon votre noyau (PREEMPT_RT vs standard)
constexpr int64_t OS_MAX_LATENCY_NS = 100'000;

/**
 * Récupère le temps actuel monotone en nanosecondes.
 * Renvoie 0 en cas de succès, ou une valeur errno.
 */
int now_ns(int64_t* out_ns);

/**
 * Endort le thread jusqu'à l'échéance absolue deadline_ns (CLOCK_MONOTONIC).
 * Renvoie 0 en cas de succès, ou une valeur errno.
 */
int sleep_until(int64_t deadline_ns);

/**
 * Comme sleep_until(), mais se réveille volontairement trop tôt (de OS_MAX_LATENCY_NS),
 * puis attend activement l'échéance pour une précision sub-microseconde.
 * Renvoie 0 en cas de succès, ou une valeur errno.
 */
int compensated_sleep_until(int64_t deadline_ns);
