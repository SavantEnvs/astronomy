/* Gravity simulator (heap-allocated body arrays, index handling), state vectors, Lagrange points
 * and Jupiter's moons. */
#include "fuzz_input.h"

#define MAXBODIES 8

static astro_state_vector_t fz_state(fz_t *f, astro_time_t t) {
    astro_state_vector_t s;
    s.status = ASTRO_SUCCESS;
    s.x = fz_range(f, -50.0, 50.0); s.y = fz_range(f, -50.0, 50.0); s.z = fz_range(f, -50.0, 50.0);
    s.vx = fz_range(f, -0.1, 0.1); s.vy = fz_range(f, -0.1, 0.1); s.vz = fz_range(f, -0.1, 0.1);
    s.t = t;
    return s;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fz_t f = {data, size, 0};
    Astronomy_Reset();
    astro_time_t t = fz_time(&f, 1.1e6);
    astro_body_t origin = fz_body(&f);
    astro_body_t major = fz_body(&f), minor = fz_body(&f);
    int point = (int)(fz_u8(&f) % 7);
    int n = (int)(fz_u8(&f) % (MAXBODIES + 1));
    int steps = (int)(fz_u8(&f) % 4) + 1;
    double dt = fz_range(&f, -50.0, 50.0);
    astro_state_vector_t st[MAXBODIES];
    for (int i = 0; i < n; i++) st[i] = fz_state(&f, t);
    astro_state_vector_t ms = fz_state(&f, t), ns = fz_state(&f, t);
    double mm = fz_range(&f, 0.0, 1e-3), nm = fz_range(&f, 0.0, 1e-3);
    if (f.bad) return -1;

    astro_grav_sim_t *sim = NULL;
    if (Astronomy_GravSimInit(&sim, origin, t, n, n ? st : NULL) == ASTRO_SUCCESS) {
        astro_time_t tt = t;
        for (int k = 0; k < steps; k++) {
            tt = Astronomy_AddDays(tt, dt);
            if (Astronomy_GravSimUpdate(sim, tt, n, n ? st : NULL) != ASTRO_SUCCESS) break;
        }
        for (int b = BODY_INVALID; b <= BODY_SSB + 1; b++)
            Astronomy_GravSimBodyState(sim, (astro_body_t)b);
        Astronomy_GravSimSwap(sim);
        Astronomy_GravSimTime(sim);
        Astronomy_GravSimNumBodies(sim);
        Astronomy_GravSimOrigin(sim);
    }
    Astronomy_GravSimFree(sim);

    Astronomy_LagrangePoint(point, t, major, minor);
    Astronomy_LagrangePointFast(point, ms, mm, ns, nm);
    Astronomy_MassProduct(major);
    Astronomy_JupiterMoons(t);
    Astronomy_BaryState(origin, t);
    Astronomy_HelioState(origin, t);
    Astronomy_GeoMoonState(t);
    Astronomy_GeoEmbState(t);
    return 0;
}
