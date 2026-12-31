# ADR 19 · Review the selected inputs of each C28x link

Accepted for the [host exercise](README.md).

## Context
Earlier build settings and map evidence agree on COFF. A migration encountered an ABI obstacle. No diagnostic or final build survives here to identify a culprit.

## Decision
For the exercise, start with an EABI entry and runtime for each image, then review each added dependency in that image. Compare exact external names and require explicit section destinations. A linkable baseline includes the smallest set of dependencies or stubs needed to satisfy those references. The checker examines a supplied snapshot and does not perform the incremental builds. Keep the two inventories separate even when names coincide. Preserve deliberately underscored names.

## Alternatives and consequences
A clean rebuild of all available sources is attractive with reproducible dependencies. It leaves an opaque prebuilt dependency unresolved and makes the first incompatible addition harder to isolate. Reviewing selected members incrementally requires more intermediate links and accurate records. Simplifying the map to one definition per row omits weak symbols and discarded sections. The policy can reject a link that relies on automatic placement.

## Revisit
With real build artifacts, use the recorded tool versions, object metadata, linker diagnostics and final maps. Reassess the inventory model when libraries use multiple entry aliases, conditional extraction or weak definitions. A successful review still leaves startup and data exchange open.

[TI SPRACQ1 §4.5](https://www.ti.com/lit/pdf/spracq1) · [TI C28x COFF to EABI](https://software-dl.ti.com/ccs/esd/documents/C2000_c28x_migration_from_coff_to_eabi.html)
