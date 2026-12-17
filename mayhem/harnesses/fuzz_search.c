/* Event searches: the Astronomy_Search root finder, rise/set, altitude, hour angle, Moon phases,
 * seasons, eclipses, transits, apsides, elongation, peak magnitude and lunar nodes. */
#include "fuzz_input.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fz_t f = {data, size, 0};
    fz_reset_state();
    uint8_t sel = fz_u8(&f);
    astro_time_t t = fz_time(&f, 1.1e6);
    astro_observer_t obs = fz_observer(&f);
    astro_body_t body = fz_body(&f);
    astro_body_t body2 = fz_body(&f);
    astro_direction_t dir = (fz_u8(&f) & 1) ? DIRECTION_RISE : DIRECTION_SET;
    double limit = fz_range(&f, -400.0, 400.0);
    double a = fz_raw(&f);
    double sra = fz_range(&f, 0.0, 24.0), sdec = fz_range(&f, -90.0, 90.0);
    if (f.bad) return -1;

    if (body >= BODY_STAR1 && body <= BODY_STAR8)
        Astronomy_DefineStar(body, sra, sdec, 1000.0);

    switch (sel % 18) {
    case 0: Astronomy_SearchRiseSetEx(body, obs, dir, t, limit, fmod(fabs(a), 1e5)); break;
    case 1: Astronomy_SearchAltitude(body, obs, dir, t, limit, fmod(a, 90.0)); break;
    case 2: Astronomy_SearchHourAngleEx(body, obs, fmod(fabs(a), 24.0), t, (int)dir); break;
    case 3: Astronomy_SearchMoonPhase(fmod(a, 360.0), t, limit); break;
    case 4: {
        astro_moon_quarter_t mq = Astronomy_SearchMoonQuarter(t);
        if (mq.status == ASTRO_SUCCESS) Astronomy_NextMoonQuarter(mq);
        break;
    }
    case 5: Astronomy_Seasons((int)fmod(a, 10000.0)); break;
    case 6: {
        astro_lunar_eclipse_t e = Astronomy_SearchLunarEclipse(t);
        if (e.status == ASTRO_SUCCESS) Astronomy_NextLunarEclipse(e.peak);
        break;
    }
    case 7: {
        astro_global_solar_eclipse_t e = Astronomy_SearchGlobalSolarEclipse(t);
        if (e.status == ASTRO_SUCCESS) Astronomy_NextGlobalSolarEclipse(e.peak);
        break;
    }
    case 8: {
        astro_local_solar_eclipse_t e = Astronomy_SearchLocalSolarEclipse(t, obs);
        if (e.status == ASTRO_SUCCESS) Astronomy_NextLocalSolarEclipse(e.peak.time, obs);
        break;
    }
    case 9: {
        astro_transit_t tr = Astronomy_SearchTransit(body, t);
        if (tr.status == ASTRO_SUCCESS) Astronomy_NextTransit(body, tr.finish);
        break;
    }
    case 10: {
        astro_apsis_t ap = Astronomy_SearchLunarApsis(t);
        if (ap.status == ASTRO_SUCCESS) Astronomy_NextLunarApsis(ap);
        break;
    }
    case 11: {
        astro_apsis_t ap = Astronomy_SearchPlanetApsis(body, t);
        if (ap.status == ASTRO_SUCCESS) Astronomy_NextPlanetApsis(body, ap);
        break;
    }
    case 12: Astronomy_SearchMaxElongation(body, t); break;
    case 13: Astronomy_SearchPeakMagnitude(body, t); break;
    case 14: {
        astro_node_event_t n = Astronomy_SearchMoonNode(t);
        if (n.status == ASTRO_SUCCESS) Astronomy_NextMoonNode(n);
        break;
    }
    case 15: Astronomy_SearchRelativeLongitude(body, fmod(a, 360.0), t); break;
    case 16: Astronomy_SearchSunLongitude(fmod(a, 360.0), t, limit); break;
    case 17:
        Astronomy_PairLongitude(body, body2, t);
        Astronomy_Illumination(body, t);
        Astronomy_PlanetOrbitalPeriod(body);
        break;
    }
    return 0;
}
