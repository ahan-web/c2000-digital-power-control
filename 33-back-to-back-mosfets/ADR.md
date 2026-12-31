# Evaluate both polarities through every series element

**Status** · Adopted for the host exercise only.

## Evidence and scope

A symmetric protective pair is recalled. The exact connection and its control mapping are unknown. Only the educational switch is specified here.

## Decision

Use series continuity in each direction and keep an unknown device state unresolved. Compare common source and common drain with a single device. Include a short as a distinct state even though the static channel model gives it the same path as on.

## Alternatives and costs

A single device reduces conduction loss and drive complexity but leaves its diode. Both pairs add resistance. Common source offers a common gate reference. Common drain requires checking both source potentials. Neither arrangement by itself handles every single fault or provides thermal protection.

## When to revisit

Revisit with a verified schematic, bias and gate evidence, possible parallel paths, transient analysis and a quantified current measurement floor. A PWM record alone cannot supply those facts.

See the [replay](README.md) and the [article with sources](ARTICLE.md).
