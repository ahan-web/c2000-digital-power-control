# How Many Octets Are in a C28x Byte?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Six octets in three words with a tag at octet offset four](cover.png)

*Give me a buffer of three C28x words and ask how long the message is. Before I answer, I need to know which function is going to use that number.*

## The field that made me doubt a good reading

Consider a current reading followed by a small tag. On a PC the current displays as 1.5 A, exactly the value I sent. The tag is missing. I could spend a long time checking how the floating-point bits crossed the interface. I would learn more by asking how many units the last copy was told to move and where the reader started looking for the tag.

That example is invented. My starting point was the ABI migration in Part 19. In the earlier application I could distinguish two ways of moving data. A conversion for the PC side split a floating-point value held in two words into octets, high part first. An interprocessor path used structure sizes and word copies. The same length can mean different things at those two boundaries. I have no record showing a message was corrupted during the port.

Part 13 asked how much of a command the receiver had seen. Part 14 asked when the sender could reuse a shared buffer. Between those questions lies another one. Which positions in that buffer describe the command? A perfectly timed handoff of the wrong interval still leaves the reader with the wrong data.

## A byte has to belong to somebody

An octet has eight bits. A byte in C is the unit in which `sizeof` reports sizes, and `sizeof(char)` is one by definition. On C28x that addressable unit is 16 bits. See the data type table and the note underneath it in [TI SPRU514W §6.3](https://www.ti.com/lit/ug/spru514w/spru514w.pdf). A C28x `unsigned char` can hold more than one octet's worth of values. Naming it after an eight-bit quantity doesn't constrain its range.

A 32-bit `float` therefore occupies two C28x bytes. An interface that asks for eight-bit octets needs four to carry the same bits. The ABI change discussed in Part 19 leaves this arithmetic intact. A change from COFF to EABI does not turn the C28x into an eight-bit-addressed processor.

There is a tempting shortcut here. Multiply every length by two on the way out. That works for a full sequence of densely packed words whose bits all belong to the message. Suppose instead that each word holds one meaningful octet in its low half. Multiplication now counts the unused halves too. An odd final octet in a packed buffer raises much the same question. Storage capacity and the number of meaningful octets can diverge.

I would annotate the value at the call site with the unit the callee consumes. At a word-copy boundary I want the word count. At a wire boundary I want the valid octet count. At a field boundary I want an offset from a named origin. A variable called `length` can pass through all three places without the compiler objecting.

## Six positions that can be checked by eye

The lab defines a deliberately small record. It starts with IEEE binary32 current in amperes. Positive current enters the battery's positive terminal during charging. An unsigned 16-bit tag follows. Both fields travel most significant octet first. These choices describe the exercise alone. The tag is an opaque marker that makes a misplaced field easy to see.

For 1.5 A the sign is clear, the biased exponent is 127 and the fraction starts with a single one followed by zeros. The resulting bits are `3fc00000` in hexadecimal. Give the reading the tag `a17c`. The words below follow the chosen wire order. Native C28x memory layout is a separate question.

```text
word index       0      1      2
word value    3fc0   0000   a17c
octets        3f c0  00 00  a1 7c
```

The tag starts at word index 2 or octet offset 4, both measured from the start of this record. Passing 3 to a routine expecting an octet count would truncate even the current. That particular mistake cannot, by itself, explain a complete fresh current and only a missing tag in the opening example. For that symptom I would also check for a four-octet transfer or a stale field offset. Doing the arithmetic rules out a seductive diagnosis.

The other reference rows use −2.25 A and zero. The negative vector begins with `c0 10`, and the zero vector keeps a nonzero tag. A separate test uses a value whose low word is `0400`. All the first examples have zeros there, so a converter that quietly clears the low word could look convincing until that test.

## A round trip can preserve a mistake

If both ends swap the same two octets in opposite directions, the decoded value can be perfect. I need an observation between the two operations. The fixture contains literal reference octets. The PC path packs the two fields directly. The second path divides the float bit pattern into high and low words, appends the tag and extracts each pair of octets. Both paths must agree with the reference before either round trip counts.

Run `python3 -B src/octets.py fixtures/vectors.csv`. The first two lines are worth reading together.

```text
PASS 3fc00000a17c words=3 octets=6 double_tag_offset=4
PASS c010000035e1 words=3 octets=6 double_tag_offset=8
```

How can an offset of 8 fit inside six octets? It belongs to a second record. The wire record above always has its tag at 4. The last column probes a different decision a developer might make when moving a native interface. I deliberately put the results side by side because the wire length should stay fixed while the second layout changes.

Both paths share Python’s floating-point packing facilities. This gives me two ways to arrange bits and one set of independently specified reference strings. It gives me no independent C28x compiler or hardware measurement. The input values are exactly representable. Rounding of arbitrary decimal currents would need its own acceptance rule.

## What changes when the declaration says double

In the second record a plain `double` comes first, followed immediately by the tag. I exclude padding so we can isolate one effect. As [TI C28x COFF to EABI](https://software-dl.ti.com/ccs/esd/documents/C2000_c28x_migration_from_coff_to_eabi.html) explains, a C28x COFF `double` uses 32 bits and its EABI counterpart uses 64. Moving the tag from octet 4 to octet 8 follows directly. An explicitly declared `float` stays at 32 bits. A typedef for `long double` also has to be read as declared. Neither spelling is evidence of a changed plain `double` field in the older application.

In a native structure I would ask both builds for the size and alignment of each type, the member offsets and the total size including trailing padding. A reported offset still needs its address unit. The packed example cannot predict a compiler’s complete structure layout. I would also review expressions separately. An unsuffixed floating constant normally has type `double`. Changing its precision can affect intermediate arithmetic even if a final store still goes to `float`. No timing conclusion follows from the declaration alone.

Run the same program on `fixtures/bugs.csv`. It exits with 1. The first row reports `sent=3 expected=6 octets`. The second reports `double_tag_offset=4 expected=8 octets`. Correcting the count leaves the misplaced tag untouched. One test even uses a zero tag after a zero scalar. The wrong location contains exactly the expected bits. Requiring the right position catches a defect a value comparison would accept.

## Where I would spend the conversion work

Within a tightly controlled shared-memory interface, a native copy can be economical. I would want compatible layout checks in both builds and a rule for what happens when the revisions diverge. An explicit wire representation costs shifts, temporary space and maintenance of reference vectors. For a boundary that may reach a PC or another processor, I prefer paying that cost once where the units change.

The most useful line in the review is short enough to fit beside a call. Three packed words contain six valid octets, and the tag begins four octets from the start. That sentence gives the next engineer three independent things to challenge. It also explains why a successful copy and a correct current reading can still leave a message unfinished.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/20-c28x-octets) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/20-c28x-octets/ADR.md) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/20-c28x-octets/src/octets.py) · [Fault input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/20-c28x-octets/fixtures/bugs.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/20-c28x-octets/tests/test_octets.py)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/20-c28x-octets/src/octets.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/20-c28x-octets/tests/test_octets.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/20-c28x-octets/src/octets.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/20-c28x-octets/README.md)
