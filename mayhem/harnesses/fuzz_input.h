/* Shared byte reader for the Astronomy Engine API harnesses.
 * The library has no parser: untrusted input is numeric API arguments, so each harness
 * decodes the fuzz bytes into finite, range-clamped doubles, ints and enum values. */
#ifndef FUZZ_INPUT_H
#define FUZZ_INPUT_H
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "astronomy.h"

typedef struct { const uint8_t *p; size_t n; int bad; } fz_t;

/* Astronomy_Reset() frees only the Pluto cache: the user-star table that Astronomy_DefineStar
 * writes is process-global and the API cannot undefine a star. Call this first in every input of a
 * harness that defines stars, so STAR1..8 always start from the same fixed definition and each
 * input's result depends only on that input. */
static inline void fz_reset_state(void) {
    Astronomy_Reset();
    for (int b = BODY_STAR1; b <= BODY_STAR8; b++)
        Astronomy_DefineStar((astro_body_t)b, 0.0, 0.0, 1000.0);
}

static inline uint8_t fz_u8(fz_t *f) {
    if (f->n == 0) return 0;
    f->n--; return *f->p++;
}

static inline uint32_t fz_u32(fz_t *f) {
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) v = (v << 8) | fz_u8(f);
    return v;
}

/* A raw double from 8 bytes; non-finite values mark the input as invalid (rejected with -1). */
static inline double fz_raw(fz_t *f) {
    uint8_t b[8] = {0};
    for (int i = 0; i < 8; i++) b[i] = fz_u8(f);
    double d; memcpy(&d, b, sizeof d);
    if (!isfinite(d)) { f->bad = 1; return 0.0; }
    return d;
}

/* A finite double mapped into [lo, hi]: out-of-range values are folded back with fmod. */
static inline double fz_range(fz_t *f, double lo, double hi) {
    double d = fz_raw(f);
    if (d >= lo && d <= hi) return d;
    double span = hi - lo;
    double r = fmod(fabs(d), span);
    return lo + r;
}

/* Any body code the API accepts, plus a few invalid ones to reach BODY_INVALID handling. */
static inline astro_body_t fz_body(fz_t *f) {
    static const int codes[] = {
        BODY_MERCURY, BODY_VENUS, BODY_EARTH, BODY_MARS, BODY_JUPITER, BODY_SATURN,
        BODY_URANUS, BODY_NEPTUNE, BODY_PLUTO, BODY_SUN, BODY_MOON, BODY_EMB, BODY_SSB,
        BODY_STAR1, BODY_STAR2, BODY_STAR3, BODY_STAR4, BODY_STAR5, BODY_STAR6, BODY_STAR7,
        BODY_STAR8, BODY_INVALID, 13, 100, 109,
    };
    return (astro_body_t)codes[fz_u8(f) % (sizeof codes / sizeof codes[0])];
}

/* Time as UT days since J2000, about +-3000 years. */
static inline astro_time_t fz_time(fz_t *f, double span_days) {
    return Astronomy_TimeFromDays(fz_range(f, -span_days, span_days));
}

static inline astro_observer_t fz_observer(fz_t *f) {
    double lat = fz_range(f, -90.0, 90.0);
    double lon = fz_range(f, -180.0, 180.0);
    double h = fz_range(f, -500.0, 10000.0);
    return Astronomy_MakeObserver(lat, lon, h);
}

#endif
