# Method

## Slenderness

```
r = sqrt(I / A)            radius of gyration of the section
lambda = K L / r           K is the effective length factor, L the real length
```

`K` folds the end conditions into one number: `0.5` fixed-fixed, `0.7` fixed-pinned, `1.0`
pinned-pinned, `2.0` fixed-free.

## Two branches

A column fails in one of two ways, and which one depends on whether the stress at failure would
exceed the proportional limit.

```
lambda_c = sqrt(2 pi^2 E / sy)
```

- `lambda >= lambda_c`: Euler, elastic buckling, `sigma_cr = pi^2 E / lambda^2`.
- `lambda < lambda_c`: Johnson, inelastic buckling,
  `sigma_cr = sy (1 - sy lambda^2 / (4 pi^2 E))`.

At `lambda = lambda_c` both give `sigma_cr = sy / 2`. That is the check that the branch switch is
continuous, and the test suite asserts it (`test_transition_and_continuity`).

The critical stress is capped at `sy`: a stocky column fails by yielding, not by an elastic
instability, so reporting `1.4 sy` for a very short column would be nonsense.

## Loads

```
P_cr = sigma_cr A          P_y = sy A          P_allow = P_cr / FoS
```

`P_y` is reported next to `P_cr` because a design is limited by whichever is smaller, and for a
stocky column those two numbers are close enough that a reader should see both.

## Worked example

Solid steel bar, `d = 50 mm`, `L = 2 m`, pinned both ends, `E = 200 GPa`, `sy = 250 MPa`.

```
A = pi 0.05^2 / 4 = 1.9635e-3 m^2
I = pi 0.05^4 / 64 = 3.0680e-7 m^4
r = sqrt(I/A) = 0.0125 m = d/4
lambda = 2 / 0.0125 = 160
lambda_c = sqrt(2 pi^2 200e9 / 250e6) = 125.66
lambda > lambda_c  ->  Euler
sigma_cr = pi^2 200e9 / 160^2 = 77.11 MPa
P_cr = 77.11e6 * 1.9635e-3 = 151.4 kN
P_y  = 250e6 * 1.9635e-3 = 490.9 kN
P_allow at FoS 2.5 = 60.6 kN
```

Every one of those numbers is asserted in the test suite.
