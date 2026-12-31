# When Has an Ethernet Update Really Arrived?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Eight octets received with two positions still missing](cover.png)

*The receiver counted eight octets. The image was supposed to contain eight. Two positions were still empty.*

## The first question I would ask of a progress bar

I developed an update bootloader that received firmware from a PC over an existing Ethernet connection. What I remember clearly is the job of getting the firmware from the PC to the device. I cannot recover the image format, the receiving core, the storage arrangement or even which interface device the bootloader used from the material available today.

That leaves a question I can investigate without reconstructing the product. What would the last mark on a reception progress bar have to mean? A sender can finish handing off data while the receiver is still deciding which positions it has seen. The receiver can have every position filled and still be looking at an image intended for the other CPU.

Part 13 stopped at the meaning of a command acknowledgment. I want to move the observation point just far enough to make a claim about one complete candidate. Part 20 supplies the unit for that claim. Every length and offset in this exercise counts octets, from position zero of a synthetic image.

## Where the available code stops helping

The application I could examine has an external Ethernet path, an interface to that device and logic for handling commands. That tells me something about how ordinary application traffic could reach a command handler. A version response or a change of operating state can travel through such a path without a single octet of new executable code passing through it.

It would be convenient to continue tracing that handler until it became an updater. I have no evidence for that connection. I also can't infer an on-chip Ethernet controller from the word Ethernet, or move the work onto a Connectivity Manager on the strength of the migration discussed in Part 21. I remember using Ethernet for the transfer. The application supplies context. The details of the handoff remain open.

Two TI documents help separate the responsibilities. In [TI SPRUJH3 §3](https://www.ti.com/lit/pdf/sprujh3) the discussion of bootloaders and flash kernels gives an example in which a host can deliver a kernel before that kernel takes over further work. The object that has just arrived can itself be a means of receiving something else. It matters which object the progress bar describes.

The serial examples in [TI SPRABV4I §5](https://www.ti.com/lit/an/sprabv4i/sprabv4i.pdf) give another comparison. I can ask which processor participates, what the host sends next and where programming or verification enters the sequence. Those examples use SCI. They cannot tell me what an Ethernet receiver on the earlier system accepted. I use them to decide where to stop the experiment.

## An image small enough to draw on paper

I chose eight arbitrary octets and a destination called CPU2. The entire reference fits in a single row of `fixtures/reference.csv`. There is no executable header, address or entry point. The name of the destination is a label for comparison. Nothing is sent to a processor.

```text
offset      0   1   2   3   4   5   6   7
expected   10  21  32  43  54  65  76  87
```

The numbers on the lower line are hexadecimal (base 16). Each row of a second file gives a target, a starting offset and some payload. The rows represent fragments after an imagined application has already separated them. They are neither Ethernet frames nor a capture of a live connection. I can reorder the rows to test the assembler without making a claim about ordering in any network stack.

Start with `fixtures/gap.csv`. The first row fills positions 4 through 7. The next fills 0 and 1. The final row repeats 0 and 1 with exactly the same contents. A simple sum reaches eight. If a progress bar used that sum divided by the expected length, it would show completion.

Run `python3 -B src/receive.py fixtures/reference.csv fixtures/gap.csv`. The program returns exit 1 and prints `REJECT gap at=2 unique=6 received=8`. Position 2 is the first missing one. Position 3 is also absent. The last two octets did arrive, in the sense that the receiver had to inspect them. They bought no new coverage.

That distinction affects diagnostics. If I throw away every repeat before counting the incoming work, I hide the cost of repeated traffic. If I count every repeat toward completion, I hide missing data. I keep the two counts separate.

## The last row can undo an apparently good result

Now use `fixtures/arrivals.csv`. The upper half arrives first, then the lower half, then a matching pair beginning at position 2. The output is `CANDIDATE target=CPU2 unique=8 received=10 writes=0`. The program exits with 0. All six permutations of these three rows produce the same result in the tests.

I could have emitted a candidate after the second row. Why wait? Replace the arrivals file with `fixtures/conflict.csv`. This time the first row alone contains the entire expected image. The next starts at offset 2 with `32 ff`. The first octet agrees. The second tries to replace `43` at position 3. The result is `REJECT conflict at=3`.

A policy of keeping the first value would quietly ignore a contradiction. Keeping the last value would let arrival order choose the result. For a batch that claims to describe one image, I would rather preserve the fact that the two descriptions disagree. Equal overlaps are harmless for this particular decision. Conflicting ones end the attempt.

The lab uses end of file as the boundary of one transfer. It emits a candidate only after that boundary. A live receiver would need a way to identify the transfer, distinguish a delayed fragment from a new attempt and decide when the sender is finished. An idle interval by itself leaves ambiguity. This exercise has no timer, connection or retry negotiation.

## Coverage is necessary and still too weak

With `fixtures/wrong.csv` every octet matches but the label says CPU1. The receiver rejects the target before admitting the payload. With `fixtures/corrupt.csv` the target and length agree and every position appears exactly once. The last octet is `88` in place of `87`. Only comparison with the reference finds the difference at offset 7.

Each check answers a different question. The target tells me where the batch claims to belong. A range check prevents a fragment from silently extending the permitted interval. The overlap check asks whether two observations can both be true. The final comparison asks whether the assembled contents match what the exercise expected. These checks are inexpensive to reason about because the reference is already known.

That last assumption deserves scrutiny. A receiver that already has a full trusted copy hardly needs a transfer to discover the contents. Here the second copy is a test oracle. It lets us tell a completely filled but incorrect candidate from a correct one without introducing a real update format. The comparison supplies no evidence about who issued an update, whether it is authorized or whether it is current.

## What full staging costs

For this lab I can afford to keep every unique position in a dictionary until the batch closes. That uses considerably more memory than the payload alone, and the reference consumes space too. The benefit is that a late contradiction can still invalidate the whole attempt before any persistent action. With a bounded window I could hold less history, but then I would need a policy for a repeat that refers to a position already released. Interruption and restart would complicate the choice further.

The final field, `writes=0`, is there because the model has no programming path. It describes the scope of the exercise. It doesn't measure device activity. A candidate can pass every test here while its load location, execution address, persistent verification and compatibility with the peer image remain entirely unknown.

I would keep the reception progress bar. I would label it with the number of distinct positions covered and give the candidate decision its own result. The first tells me how much of the image is covered. The second can still say no after the bar is full.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/22-ethernet-update) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/22-ethernet-update/ADR.md) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/22-ethernet-update/src/receive.py) · [Fault input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/22-ethernet-update/fixtures/gap.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/22-ethernet-update/tests/test_receive.py)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/22-ethernet-update/src/receive.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/22-ethernet-update/tests/test_receive.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/22-ethernet-update/src/receive.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/22-ethernet-update/README.md)
