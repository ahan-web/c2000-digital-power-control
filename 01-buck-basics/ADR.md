# ADR 01 — Start with volt-second balance

Accepted for this host exercise.

## Context

The public TI example has both open and closed voltage-loop configurations. A read of output voltage occurs even in a configuration that does not correct duty from voltage error. The reviewed dual-output application has a different actuator.

## Decision

For the host lesson use the ideal continuous-current equilibrium. Give the predicted output its own input column and compare in volts. Select 0.001 V solely to make the equality boundary testable in decimal arithmetic. No instrument tolerance is implied.

## Alternatives

A switched circuit model would show ripple and loss of continuous conduction but would require component and timing assumptions. A fitted static gain would be cheap and could hide the exact input dependence under study.

## Cost and review trigger

The compact test rejects an invariant target after a line change. It cannot say how quickly a real output moves. Revisit for transient, light-load, minimum pulse or component stress questions, when a waveform or dynamic model becomes essential.

[Article](ARTICLE.md) · [Guide](README.md)
