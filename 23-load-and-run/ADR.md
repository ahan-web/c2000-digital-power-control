# ADR 23 · Attach execution evidence to a specific image and sample

**Status** · Adopted for the host exercise.

## Context

The application builds I reviewed placed general code in flash for loading and RAM for execution. Startup code provided a copy path. That is static evidence for both CPU images. No corresponding updater map or execution trace establishes what the update kernel did. The decision here concerns how to report evidence. It does not reconstruct the original design rationale.

## Decision

Fix the build before interpreting samples. Bind a sample to exactly one run interval. Require a prior matching copy for a relocated interval. Reject claims about an entire image from sparse samples. The synthetic map represents only executable sections for one CPU. The loader is assumed to populate each load range.

## Alternatives and cost

Direct flash execution saves run RAM and copy time. It leaves flash reads in the path and needs a separate review during programming. Moving selected functions saves space compared with moving general code, at the cost of following every relevant call and data reference across the boundary. Moving general code simplifies some placement questions but reserves more RAM and adds startup work. A temporary RAM kernel has its own lifetime and must be evaluated independently.

A build-wide RAM label would be easier to index. It loses the distinction between the startup branch and its destination. The stricter rule also rejects potentially valid executions when copy evidence is missing.

## Revisit

Support overlays, partial transfers or multiple processors only with an image identity, address space and time interval for each mapping. Reconsider whole-image claims when executable coverage, vectors, constants, copy integrity and trace gaps can be accounted for.

[TI linker guide, §8.5.6.1](https://downloads.ti.com/docs/esd/SPRU513L/Content/SPRU513L_HTML/linker-description.html#STDZ075237) · [Exercise](README.md)
