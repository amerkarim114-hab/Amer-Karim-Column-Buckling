/* Amer Karim Column Buckling. MIT License. */
#include "buckling.h"

#include <math.h>

#define PI 3.14159265358979323846

double section_area(const section_t *s) {
    if (!s || s->d <= 0.0) return 0.0;
    if (s->type == SECTION_ROUND) return PI * s->d * s->d / 4.0;
    if (s->b <= 0.0) return 0.0;
    return s->b * s->d;
}

double section_inertia(const section_t *s) {
    if (!s || s->d <= 0.0) return 0.0;
    if (s->type == SECTION_ROUND) return PI * pow(s->d, 4.0) / 64.0;
    if (s->b <= 0.0) return 0.0;
    /* bending about the axis perpendicular to the depth d */
    return s->b * pow(s->d, 3.0) / 12.0;
}

double section_radius(const section_t *s) {
    const double a = section_area(s);
    if (a <= 0.0) return 0.0;
    return sqrt(section_inertia(s) / a);
}

double euler_stress(double e_modulus, double slenderness) {
    if (e_modulus <= 0.0 || slenderness <= 0.0) return 0.0;
    return PI * PI * e_modulus / (slenderness * slenderness);
}

double johnson_stress(double e_modulus, double yield_stress, double slenderness) {
    if (e_modulus <= 0.0 || yield_stress <= 0.0) return 0.0;
    if (slenderness < 0.0) return 0.0;
    return yield_stress * (1.0 - yield_stress * slenderness * slenderness /
                                    (4.0 * PI * PI * e_modulus));
}

double transition_slenderness(double e_modulus, double yield_stress) {
    if (e_modulus <= 0.0 || yield_stress <= 0.0) return 0.0;
    return sqrt(2.0 * PI * PI * e_modulus / yield_stress);
}

const char *buckle_status_name(buckle_status s) {
    switch (s) {
        case BUCKLE_OK: return "ok";
        case BUCKLE_BAD_SECTION: return "bad_section";
        case BUCKLE_BAD_LENGTH: return "bad_length";
        case BUCKLE_BAD_MATERIAL: return "bad_material";
        case BUCKLE_BAD_FACTOR: return "bad_factor";
    }
    return "unknown";
}

buckle_result buckle_analyse(const section_t *s, double length, double k_factor,
                             double e_modulus, double yield_stress, double fos) {
    buckle_result r;
    r.area = 0.0;
    r.inertia = 0.0;
    r.radius = 0.0;
    r.slenderness = 0.0;
    r.transition = 0.0;
    r.critical_stress = 0.0;
    r.critical_load = 0.0;
    r.yield_load = 0.0;
    r.allowable_load = 0.0;
    r.johnson = 0;
    r.status = BUCKLE_OK;
    r.message = "";

    if (!s || s->d <= 0.0 || (s->type == SECTION_RECT && s->b <= 0.0)) {
        r.status = BUCKLE_BAD_SECTION;
        r.message = "section dimensions must be positive";
        return r;
    }
    if (!(length > 0.0) || !(k_factor > 0.0)) {
        r.status = BUCKLE_BAD_LENGTH;
        r.message = "length and effective length factor must be positive";
        return r;
    }
    if (!(e_modulus > 0.0) || !(yield_stress > 0.0)) {
        r.status = BUCKLE_BAD_MATERIAL;
        r.message = "modulus and yield stress must be positive";
        return r;
    }
    if (!(fos > 0.0)) {
        r.status = BUCKLE_BAD_FACTOR;
        r.message = "factor of safety must be positive";
        return r;
    }

    r.area = section_area(s);
    r.inertia = section_inertia(s);
    r.radius = section_radius(s);
    r.slenderness = k_factor * length / r.radius;
    r.transition = transition_slenderness(e_modulus, yield_stress);

    if (r.slenderness >= r.transition) {
        r.critical_stress = euler_stress(e_modulus, r.slenderness);
        r.johnson = 0;
    } else {
        r.critical_stress = johnson_stress(e_modulus, yield_stress, r.slenderness);
        r.johnson = 1;
    }
    if (r.critical_stress > yield_stress) r.critical_stress = yield_stress;
    r.critical_load = r.critical_stress * r.area;
    r.yield_load = yield_stress * r.area;
    r.allowable_load = r.critical_load / fos;
    return r;
}
