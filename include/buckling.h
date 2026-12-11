/* Amer Karim Column Buckling - Euler and Johnson critical stress.
 * MIT License, Copyright (c) 2026 Amer Karim. */
#ifndef BUCKLING_H
#define BUCKLING_H

#include <stddef.h>

typedef enum { SECTION_ROUND = 0, SECTION_RECT = 1 } section_type;

typedef struct {
    section_type type;
    double d;   /* diameter for a round bar, depth in the buckling direction for a rectangle */
    double b;   /* width, rectangles only */
} section_t;

typedef enum {
    BUCKLE_OK = 0,
    BUCKLE_BAD_SECTION,
    BUCKLE_BAD_LENGTH,
    BUCKLE_BAD_MATERIAL,
    BUCKLE_BAD_FACTOR
} buckle_status;

typedef struct {
    double area;              /* m^2 */
    double inertia;           /* m^4 */
    double radius;            /* m, radius of gyration */
    double slenderness;       /* lambda = K L / r */
    double transition;        /* lambda_c = sqrt(2 pi^2 E / sy) */
    double critical_stress;   /* Pa */
    double critical_load;     /* N */
    double yield_load;        /* N */
    double allowable_load;    /* N, critical load / factor of safety */
    int johnson;              /* 1 when the Johnson parabola applies */
    buckle_status status;
    const char *message;
} buckle_result;

/* Geometry */
double section_area(const section_t *s);
double section_inertia(const section_t *s);
double section_radius(const section_t *s);

/* Material behaviour */
double euler_stress(double e_modulus, double slenderness);
double johnson_stress(double e_modulus, double yield_stress, double slenderness);
double transition_slenderness(double e_modulus, double yield_stress);

/* Full analysis. K is the effective length factor, fos the factor of safety. */
buckle_result buckle_analyse(const section_t *s, double length, double k_factor,
                             double e_modulus, double yield_stress, double fos);

const char *buckle_status_name(buckle_status s);

#endif /* BUCKLING_H */
