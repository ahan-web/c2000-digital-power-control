# Why Didn’t the Same Project Build on F28388D?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Separate inventories for two C28x images](cover.png)

*A library name in an IDE can stay exactly the same while the code that enters the image changes. I want to know which members actually entered each build.*

## The line I wanted to see

When I worked on moving a TMS320F28377D project to the F28388D, an ABI difference got in the way of a straightforward rebuild. Both devices had C28x processors. It seemed reasonable to expect that much of the control code could come along. How far could that expectation carry me once the build reached a routine supplied in binary form?

I would like to put the first failing build command next to the last working one. I no longer have the migration tree or the diagnostic log to do that. I can't identify the offending file, tell whether the failure first appeared at compile or link time, or give a verified sequence of changes that finished the port. The earlier build does leave enough evidence to ask a more useful question. What would I have to bring across to reproduce one complete image?

Part 04 followed startup separately for the two CPUs. I keep that separation here. A control routine can call a helper by name only if its own image provides a definition the linker can use. Finding that name in the other CPU’s map can be a reassuring distraction.

## Read the old build in both directions

Start at the source end. The saved project settings say COFF. Generated commands for the C28x builds agree. Now start at the other end, in the maps, and walk back from the selected runtime members, symbol spellings and section names. Those clues also point to COFF for both processors in the earlier revisions I could check. That agreement is stronger evidence than a project parser setting or a filename extension. It still leaves open which revision ran on a board.

One apparent discrepancy rewards a closer look. A project can ask for `libc.a`, yet a map can name a particular run-time-support library. TI uses the former as an index. With the appropriate compiler options, that entry in the search order can lead to a different runtime variant. I want the selected member beside the command that selected it. Copying just the index name into a migration checklist discards the very distinction I need.

There is a similar trap with an application library. Suppose a small build calls only its arithmetic helper. Adding a diagnostic path might pull in a formatter for the first time. The archive name hasn't changed. The set of objects participating in the link has. A successful minimal build tells me something about the helper and almost nothing about the formatter.

## Where the part number matters

The instruction set tells me a great deal about the arithmetic the controller can execute. An application binary interface also has to tell separately built pieces how to represent data and agree on calls and external names. TI's C28x EABI uses ELF. A legacy COFF object and an EABI object cannot participate in the same C28x link. Even a scalar call that looks identical on paper leaves that restriction in place.

In [TI SPRACQ1 §4.5](https://www.ti.com/lit/pdf/spracq1), TI describes the EABI direction for the software it supplies for F2838x. The Flash API comparison in Table 20 makes the dependency concrete. The report dates from 2020. I would read the release information for the actual library in hand before using that table to classify it. I would also check the processor it targets. A C28x library and one built for the Connectivity Manager do not become interchangeable simply because both mention EABI.

This is a software support constraint. The CPU fetches instructions from memory. It doesn't open the developer's archive and reject a COFF label. That distinction changes what I ask the supplier of a binary-only dependency. I need a compatible build for the correct core and device family, or source from which to produce one. Changing the extension gives me neither.

## One underscore deserves to survive

The next comparison is between the producer and consumer of a single symbol. In the usual external C case, the COFF compiler supplies a leading underscore. EABI drops that automatic prefix. Assembly that refers to the old spelling can still be perfectly valid assembly and ask the linker for the wrong name.

I use the examples in [TI C28x COFF to EABI](https://software-dl.ti.com/ccs/esd/documents/C2000_c28x_migration_from_coff_to_eabi.html) to review both ends of the reference. If the C function is called `serve`, an assembly reference to `_serve` deserves attention. A deliberately named assembly label such as `_boot` in the exercise has a different history. Its definition and reference already agree. A global search and replace loses the distinction between an author’s spelling and the compiler’s decoration.

I then look at the linker command file. An old placement rule for `.ebss` won't by itself cover the EABI `.bss` output. The same issue arises with `.econst` and `.const`. Conversely, a familiar `.text` tells me little about the other sections. I check the chosen entry symbol, where its code landed and what initialization data that path expects. A linker can supply a default placement in some circumstances. For this review I want an explicit destination even when the tool would have produced an output.

## Three defects that a clean compile could leave behind

For the lab I wrote a small inventory checker in Python. The CSV combines selected build inputs with a simplified map. Each row supplies one definition, its references and a section destination. The labels stand for invented units. No object reader or TI linker runs here.

Run `python3 -B src/audit.py fixtures/clean.csv`. The result is `PASS CPU1 CPU2 EABI inventories`. Each image has its own `start` and `_boot`. They can repeat across the two images because the checker collects definitions separately. Change the first row to require `serve` and the check fails on CPU1, even though CPU2 has exactly that definition.

With `fixtures/mixed.csv` the checker reports three independent findings and exits with status 1.

```text
CPU1 math:offset abi=COFF
CPU2 runtime:init unresolved=_serve
CPU2 buffer unplaced=.bss
```

The first row of output names a selected library member. The second points to a reference whose spelling no definition in that image satisfies. The third says that the inventory has no destination for a section. It says nothing about whether a particular linker would stop, warn or choose a region. These are lab findings. None is a recovered diagnostic from the migration.

Try changing only the reference from `_serve` to `serve`. That fixes one relationship. The other two findings stay visible. Replace the incompatible member in the inventory and the placement question remains. This is why I prefer to keep all three results in the report even if a real link might stop at the first error.

## How much to rebuild at once

If every dependency is available as source under a reproducible build, rebuilding the entire set into clean output directories is appealing. It reduces the opportunity to select a stale object. It also changes a great deal at once. A missing prebuilt variant can stop the effort before there is a small, inspectable baseline for the new toolchain.

For this exercise I chose an incremental review. For a real build I would start with each image’s entry and runtime, including the minimum definitions needed to satisfy their references. I would then add related dependencies together. Keep the map at each step and compare the newly selected members. The price is more builds, and early success can be misleading when a feature that pulls in another member is still disabled. The last comparison has to use the intended feature set.

I would keep three questions open even after the final inventory passed. Does a message still put the next field where its reader expects it? Which processor now owns the peripheral that delivers it? Does the startup path actually put the linked code at its run address? Parts 20, 21 and 23 take those questions in turn. None can be settled by the line that says the linker finished.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/19-coff-to-eabi) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/19-coff-to-eabi/ADR.md) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/19-coff-to-eabi/src/audit.py) · [Fault input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/19-coff-to-eabi/fixtures/mixed.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/19-coff-to-eabi/tests/test_audit.py)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/19-coff-to-eabi/src/inventory.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/19-coff-to-eabi/tests/test_inventory.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/19-coff-to-eabi/src/audit.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/19-coff-to-eabi/README.md)
