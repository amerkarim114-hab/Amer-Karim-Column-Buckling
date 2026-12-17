<!-- ak-author -->
<p align="center">
  <a href="https://eng-amer-karim.vercel.app"><img src="author.png" width="88" height="88" alt="Eng. Amer Karim"></a><br>
  <a href="https://eng-amer-karim.vercel.app"><b>Eng. Amer Karim</b> — Senior 2027 · One Day or Day One</a>
</p>

---

# Amer Karim Column Buckling

Euler and Johnson critical stress for columns, in C11 with no dependencies. Give it a section, a
length and a material; it returns the slenderness, which formula governs, the critical stress, the
critical load, the yield load and the load you are allowed to put on it at a chosen factor of safety.

Built by **Amer Karim** for the engineering side of the Thanawiya work: the calculation behind a
steel strut, a timber post or an aluminium leg, with the transition between the two formulas handled
instead of assumed.

- Live page: https://amerkarim114-hab.github.io/Amer-Karim-Column-Buckling/
- Source: https://github.com/amerkarim114-hab/Amer-Karim-Column-Buckling

## Build and run

```bash
make            # builds build/buckling
make test       # builds and runs the test suite
make demo       # regenerates demo_data.json from the binary
```

```bash
./build/buckling --section round --d 0.05 --length 2
```

```
Amer Karim column buckling
status ok
area 0.0019635 m^2   inertia 3.06796e-07 m^4   radius 0.0125 m
slenderness 160.00   transition 125.66   mode euler
critical stress 77.1063 MPa   critical load 151.3978 kN
yield load 490.8739 kN   allowable load 60.5591 kN at fos 2.50
```

| Flag | Meaning |
|---|---|
| `--section` | `round` (solid bar) or `rect` (width `--b`, depth `--d`) |
| `--d`, `--b` | diameter, or depth and width in metres |
| `--length` | real column length, m |
| `--K` | effective length factor: 0.5 fixed-fixed, 0.7 fixed-pinned, 1.0 pinned-pinned, 2.0 fixed-free |
| `--E`, `--sy` | Young modulus and yield stress, Pa (steel defaults: 200 GPa, 250 MPa) |
| `--fos` | factor of safety applied to the critical load |
| `--json` | machine readable output |

Exit code `0` on success, `2` on bad input.

## Method

```
r      = sqrt(I / A)                     radius of gyration
lambda = K L / r                         slenderness
lambda_c = sqrt(2 pi^2 E / sy)           transition slenderness

lambda >= lambda_c :  sigma_cr = pi^2 E / lambda^2          (Euler, elastic)
lambda <  lambda_c :  sigma_cr = sy (1 - sy lambda^2/(4 pi^2 E))   (Johnson, inelastic)

P_cr = sigma_cr A        P_y = sy A        P_allow = P_cr / FoS
```

The two formulas meet at `sigma = sy / 2` when `lambda = lambda_c`; the test suite asserts that
continuity, because a solver that switches branches without checking the join can produce a jump
that looks like a result.

`sigma_cr` is capped at `sy`, so a very short column is reported at yield rather than above it.

## Sections

| Section | Area | Inertia | Radius |
|---|---|---|---|
| round, diameter d | pi d²/4 | pi d⁴/64 | d/4 |
| rect, depth d, width b | b d | b d³/12 | d/sqrt(12) |

Buckling is checked about the weak axis: pass the depth in the buckling direction as `--d`.

## Tests

`make test` runs 699 checks:

- Area, inertia and radius for both section types, including the closed forms `d/4` and `d/sqrt(12)`.
- Euler formula at several slenderness values, its inverse square scaling, and its behaviour at
  zero or negative input.
- The transition slenderness against `sqrt(2 pi^2 E / sy)`, and continuity of the two formulas there
  to within a milliPascal.
- A worked steel column (50 mm bar, 2 m, pinned) checked against hand numbers for radius,
  slenderness, critical stress, critical load, yield load and allowable load.
- Short columns using Johnson, and the critical stress never exceeding yield over a length sweep.
- Critical load falling monotonically with length, and the `K` factor scaling slenderness exactly.
- A rectangle column, the factor of safety dividing the critical load, and every error path
  (zero section, zero length, zero modulus, zero yield, zero factor of safety, null section).
- A sweep over four materials and twenty lengths, checking that the branch used is the one the
  slenderness demands and that the stress matches the formula of that branch.

CI runs the suite on GCC and Clang, checks the Euler and Johnson cases against theory, checks that
bad input is rejected, and regenerates the demo data.

## The live page

`index.html` reads `demo_data.json`, written by `tools/gen_demo.py` from 126 real runs of the
binary: five columns (slender and stocky steel, aluminium, timber, fixed-ended steel) and a curve of
critical stress against slenderness from 0.1 m to 6.1 m.

## Limits

- Euler and Johnson only: no Perry-Robertson, no AISC curve, no lateral torsional buckling, no
  built-up or tapered sections.
- Idealised end conditions through `K`; real connections need judgement.
- No residual stress, no initial bow, no load eccentricity.

## License

MIT, Copyright (c) 2026 Amer Karim. See [LICENSE](LICENSE).
