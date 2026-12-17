/* Calendar <-> day-number conversion, delta-T models, FormatTime into a caller-sized buffer,
 * and body-name lookup (BodyCode / BodyName). */
#include <stdlib.h>
#include "fuzz_input.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fz_t f = {data, size, 0};
    Astronomy_Reset();
    astro_utc_t utc;
    utc.year = (int)(fz_u32(&f) % 2000001) - 1000000;
    utc.month = (int)(fz_u8(&f) % 16) - 1;
    utc.day = (int)(fz_u8(&f) % 40) - 2;
    utc.hour = (int)(fz_u8(&f) % 28) - 2;
    utc.minute = (int)(fz_u8(&f) % 64) - 2;
    utc.second = fz_range(&f, -1.0, 61.0);
    double days = fz_range(&f, -1e9, 1e9);
    double add = fz_range(&f, -1e7, 1e7);
    uint8_t fmt = fz_u8(&f), bufsize = fz_u8(&f) % 41;
    if (f.bad) return -1;

    astro_time_t times[4];
    times[0] = Astronomy_TimeFromUtc(utc);
    times[1] = Astronomy_MakeTime(utc.year, utc.month, utc.day, utc.hour, utc.minute, utc.second);
    times[2] = Astronomy_TimeFromDays(days);
    times[3] = Astronomy_AddDays(Astronomy_TerrestrialTime(days), add);
    for (int i = 0; i < 4; i++) {
        Astronomy_UtcFromTime(times[i]);
        char *buf = bufsize ? malloc(bufsize) : NULL;
        Astronomy_FormatTime(times[i], (astro_time_format_t)(fmt % 5), buf, bufsize);
        free(buf);
    }

    /* The rest of the input is a body name. */
    char *name = malloc(f.n + 1);
    if (!name) return 0;
    memcpy(name, f.p, f.n);
    name[f.n] = '\0';
    astro_body_t b = Astronomy_BodyCode(name);
    Astronomy_BodyName(b);
    free(name);
    return 0;
}
