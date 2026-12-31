# ADR 24 · Keep the complete busy path in RAM

**Status** · Selected for the teaching model.

## Evidence boundary

The application shows flash initialization and RAM functions. I cannot identify the historical updater's API version or placement. The reference here is [TI SPNU629A, §§2.3.3 and 3.5.2](https://www.ti.com/lit/ug/spnu629a/spnu629a.pdf). The resource split comes from [SPRUHM8K, §§3.12.4 and 3.12.14](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf).

## Decision

Model a RAM worker with exclusive use of the shared pump and access to its own bank. A resident manager may run outside the busy interval. Require the listed writer path, including data reads, to use RAM throughout that interval. This conservative teaching rule deliberately models fewer memory regions than the device supports. Require command acceptance, completion, final status and a comparison over the entire declared range before reporting success. Model clock and ECC reviews as separate supplied facts.

## Alternatives and cost

Keeping a larger self-contained kernel in RAM reduces the number of boundaries to inspect but costs space and a separate load and entry path. A small worker lets the manager remain resident. Its return path, constants and interrupt dependencies can pull flash back into the interval. That review must be repeated as the build changes. Checking only the API entry point is cheap and misses a table accessed by an interrupt.

## Revisit

Reopen the decision for a different device, API revision, memory budget or concurrently active reader. An actual implementation would require linked dependency evidence, clock and ECC validation, ownership transitions, fault handling and measured coverage. A passing [table](fixtures/clear.json) cannot supply those facts.
