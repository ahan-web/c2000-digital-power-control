# Which Processor Owns the Peripheral After Migration?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Polling and interrupt readiness for a CM service](cover.png)

*A polling read succeeds. The first network interrupt goes nowhere. I can make both observations true in the same startup sequence without changing the peripheral between them.*

## I would draw two columns before adding a third processor

The earlier F28377D application divided work between two C28x CPUs. There are traces of that division in the way it assigns resources, handles shared memory and separates communication from control. When considering a move to the F28388D, I would first put two columns beside each resource. Who makes it available? Who actually uses it?

The distinction matters before we even get to the new processor. A line of setup code on CPU1 might allow another core to do its work. Counting that line as evidence that CPU1 also handles incoming data would put the service routine in the wrong column. Conversely, finding a handler on CPU2 doesn't tell me who selected the pins or whether that handler can reach the buffer it was given.

The migration obstacle I remember involved the ABI. I have no record establishing that the port used the Connectivity Manager, moved Ethernet onto the chip or reached a working configuration. This article follows a design question that comes after the build in Part 19. It uses a fictional startup trace to see how much a claim of ownership can hide.

## Three processors and a hardware constraint

The F28388D has two C28x CPUs and a Connectivity Manager, or CM, based on an Arm Cortex-M4. The CM is a separate processor subsystem. Renaming the old CPU2 project would leave a great deal unexplained, starting with which instruction set its compiler emits.

The list in [TI SPRACQ1 §3.1.10](https://www.ti.com/lit/pdf/spracq1) places integrated Ethernet among the peripherals accessible only by the CM. The nearby discussion of EtherCAT describes another peripheral with different sharing rules. The similarity of their names is a poor guide to access rights. Even a correct statement about the Ethernet peripheral leaves the board-level pin selection, clock setup and memory path to be established.

I also check the headings over a comparison table. Table 1 in that report compares F28379D with F28388D. I can't lift one of those columns into a pin compatibility claim for a particular F28377D board. A package choice, a pin function and a clock dependency need their own evidence.

If the path uses an external communications device, the ownership question starts at the interface to that device. The earlier application provides an example of such a path. It gives me no grounds to say the migrated design selected the integrated controller. Both choices deserve a place in the review until the target design resolves them.

## A useful ownership table needs verbs

Part 04 asked which core could start. I would extend its startup sketch by following one resource from reset to its first event. For each step I want an actor and an observable result. A request to start a peer and a report that the peer can accept work belong on different lines.

For example, selecting a pin function says where an external signal can go. Providing a clock answers a different question. Granting a memory region to a core still leaves the address, the usable span and the point at which the producer must stop changing it. Installing a handler gives an interrupt somewhere to go, provided the route and enable state also agree. Recording all of this as a single tick beside “configured” makes it hard to explain the first lost event.

The distinction extends to the command itself. Suppose a network service can put a requested current into a shared slot. The control side may have to check a mode transition before adopting it. I would let the network service report reception and leave acceptance of the new reference to the controller. Otherwise an acknowledgment can quietly acquire authority over a control decision that hasn't happened yet.

Here is the smaller table I used in the lab. The resources and assignments are invented for the exercise. The table makes no promise about the registers of a specific device.

| Resource | Pins and clock | Service core | Evidence before first interrupt |
| --- | --- | --- | --- |
| `sample` | CPU1 | CPU2 | online, buffer, initialization, vector |
| `net` | CPU1 | CM | online, buffer, initialization, vector |

Here `boot` means the service core reported that it is online. It says nothing about which processor issued a boot command. The buffer event asserts that the service core can use its storage. The model trusts both reports. It has no register-level way to verify either of them.

## Move the first network interrupt by one row

In `fixtures/ready.csv` the last four events for `net` are initialization, a polling access, installation of the vector and delivery of the interrupt. The poll requires initialization. The interrupt also needs the vector. Under those explicit rules a poll can succeed while the interrupt path is still incomplete.

Run `python3 -B src/ownership.py fixtures/ready.csv`. It prints `PASS sample=CPU2 net=CM`. Now move the final interrupt just above the vector row. All the events are still present. The interrupt arrives too early, and the file ends without a successful delivery. A review that checked only for the presence of each setup call would have accepted both files.

That ordering is useful as a test because it exposes a gap. I would not infer that it is appropriate to leave a live interrupt source unhandled while polling hardware. The exercise has no interrupt masks, pending flags or electrical inputs. A target review would need to establish what prevents delivery until the route is ready and what happens to events already pending.

The supplied `fixtures/race.csv` goes a step further. It includes a second attempt at initialization, an early access and an interrupt before the vector. It also includes later successful service. The program exits with 1.

```text
7 sample CPU1 duplicate init
13 net CM before init
17 net CM empty vector
```

At step 7 CPU2 has already initialized the resource. CPU1 attempts the same operation. The checker reports the duplicate first. A separate test assigns the wrong core to a pin operation to exercise the authority check on its own. At step 13 CM is online, but the buffer and initialization are still missing. At step 17 polling has already worked. That makes the absent handler particularly easy to overlook.

I keep those failures even after the final interrupt succeeds. A snapshot taken at the end of the trace would make the two startups look alike. It cannot tell me whether the first command was consumed, lost or processed twice.

## The extra cost hidden in a clean separation

Keeping communication on a C28x core may reduce the number of interfaces that change if the external path is still available. It also leaves the scheduling demands of communication with that core. Moving the network service to the CM makes it possible to schedule it separately. Whether that buys the controller any time depends on the remaining shared resources and the work added at the boundary.

Part 20 gives a concrete reason to budget for that boundary. On the C28x, a C byte occupies 16 bits, as documented in [TI SPRU514W §6.3](https://www.ti.com/lit/ug/spru514w/spru514w.pdf). A count taken from a C28x object cannot travel as an unexplained integer into a reader expecting octets. Even if both builds accept a structure declaration, I would compare field widths, offsets and address interpretation on each side. Then I would return to Part 14 and ask who can reuse the slot after a notification.

A second cost appears when a peer restarts. An old ready flag can survive longer than the software state it once described. The lab assumes a single startup. If independent restarts matter, I would want to associate each readiness report and buffer handoff with the current startup instance. That change needs evidence about reset domains and retained memory before it can become a credible design.

The next time a reviewer asks who owns the peripheral, I would bring the trace as well as the table. The table records the intended assignment. The trace shows whether the owner could actually do its job when the first event arrived.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/21-peripheral-ownership) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/21-peripheral-ownership/ADR.md) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/21-peripheral-ownership/src/ownership.py) · [Fault input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/21-peripheral-ownership/fixtures/race.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/21-peripheral-ownership/tests/test_ownership.py)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/21-peripheral-ownership/src/ownership.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/21-peripheral-ownership/tests/test_ownership.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/21-peripheral-ownership/src/ownership.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/21-peripheral-ownership/README.md)
