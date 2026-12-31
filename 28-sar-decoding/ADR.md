# ADR 28 · Decode fields explicitly and test the two low bits independently

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

Accepted for this teaching model.

## Evidence

I handled an external 18-bit SAR input to the DSP. Both application revisions reviewed contain alternative external widths. The reviewed build settings select the 16-bit interpretation. No captured transaction ties the recollection to those builds. The host record here is invented.

## Decision

Validate the two word widths, marker and padding before assembling an unsigned 18-bit integer. Use arithmetic subtraction of the modulus for a set sign bit. Check the result against literal vectors as well as an exhaustive test.

## Alternatives

A C bit-field overlay is concise and can work with a fixed compiler and verified layout. It makes allocation order and word boundaries harder to review across toolchains. Masks require more visible steps and a sufficiently wide unsigned intermediate on a target. Python integers sidestep that target constraint, so a passing host test cannot validate C promotions.

Keeping only the upper 16 bits simplifies storage but collapses adjacent codes. An offset-binary decoder preserves all the bits while moving zero. Neither meets this exercise's exact signed-count contract.

## Revisit

Change the format only with a specified converter mode, an independently annotated record and known receiver alignment. Recheck compiler layout, arithmetic widths and execution cost before adopting a target implementation.
