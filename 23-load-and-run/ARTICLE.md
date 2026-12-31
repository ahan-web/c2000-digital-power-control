# What Actually Ran From RAM?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![A flash entry and a twelve-slot copy to RAM, with a program counter sample at slot 126](cover.png)

*I could find a RAM linker file, a flash build and startup code that copied instructions. All three belonged in the same discussion. Only one of them told me what the linker had been asked to build.*

## A memory of an update

I worked on a bootloader that received firmware over Ethernet from a PC. When I tried to describe where that software ran, the phrase “load and run from RAM” came back to me. I was much less confident about what I had loaded. Was it the program doing the update? Was it part of the application that would start on the next reset? Even the word “run” was doing a lot of work.

Consider a current-loop controller. The first branch after boot can be in flash. A few moments later the processor can spend most of its time fetching control instructions from RAM. Someone looking at the startup code and someone sampling the control loop can give different answers to the same question. They may both have the right build open.

Part 23 of *Digital Power Control on the TMS320F28377D* returns to the startup sequence in Part 04 and the build choices in Part 19. I want a description specific enough that another engineer could tell me exactly which piece of evidence would change it.

## Start with the file that won

The tempting place to start is a search for RAM in the project tree. It turns up linker command files, memory names, compiler annotations and routines that touch RAM. A search has no idea which inputs the final link consumed. Even a configuration called Debug can produce a flash image.

I start with one CPU and one build. I check which linker command file the build selected and which alternatives it excluded. Then I look for the corresponding output map. The command file describes what the linker may do. The map lets me see where a particular collection of input sections ended up. If the two artifacts could come from different builds, there is already a gap before I look at the first address.

For both CPU application builds I reviewed, the selected configuration used flash placement. RAM alternatives existed. The selected maps also assigned general code a run location in RAM. In other words, choosing a flash link and expecting instructions to execute from RAM were perfectly compatible choices.

There is an important limit to that observation. I can describe those application artifacts. I cannot tie them to a particular installation or use them to locate the update program.

## What changes between load and run

Imagine a routine containing a reference to another routine. The linker must arrange for the reference to reach the destination where that second routine will execute. The instructions for both can initially sit somewhere else. This is why I put a finger on each address when reading a map.

TI's [program loading discussion, SPRU513L §3.1.1](https://downloads.ti.com/docs/esd/SPRU513L/Content/SPRU513L_HTML/program-loading-and-running.html#SLAU1317366) describes the two locations. The [linker rules in §8.5.6.1](https://downloads.ti.com/docs/esd/SPRU513L/Content/SPRU513L_HTML/linker-description.html#STDZ075237) explain their allocation. A section with separate LOAD and RUN addresses takes space in both regions. The assignment alone moves no instructions. Someone must populate the load image and someone must arrange the transfer before the first use of the run image.

One way to do the latter is startup code with linker-defined bounds. Another is to arrange for a copy table to be processed during initialization. Finding a table raises a useful follow-up question. Which startup path processes it, and can anything branch to the destination earlier? The [C28x Optimization Guide, §4.1.2 and Listings 4.2–4.3](https://software-dl.ti.com/C2000/docs/optimization_guide/phase3/memory.html#executing-from-ram) is a compact example of how a RAM function gets a place to live and a way to get there. I borrow the reading method. Its timing example is for a different device.

A debugger can also put code directly in RAM. In that case I would expect a different explanation for how the contents got there. A successful debug session tells me little about what repopulates that memory after power is removed.

## Follow the first branch before following the loop

An entry symbol near the top of a map is easy to mistake for a record of the first instruction after reset. The boot ROM has its own choices to make. The selected boot path determines where it hands off. Code at that destination can run before the C runtime entry that attracts the eye in the map.

In the application artifacts, I could follow a flash-resident startup path through a copy routine and on toward runtime initialization. The copy work covered general instructions and related sections, including constants and branch tables. A separate path handled functions specifically assigned to RAM. On the control side, the CLA, a separate accelerator, had its own program placement and initialization. A sample from a C28x CPU would still tell me nothing about whether the CLA had started a task.

That gives me a stronger statement than “there was a RAM function.” The builds provided for general code to run from RAM, and the startup source contained a path to put it there. I have no execution trace from the device to show that a particular copy finished or a particular branch was taken.

## Two builds can explain the same number

The [host exercise](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/23-load-and-run) deliberately gives two maps a plausible explanation for the same program counter, or PC. Every number below is an invented slot in one flat address space. No device addresses or captured samples are involved.

In the [sample input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/23-load-and-run/fixtures/sample.json), the selected build is `mixed`. Its entry occupies eight slots beginning at 800 in flash. Its loop occupies twelve slots beginning at 840 for loading and 120 for execution. The inactive `debug` map places the loop directly at 120. If I erase the build name and show you only PC 126, which map would you pick?

The first event puts the PC at 802. That fits the flash entry. The second records a completed copy of twelve slots from 840 to 120. The third puts the PC at 126. Subtracting 120 gives an offset of six, inside the run range. The [checker](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/23-load-and-run/src/placement.py) reports `PASS selected=mixed loop@ram pc=126`. It looked up the selected map, checked the copy against that map and matched the requested sample. It never searched for a more convenient build.

Change the claim to `debug` while keeping the evidence. The result is `FAIL selected=mixed claimed=debug`. There is no arithmetic error in placing 126 inside that other loop. The mistake is identifying the build by the answer I hoped to find.

The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/23-load-and-run/tests/test_placement.py) try two other numbers. Slot 132 is the first slot beyond the run interval. Slot 846 has the right offset in the load image. Neither matches a run range. Another test puts the sample ahead of the copy. The final contents might look fine if I examined them later, but that later observation cannot explain the earlier fetch.

## What I would spend RAM on

If the only constraint were scarce RAM, direct execution from flash would be attractive. Copying selected routines instead lets me put the most demanding paths in RAM and leave infrequent work elsewhere. The price shows up in review. A helper added to a frequently called function can cross the boundary. So can a constant lookup that never appears in a list of calls.

Moving general code costs more RAM and makes startup responsible for more copying. It can make some paths easier to account for, although it still leaves questions about early startup, vectors and data. Even a perfect sample inside the loop says nothing about a helper that happened to be idle. The exercise rejects a claim about the whole image for exactly that reason.

A temporary programming kernel makes a different bargain. It can occupy RAM during an update and give it back before the application needs it. TI's [bootloading guide, SPRUJH3 §§3 and 4](https://www.ti.com/lit/pdf/sprujh3) describes a loader handing off to such a kernel. That is a useful design to compare with the application path. I cannot identify it as the implementation behind my recollection of the Ethernet update.

The wording I would keep in a review is quite short. Both application builds had a path to copy general code from flash for execution in RAM. The updater's execution location remains open. To narrow that last sentence I would need the updater's own build, its load and entry sequence, and evidence from the interval when flash was busy. Part 24 takes up the problem that survives even after the first instruction has been located. Where does the next read go?

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/23-load-and-run/src/placement.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/23-load-and-run/tests/test_placement.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/23-load-and-run/src/placement.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/23-load-and-run/README.md)
