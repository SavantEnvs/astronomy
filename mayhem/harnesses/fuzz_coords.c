/* Coordinate pipeline: nutation, precession, Earth rotation, terra / inverse_terra, the planet and
 * Moon position models and every rotation matrix, reached through the public API. */
#include "fuzz_input.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fz_t f = {data, size, 0};
    fz_reset_state();
    astro_time_t time = fz_time(&f, 1.1e6);
    astro_observer_t obs = fz_observer(&f);
    astro_body_t body = fz_body(&f);
    uint8_t flags = fz_u8(&f);
    double vx = fz_range(&f, -2.0, 2.0), vy = fz_range(&f, -2.0, 2.0), vz = fz_range(&f, -2.0, 2.0);
    double sra = fz_range(&f, 0.0, 24.0), sdec = fz_range(&f, -90.0, 90.0);
    double sdist = fz_range(&f, 1.0, 1e6);
    if (f.bad) return -1;

    astro_equator_date_t equdate = (flags & 1) ? EQUATOR_OF_DATE : EQUATOR_J2000;
    astro_aberration_t aberr = (flags & 2) ? ABERRATION : NO_ABERRATION;
    astro_refraction_t refr = (astro_refraction_t)((flags >> 2) % 3);

    if (body >= BODY_STAR1 && body <= BODY_STAR8)
        Astronomy_DefineStar(body, sra, sdec, sdist);

    astro_equatorial_t eq = Astronomy_Equator(body, &time, obs, equdate, aberr);
    if (eq.status == ASTRO_SUCCESS) {
        astro_equatorial_t eqd = Astronomy_Equator(body, &time, obs, EQUATOR_OF_DATE, aberr);
        if (eqd.status == ASTRO_SUCCESS)
            Astronomy_Horizon(&time, obs, eqd.ra, eqd.dec, refr);
        Astronomy_Ecliptic(eq.vec);
        Astronomy_HourAngle(body, &time, obs);
    }
    Astronomy_Horizon(&time, obs, sra, sdec, refr);

    astro_vector_t ov = Astronomy_ObserverVector(&time, obs, equdate);
    if (ov.status == ASTRO_SUCCESS)
        Astronomy_VectorObserver(&ov, equdate);
    /* inverse_terra on an arbitrary geocentric vector. */
    astro_vector_t v = {ASTRO_SUCCESS, vx * 1e-4, vy * 1e-4, vz * 1e-4, time};
    Astronomy_VectorObserver(&v, equdate);
    Astronomy_ObserverState(&time, obs, equdate);
    Astronomy_SiderealTime(&time);
    Astronomy_ObserverGravity(obs.latitude, obs.height);
    Astronomy_RotationAxis(body, &time);
    Astronomy_GeoVector(body, time, aberr);
    Astronomy_HelioVector(body, time);
    Astronomy_HelioDistance(body, time);
    Astronomy_EclipticLongitude(body, time);
    Astronomy_AngleFromSun(body, time);
    Astronomy_Elongation(body, time);
    Astronomy_SunPosition(time);
    Astronomy_EclipticGeoMoon(time);
    Astronomy_MoonPhase(time);

    astro_rotation_t r[] = {
        Astronomy_Rotation_EQD_EQJ(&time), Astronomy_Rotation_EQD_ECL(&time),
        Astronomy_Rotation_EQD_ECT(&time), Astronomy_Rotation_EQD_HOR(&time, obs),
        Astronomy_Rotation_EQJ_EQD(&time), Astronomy_Rotation_EQJ_ECT(&time),
        Astronomy_Rotation_EQJ_ECL(), Astronomy_Rotation_EQJ_HOR(&time, obs),
        Astronomy_Rotation_ECL_EQD(&time), Astronomy_Rotation_ECL_EQJ(),
        Astronomy_Rotation_ECL_HOR(&time, obs), Astronomy_Rotation_ECT_EQJ(&time),
        Astronomy_Rotation_ECT_EQD(&time), Astronomy_Rotation_HOR_EQD(&time, obs),
        Astronomy_Rotation_HOR_EQJ(&time, obs), Astronomy_Rotation_HOR_ECL(&time, obs),
        Astronomy_Rotation_EQJ_GAL(), Astronomy_Rotation_GAL_EQJ(),
    };
    astro_vector_t rv = {ASTRO_SUCCESS, vx, vy, vz, time};
    for (size_t i = 0; i < sizeof r / sizeof r[0]; i++)
        if (r[i].status == ASTRO_SUCCESS)
            rv = Astronomy_RotateVector(r[i], rv);
    return 0;
}
