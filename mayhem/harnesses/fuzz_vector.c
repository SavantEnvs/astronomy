/* User-defined stars, constellation lookup, refraction and its inverse, sphere/vector conversion,
 * rotation matrix algebra, illumination and libration. */
#include "fuzz_input.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fz_t f = {data, size, 0};
    fz_reset_state();
    astro_time_t t = fz_time(&f, 1.1e6);
    astro_body_t star = (astro_body_t)(BODY_STAR1 + fz_u8(&f) % 9); /* includes one past STAR8 */
    double ra = fz_range(&f, -48.0, 48.0), dec = fz_range(&f, -180.0, 180.0), dist = fz_range(&f, -10.0, 1e9);
    double cra = fz_range(&f, -48.0, 48.0), cdec = fz_range(&f, -180.0, 180.0);
    astro_refraction_t refr = (astro_refraction_t)(fz_u8(&f) % 4);
    double alt = fz_range(&f, -1000.0, 1000.0);
    double lat = fz_range(&f, -720.0, 720.0), lon = fz_range(&f, -720.0, 720.0), d = fz_range(&f, -10.0, 1e9);
    double vx = fz_range(&f, -1e6, 1e6), vy = fz_range(&f, -1e6, 1e6), vz = fz_range(&f, -1e6, 1e6);
    astro_body_t body = fz_body(&f);
    int npiv = fz_u8(&f) % 8;
    if (f.bad) return -1;

    if (Astronomy_DefineStar(star, ra, dec, dist) == ASTRO_SUCCESS) {
        Astronomy_GeoVector(star, t, ABERRATION);
        Astronomy_HelioVector(star, t);
        astro_observer_t obs = Astronomy_MakeObserver(0, 0, 0);
        Astronomy_Equator(star, &t, obs, EQUATOR_OF_DATE, NO_ABERRATION);
    }
    Astronomy_Constellation(cra, cdec);
    Astronomy_Refraction(refr, alt);
    Astronomy_InverseRefraction(refr, alt);

    astro_rotation_t r = Astronomy_IdentityMatrix();
    for (int i = 0; i < npiv; i++) {
        int axis = (int)(fz_u8(&f) % 4);
        double ang = fz_range(&f, -1e4, 1e4);
        if (f.bad) return -1;
        astro_rotation_t p = Astronomy_Pivot(r, axis, ang);
        if (p.status == ASTRO_SUCCESS) r = Astronomy_CombineRotation(r, p);
    }
    r = Astronomy_InverseRotation(r);

    astro_vector_t v = {ASTRO_SUCCESS, vx, vy, vz, t};
    astro_vector_t rv = Astronomy_RotateVector(r, v);
    astro_state_vector_t s = {ASTRO_SUCCESS, vx, vy, vz, vz, vx, vy, t};
    Astronomy_RotateState(r, s);
    astro_spherical_t sph = Astronomy_SphereFromVector(rv);
    Astronomy_EquatorFromVector(rv);
    Astronomy_HorizonFromVector(rv, refr);
    Astronomy_VectorLength(rv);
    Astronomy_AngleBetween(v, rv);
    astro_spherical_t in = {ASTRO_SUCCESS, lat, lon, d};
    Astronomy_VectorFromSphere(in, t);
    Astronomy_VectorFromHorizon(in, t, refr);
    if (sph.status == ASTRO_SUCCESS) Astronomy_VectorFromSphere(sph, t);
    Astronomy_Atmosphere(alt);
    Astronomy_Illumination(body, t);
    Astronomy_Libration(t);
    Astronomy_GeoMoon(t);
    return 0;
}
