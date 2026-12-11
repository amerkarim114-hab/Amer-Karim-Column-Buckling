/* Amer Karim - tests for the column buckling solver. */
#include "buckling.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define PI 3.14159265358979323846

static int checks = 0;
static int fails = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        ++checks;                                                        \
        if (!(cond)) {                                                   \
            ++fails;                                                     \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);       \
        }                                                                \
    } while (0)

static void near(double got, double want, double tol, const char *what, int line) {
    ++checks;
    if (!(fabs(got - want) <= tol)) {
        ++fails;
        printf("FAIL line %d  %s: got %.12g want %.12g (tol %g)\n", line, what, got, want, tol);
    }
}
#define NEAR(got, want, tol) near((got), (want), (tol), #got, __LINE__)

static section_t round_section(double d) {
    section_t s;
    s.type = SECTION_ROUND;
    s.d = d;
    s.b = 0.0;
    return s;
}

static section_t rect_section(double d, double b) {
    section_t s;
    s.type = SECTION_RECT;
    s.d = d;
    s.b = b;
    return s;
}

static void test_geometry(void) {
    section_t r = round_section(0.05);
    NEAR(section_area(&r), PI * 0.05 * 0.05 / 4.0, 1e-15);
    NEAR(section_inertia(&r), PI * pow(0.05, 4.0) / 64.0, 1e-18);
    NEAR(section_radius(&r), 0.0125, 1e-12);   /* solid circle: r = d / 4 */

    section_t q = rect_section(0.06, 0.04);
    NEAR(section_area(&q), 0.06 * 0.04, 1e-15);
    NEAR(section_inertia(&q), 0.04 * pow(0.06, 3.0) / 12.0, 1e-18);
    NEAR(section_radius(&q), 0.06 / sqrt(12.0), 1e-12);

    section_t bad = round_section(0.0);
    NEAR(section_area(&bad), 0.0, 0.0);
    NEAR(section_radius(&bad), 0.0, 0.0);
}

static void test_euler(void) {
    /* sigma = pi^2 E / lambda^2 */
    NEAR(euler_stress(200e9, 100.0), PI * PI * 200e9 / 1e4, 1e-6);
    NEAR(euler_stress(200e9, 200.0), PI * PI * 200e9 / 4e4, 1e-6);
    NEAR(euler_stress(0.0, 100.0), 0.0, 0.0);
    NEAR(euler_stress(200e9, 0.0), 0.0, 0.0);
    /* doubling the slenderness quarters the stress */
    NEAR(euler_stress(200e9, 300.0) * 4.0, euler_stress(200e9, 150.0), 1e-6);
}

static void test_transition_and_continuity(void) {
    const double e = 200e9, sy = 250e6;
    const double lc = transition_slenderness(e, sy);
    NEAR(lc, sqrt(2.0 * PI * PI * e / sy), 1e-9);
    NEAR(lc, 125.66370614359172, 1e-6);
    /* at the transition both formulas meet at half the yield stress */
    NEAR(euler_stress(e, lc), sy / 2.0, 1e-3);
    NEAR(johnson_stress(e, sy, lc), sy / 2.0, 1e-3);
    NEAR(euler_stress(e, lc), johnson_stress(e, sy, lc), 1e-3);
    /* Johnson starts at the yield stress and falls */
    NEAR(johnson_stress(e, sy, 0.0), sy, 1e-6);
    CHECK(johnson_stress(e, sy, 50.0) < sy);
    CHECK(johnson_stress(e, sy, 100.0) < johnson_stress(e, sy, 50.0));
}

static void test_steel_column_example(void) {
    /* 50 mm solid steel bar, 2 m long, pinned ends: lambda = 160, Euler applies. */
    const section_t s = round_section(0.05);
    const buckle_result r = buckle_analyse(&s, 2.0, 1.0, 200e9, 250e6, 2.5);
    CHECK(r.status == BUCKLE_OK);
    CHECK(r.johnson == 0);
    NEAR(r.radius, 0.0125, 1e-12);
    NEAR(r.slenderness, 160.0, 1e-9);
    NEAR(r.transition, 125.66370614359172, 1e-6);
    NEAR(r.critical_stress, 77106284.38454215, 1.0);
    NEAR(r.critical_load, 151397.8354, 1.0);
    NEAR(r.yield_load, 490873.8521, 1.0);
    NEAR(r.allowable_load, r.critical_load / 2.5, 1e-6);
}

static void test_short_column_uses_johnson(void) {
    const section_t s = round_section(0.05);
    const buckle_result r = buckle_analyse(&s, 0.4, 1.0, 200e9, 250e6, 2.0);
    CHECK(r.status == BUCKLE_OK);
    CHECK(r.johnson == 1);
    CHECK(r.slenderness < r.transition);
    NEAR(r.critical_stress, johnson_stress(200e9, 250e6, r.slenderness), 1e-6);
    CHECK(r.critical_stress < 250e6);
    CHECK(r.critical_stress > 125e6);
}

static void test_critical_stress_never_exceeds_yield(void) {
    const section_t s = round_section(0.2);
    for (double length = 0.05; length < 1.0; length += 0.05) {
        const buckle_result r = buckle_analyse(&s, length, 1.0, 200e9, 250e6, 1.5);
        CHECK(r.status == BUCKLE_OK);
        CHECK(r.critical_stress <= 250e6 + 1e-6);
        CHECK(r.critical_stress > 0.0);
        CHECK(!isnan(r.critical_load));
    }
}

static void test_length_and_k_monotonic(void) {
    const section_t s = round_section(0.05);
    double previous = 1e300;
    for (double length = 0.5; length <= 8.0; length += 0.5) {
        const buckle_result r = buckle_analyse(&s, length, 1.0, 200e9, 250e6, 2.5);
        CHECK(r.status == BUCKLE_OK);
        CHECK(r.critical_load < previous);
        previous = r.critical_load;
    }
    const buckle_result pinned = buckle_analyse(&s, 2.0, 1.0, 200e9, 250e6, 2.5);
    const buckle_result fixed = buckle_analyse(&s, 2.0, 0.5, 200e9, 250e6, 2.5);
    const buckle_result cantilever = buckle_analyse(&s, 2.0, 2.0, 200e9, 250e6, 2.5);
    CHECK(fixed.critical_load > pinned.critical_load);
    CHECK(cantilever.critical_load < pinned.critical_load);
    NEAR(fixed.slenderness, pinned.slenderness / 2.0, 1e-9);
    NEAR(cantilever.slenderness, pinned.slenderness * 2.0, 1e-9);
}

static void test_rectangle_column(void) {
    const section_t s = rect_section(0.06, 0.04);
    const buckle_result r = buckle_analyse(&s, 1.5, 1.0, 200e9, 250e6, 2.5);
    CHECK(r.status == BUCKLE_OK);
    NEAR(r.area, 0.0024, 1e-15);
    NEAR(r.radius, 0.06 / sqrt(12.0), 1e-12);
    NEAR(r.slenderness, 1.5 / (0.06 / sqrt(12.0)), 1e-9);
}

static void test_factor_of_safety(void) {
    const section_t s = round_section(0.05);
    const buckle_result a = buckle_analyse(&s, 2.0, 1.0, 200e9, 250e6, 1.0);
    const buckle_result b = buckle_analyse(&s, 2.0, 1.0, 200e9, 250e6, 3.0);
    NEAR(a.allowable_load, a.critical_load, 1e-9);
    NEAR(b.allowable_load, a.critical_load / 3.0, 1e-6);
    NEAR(a.yield_load, 250e6 * a.area, 1e-3);
}

static void test_errors(void) {
    const section_t good = round_section(0.05);
    CHECK(buckle_analyse(&good, 2.0, 1.0, 200e9, 250e6, 2.5).status == BUCKLE_OK);

    section_t zero = round_section(0.0);
    CHECK(buckle_analyse(&zero, 2.0, 1.0, 200e9, 250e6, 2.5).status == BUCKLE_BAD_SECTION);
    section_t rect_no_b = rect_section(0.05, 0.0);
    CHECK(buckle_analyse(&rect_no_b, 2.0, 1.0, 200e9, 250e6, 2.5).status == BUCKLE_BAD_SECTION);
    CHECK(buckle_analyse(&good, 0.0, 1.0, 200e9, 250e6, 2.5).status == BUCKLE_BAD_LENGTH);
    CHECK(buckle_analyse(&good, -1.0, 1.0, 200e9, 250e6, 2.5).status == BUCKLE_BAD_LENGTH);
    CHECK(buckle_analyse(&good, 2.0, 0.0, 200e9, 250e6, 2.5).status == BUCKLE_BAD_LENGTH);
    CHECK(buckle_analyse(&good, 2.0, 1.0, 0.0, 250e6, 2.5).status == BUCKLE_BAD_MATERIAL);
    CHECK(buckle_analyse(&good, 2.0, 1.0, 200e9, 0.0, 2.5).status == BUCKLE_BAD_MATERIAL);
    CHECK(buckle_analyse(&good, 2.0, 1.0, 200e9, 250e6, 0.0).status == BUCKLE_BAD_FACTOR);
    CHECK(buckle_analyse(NULL, 2.0, 1.0, 200e9, 250e6, 2.5).status == BUCKLE_BAD_SECTION);

    CHECK(strcmp(buckle_status_name(BUCKLE_OK), "ok") == 0);
    CHECK(strcmp(buckle_status_name(BUCKLE_BAD_FACTOR), "bad_factor") == 0);
}

static void test_material_sweep(void) {
    const section_t s = round_section(0.03);
    const double materials[][2] = {
        {200e9, 250e6},   /* steel */
        {69e9, 55e6},     /* aluminium */
        {110e9, 200e6},   /* brass-ish */
        {10e9, 30e6},     /* timber-ish */
    };
    for (size_t i = 0; i < sizeof materials / sizeof materials[0]; ++i) {
        for (double length = 0.2; length < 4.0; length += 0.2) {
            const buckle_result r = buckle_analyse(&s, length, 1.0, materials[i][0],
                                                   materials[i][1], 2.0);
            CHECK(r.status == BUCKLE_OK);
            CHECK(r.critical_stress > 0.0);
            CHECK(r.critical_stress <= materials[i][1] + 1e-6);
            CHECK(r.allowable_load < r.critical_load + 1e-9);
            CHECK(r.transition > 0.0);
            if (r.slenderness >= r.transition) {
                NEAR(r.critical_stress, euler_stress(materials[i][0], r.slenderness), 1e-3);
                CHECK(r.johnson == 0);
            } else {
                NEAR(r.critical_stress,
                     johnson_stress(materials[i][0], materials[i][1], r.slenderness), 1e-3);
                CHECK(r.johnson == 1);
            }
        }
    }
}

int main(void) {
    test_geometry();
    test_euler();
    test_transition_and_continuity();
    test_steel_column_example();
    test_short_column_uses_johnson();
    test_critical_stress_never_exceeds_yield();
    test_length_and_k_monotonic();
    test_rectangle_column();
    test_factor_of_safety();
    test_errors();
    test_material_sweep();
    printf("%d checks, %d failures\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
