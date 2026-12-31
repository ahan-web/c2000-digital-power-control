# ADR 09 · Put proportional action on measured current

**Accepted for the host experiment.** A static review identified proportional feedback on the measurement, integration of current error, a voltage feedforward term and an earlier limiting error. This establishes relationships between quantities. It supplies neither gains for the exercise nor a measured recovery time.

## Decision

Keep the I-P calculation in volts through the first limiter. Feed half of the previous limited-minus-raw difference back into the integrator. Store independent expected states in the fixture. Keep the final duty clamp visible. Judge the reference path with a frozen input, then compare both controllers on one unsaturated plant.

## Alternatives and cost

Proportional action on error gives a larger first response in the step example. A large step also asks for a larger immediate change. A dynamic reference prefilter could shape that demand at the cost of extra state and phase lag. Freezing integration under saturation avoids a tracking gain but requires a rule for errors that help release the clamp. Tracking the final achievable voltage would account for duty clipping and would require a trustworthy bus value, baseline and actuator model.

## Revisit

Revisit the residual source if the duty limit binds alone. Reconsider the reference path when a documented tracking requirement or disturbance test becomes available. A missed linear phase target calls for revisiting timing and compensation together. It cannot select between these two reference paths with identical linear feedback.

[Run the experiment](README.md) · [Article](ARTICLE.md)
