# Where Are the Eighteen Bits?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Two receiver words carrying an 18-bit signed value](cover.png)

*Zero came back as zero. The most negative sample came back exactly right. Then I tried one count above zero and got zero again.*

## A test that gave too much credit

For this exercise I deliberately threw away the last two bits of an 18-bit result. Two of the most reassuring test points survived. Zero has no low bits to lose. The most negative two's complement value is a single one at the top, followed by seventeen zeros. Checking those two points tells me something about the sign boundary and almost nothing about resolution.

That result is from a new Python example. I have no captured frame showing that failure on a TMS320F28377D. What I do have is a reason to be very particular about the distinction between a converter, a receiver word and the number a control algorithm consumes.

I worked on getting voltage and current from an external 18-bit successive approximation register (SAR) ADC into the DSP. When I reviewed two preserved revisions of the application, I found alternative interpretations for external 18-bit and 16-bit data. The build selections I could check chose the external 16-bit interpretation. I cannot connect the 18-bit work I remember to a particular preserved build, converter model, coding convention or operating trace. A claim that either build ran the 18-bit path would go further than the evidence.

This is part 28 of Digital Power Control on the TMS320F28377D. Part 06 asked whether the Control Law Accelerator (CLA) had collected a matching pair. Part 20 examined the width of a C28x byte. Parts 26 and 27 gave physical meaning to the two measurements. I want to stop between collection and conversion to engineering units, where a perfectly fresh sample can already be wrong.

## Count three different things

First establish the width of the conversion code. Then count the bits transferred per operation by the receiver. Finally count the bits in the object used to hold the assembled value. The answers can all be different. Two 16-bit words give me room for 18 bits. They also give me room to put those bits in the wrong places.

There is another 16 in this discussion. [TI's F2837xD data sheet, section 6.10.1](https://www.ti.com/lit/ds/symlink/tms320f28377d.pdf) describes a 16-bit differential mode for the internal ADC. Its existence cannot resolve the external branch selection. Likewise, a 16-bit peripheral transfer alone would be weak evidence for the precision of an external conversion. I would look at the selected data layout and how the consumer extracts the fields.

On the CPU side, [TI's C28x compiler guide SPRU514W, section 6.3](https://www.ti.com/lit/ug/spru514w/spru514w.pdf) gives a C byte 16 bits. An unsigned int is also 16 bits there. A count of two C bytes on that target describes a different amount of storage from two octets on a typical host. One practical consequence is that the left operand of a shift by 16 needs to be widened first when constructing a larger value. For example, `((uint32_t)(first & 3U) << 16)` widens the two selected bits before the shift. Assigning the result to a wider object afterward cannot repair a shift performed at insufficient width.

Python's integers make that particular trap disappear. They also make it easy to forget to reject a third word or an oversized input. The host decoder checks the length and range before it moves any bits.

## Read a real timing diagram before inventing a record

For a public reference I used [TI's ADS8881 data sheet, sections 8.6–8.8 and 10.3.4](https://www.ti.com/lit/ds/symlink/ads8881.pdf). The timing drawings distinguish interface modes. Figure 49 gives the transfer function for an 18-bit two's complement result. I use this device as a reading example only.

I start at the conversion start event. When does acquisition stop? How does the chosen mode indicate that the result can be read? If there is a busy indication, which transition matters? Which clock edges present and capture data, how many bits belong to this conversion, and what else can occupy the interval? Only after answering those questions would I map the received sequence onto words, taking account of receiver alignment and any status information.

A completion interrupt answers a different question. It can tell me that a task finished its work even if I specified the wrong work. The model starts after reception so that I can examine one part of the problem without pretending to have measured any of those events.

## Draw the boundary through the number

I invented a two-word host record. It is deliberately unlike a bare converter result. The first word carries a fixed status marker 0xA in its top four bits, ten zero padding bits and two payload bits at the bottom. The second word carries the remaining sixteen. The marker and padding belong exclusively to the exercise.

| Host field | Meaning |
|---|---|
| First word, bits 15–12 | A in hexadecimal |
| First word, bits 11–2 | Zero padding |
| First word, bits 1–0 | Payload bits 17–16 |
| Second word, bits 15–0 | Payload bits 15–0 |

After the checks the decoder computes `raw = ((first & 3) << 16) | second`. Try the row A001, 0003. The upper contribution is 65536. The lower contribution is 3. The answer is 65539. This single row asks both words to contribute and makes the low bits count.

The sign belongs to bit 17 of the payload. Testing the top bit of the first storage word would inspect the marker. When bit 17 is set I subtract 262144 from the unsigned result. A002, 0000 gives 131072 before the subtraction and −131072 afterward. A003, FFFF becomes −1. At the positive end A001, FFFF gives 131071. These are counts. A subsequent gain and zero adjustment still have to give them a unit and a direction.

Offset binary makes a different promise. It maps raw 131072 to zero by subtracting 131072 from every code. Apply that rule to the two's complement zero and the result is −131072. No bit was lost. The error is entirely in the meaning assigned to a complete set of bits. And as part 26 showed, even an unsigned converter with an analog bias can represent negative current.

## Four adjacent codes make a useful fingerprint

Run `python3 -B src/decode.py clean`. The eight rows agree, including the sequence 0, 1, 2, 3. With `truncate` the program clears the two least significant bits. The sequence becomes 0, 0, 0, 0 and six rows fail. With `shift` it shifts the unsigned payload right once before testing the sign. The sequence becomes 0, 0, 1, 1 and seven rows fail. The negative endpoint now comes back as positive 65536.

The `offset` case misses all eight answers. The `swap` case also produces eight mismatches, each reported as a status error. Counting failures alone would group together a numerical interpretation error and a record rejected before numerical conversion. Keeping the first observable discrepancy makes the two easy to distinguish.

I was wary of giving the marker too much credit, so one unit test uses A000, A001. Exchange those words and the new first word still has a valid marker and padding. The swapped value decodes to 106496. The original was 40961. A plausible header is a useful check with very limited authority.

## What the exhaustive test actually covers

The tests construct all 262144 signed counts using division and remainder and recover them with masks and shifts. I also keep the handwritten vectors. They are short enough to check on paper and can catch a convention accidentally shared by a generator and decoder. Both checks pass for the intended interpretation.

A C bit-field overlay would shorten the extraction. In return I would need evidence about layout under the specific compiler and ABI. I chose explicit operations because I can point to the boundary at each step. The host run offers no evidence about generated target instructions, receiver timing or execution cost.

Once I know the decoder can preserve one count, there is still a question about the analog input. How close was it to the intended voltage when acquisition ended? That question in part 29 can invalidate a sample with every one of its eighteen bits in the right place.

[Lab guide](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/28-sar-decoding) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/28-sar-decoding/src/decode.py) · [Input vectors](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/28-sar-decoding/fixtures/decode.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/28-sar-decoding/tests/test_decode.py) · [Decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/28-sar-decoding/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/28-sar-decoding/src/decode.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/28-sar-decoding/tests/test_decode.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/28-sar-decoding/src/decode.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/28-sar-decoding/README.md)
