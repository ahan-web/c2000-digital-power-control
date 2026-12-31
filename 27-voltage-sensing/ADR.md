# ADR 27 · Validate the two taps before making a charging decision

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

Accepted for this teaching model.

## Context

I worked on voltage sensing and signal conditioning for CC/CV. Static evidence separates external terminal feedback from a link measurement used in duty conversion. The physical sensing points and circuit topology remain unknown.

## Decision

Represent a single differential front end with independent limits on both taps, their average, the output and the converter input. Invalidate a sample outside the window. Compare the ideal decoded voltage and the known battery voltage against the same inclusive charging threshold. Preserve the first invalid sample or decision mismatch even if the two decisions converge later.

## Options

Subtracting two digital channels retains individual readings and simplifies per-channel diagnostics. Each channel must accommodate its full voltage, and gain mismatch or sampling skew becomes a differential error. An analog difference stage uses one result and avoids interchannel skew in this model. It trades away visibility of each input and requires resistor matching, input headroom and sufficient rejection of common-mode changes. The model can inspect both taps only because it supplies them.

A single threshold on the decoded value would be shorter. It would classify an out-of-range input as usable and miss a valid measurement taken at the wrong point. A validity check alone misses the second case too.

## Revisit

Use a two-channel model if independent raw channels and sampling instants are available. Add transition memory and separate discharge rules before analyzing actual mode sequences.
