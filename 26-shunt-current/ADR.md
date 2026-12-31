# ADR 26 · Keep the shunt small and preserve a separate validity result

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

Accepted for this teaching model.

## Evidence and question

My work covered shunt sensing, op amp conditioning and the current input to the DSP. Static review supports zero subtraction, scaling and piecewise correction. It cannot establish the original resistor, gain or disposition of rail codes. How should an independent exercise distinguish a small error from a lost observation?

## Decision

Use 5 mΩ and gain 40. Retain the unsigned code and return no current estimate at either endpoint. This separates potentially clipped endpoint codes from interior values that may admit calibration. An endpoint alone cannot establish clipping. A legitimate endpoint also becomes unavailable.

## Alternatives and consequences

At 4 A, 10 mΩ and gain 20 give the same 0.8 V excursion but dissipate 160 mW instead of 80 mW. That larger shunt halves the equivalent current error for a given input offset. The smaller shunt buys lower burden at the cost of greater sensitivity to that offset and a larger required gain. A larger gain alone would also consume more output swing.

Reporting an endpoint as the largest possible current preserves a continuous numeric interface but conflates different inputs. A validity result makes downstream handling explicit. This exercise stops before defining a controller response.

## Revisit

Reconsider the ratio with measured temperature rise, input noise, bandwidth, common-mode range and required bidirectional swing. Revisit endpoint rejection if independent overrange information becomes available.
