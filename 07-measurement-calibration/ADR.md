# 07 · Keep the line and validate the residual separately

**Accepted for the synthetic current channel.** Static evidence supports a two-point calculation, persistence logic and optional range correction. It gives no measured residual curve or acceptance threshold.

## Decision

Fit a positive line through two averaged anchors. Store the base zero, scale, range, unit and optional residual knots together. Interpolate additive corrections in code space, preserving both endpoints and verifying that the combined map increases. Compare independent check values before and after serialization.

## Tradeoffs

A single line is cheap and easy to inspect. It misses one check in this table. Independent offsets by region could fit individual points but jump at a boundary. Shared knots keep the value continuous, although the slope can change abruptly. Extra knots increase storage and validation work and can fit noise. A correction at the base zero shifts the actual zero crossing.

## Revisit when

Prefer the line if repeated independent checks support it. A sensor with inverted polarity, mandatory zero lock, temperature dependence or a different count range needs a new contract. A real storage format would also need versioning, integrity checks, recovery behavior and compatibility tests. A JSON round trip exercises none of those physical failure modes.
