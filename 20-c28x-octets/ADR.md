# ADR 20 · Specify wire fields in octets

Accepted for the [host exercise](README.md).

## Scope
The earlier application contains explicit float conversions and word-oriented IPC. No evidence establishes an actual corrupted message during migration.

## Decision
Freeze a synthetic external record with big-endian binary32 and a 16-bit tag. Compare both the direct encoding and the word-splitting path against an independent byte string. Exercise a separate packed double record to expose a stale offset without silently widening the external float.

## Alternatives
Copying a native struct within a single verified layout is simpler and may avoid conversion work. It makes padding, type changes and the receiver’s address units part of the interface. Encoding at a boundary adds shifts, temporary storage and vectors for each field. This lab deliberately pays that cost for portability and visible failure locations.

## Revisit
If a shared-memory path has matching byte order, floating-point representation and build-time layout checks on both ends and measured conversion costs matter, consider an internal native copy. Keep a versioned external encoding and test both offsets and values. Revisit precision and exceptional values before expanding the allowed numeric domain.

[TI SPRU514W §6.3](https://www.ti.com/lit/ug/spru514w/spru514w.pdf) · [TI C28x COFF to EABI](https://software-dl.ti.com/ccs/esd/documents/C2000_c28x_migration_from_coff_to_eabi.html)
