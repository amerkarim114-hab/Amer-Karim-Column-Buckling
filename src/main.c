/* Amer Karim Column Buckling command line. MIT License. */
#include "buckling.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(void) {
    printf(
        "Amer Karim - column buckling (Euler and Johnson)\n"
        "\n"
        "usage: buckling --section round|rect --d DEPTH --length L [options]\n"
        "\n"
        "  --section   round or rect (default round)\n"
        "  --d         diameter, or depth in the buckling direction, m\n"
        "  --b         width, rectangles only, m\n"
        "  --length    column length, m\n"
        "  --K         effective length factor (default 1.0)\n"
        "  --E         Young modulus, Pa (default 200e9 steel)\n"
        "  --sy        yield stress, Pa (default 250e6)\n"
        "  --fos       factor of safety (default 2.5)\n"
        "  --json      machine readable output\n"
        "\n"
        "example:\n"
        "  buckling --section round --d 0.05 --length 2 --json\n");
}

static int set_double(double *slot, const char *text, const char *flag) {
    char *end = NULL;
    const double v = strtod(text, &end);
    if (end == text || (end && *end != '\0')) {
        fprintf(stderr, "%s needs a number, got '%s'\n", flag, text);
        return 0;
    }
    *slot = v;
    return 1;
}

int main(int argc, char **argv) {
    section_t s;
    s.type = SECTION_ROUND;
    s.d = 0.0;
    s.b = 0.0;
    double length = 0.0, k = 1.0, e = 200e9, sy = 250e6, fos = 2.5;
    int json = 0;

    for (int i = 1; i < argc; ++i) {
        const char *a = argv[i];
        const char *v = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0) { usage(); return 0; }
        if (strcmp(a, "--json") == 0) { json = 1; continue; }
        if (!v) { fprintf(stderr, "%s needs a value\n", a); return 2; }
        if (strcmp(a, "--section") == 0) {
            if (strcmp(v, "round") == 0) s.type = SECTION_ROUND;
            else if (strcmp(v, "rect") == 0) s.type = SECTION_RECT;
            else { fprintf(stderr, "section must be round or rect\n"); return 2; }
        } else if (strcmp(a, "--d") == 0) {
            if (!set_double(&s.d, v, a)) return 2;
        } else if (strcmp(a, "--b") == 0) {
            if (!set_double(&s.b, v, a)) return 2;
        } else if (strcmp(a, "--length") == 0) {
            if (!set_double(&length, v, a)) return 2;
        } else if (strcmp(a, "--K") == 0) {
            if (!set_double(&k, v, a)) return 2;
        } else if (strcmp(a, "--E") == 0) {
            if (!set_double(&e, v, a)) return 2;
        } else if (strcmp(a, "--sy") == 0) {
            if (!set_double(&sy, v, a)) return 2;
        } else if (strcmp(a, "--fos") == 0) {
            if (!set_double(&fos, v, a)) return 2;
        } else {
            fprintf(stderr, "unknown option %s\n", a);
            usage();
            return 2;
        }
        ++i;
    }
    if (s.d <= 0.0 || length <= 0.0) {
        usage();
        return 2;
    }

    const buckle_result r = buckle_analyse(&s, length, k, e, sy, fos);
    if (json) {
        printf("{\"status\":\"%s\",\"message\":\"%s\",\"mode\":\"%s\","
               "\"area\":%.10g,\"inertia\":%.10g,\"radius\":%.10g,"
               "\"slenderness\":%.10g,\"transition\":%.10g,"
               "\"critical_stress\":%.10g,\"critical_load\":%.10g,"
               "\"yield_load\":%.10g,\"allowable_load\":%.10g,"
               "\"length\":%.10g,\"K\":%.10g,\"E\":%.10g,\"sy\":%.10g,\"fos\":%.10g}\n",
               buckle_status_name(r.status), r.message,
               r.johnson ? "johnson" : "euler", r.area, r.inertia, r.radius,
               r.slenderness, r.transition, r.critical_stress, r.critical_load,
               r.yield_load, r.allowable_load, length, k, e, sy, fos);
    } else {
        printf("Amer Karim column buckling\n");
        printf("status %s%s%s\n", buckle_status_name(r.status),
               r.message[0] ? " - " : "", r.message);
        if (r.status != BUCKLE_OK) return 2;
        printf("area %.6g m^2   inertia %.6g m^4   radius %.6g m\n", r.area, r.inertia, r.radius);
        printf("slenderness %.2f   transition %.2f   mode %s\n", r.slenderness, r.transition,
               r.johnson ? "johnson" : "euler");
        printf("critical stress %.4f MPa   critical load %.4f kN\n", r.critical_stress / 1e6,
               r.critical_load / 1e3);
        printf("yield load %.4f kN   allowable load %.4f kN at fos %.2f\n",
               r.yield_load / 1e3, r.allowable_load / 1e3, fos);
    }
    return (r.status == BUCKLE_OK) ? 0 : 2;
}
