# Digital Power Control on the TMS320F28377D

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Three routes through a controller, command path and stop logic](cover.png)

*A host sends a new current request and receives an acknowledgment. The next control calculation still uses the old one. Where would you put the first timestamp?*

I would put one at the point where the controller reads its reference. Then I would work in both directions. Upstream, which request was supposed to supply that value? Downstream, which PWM cycle could have used the calculation? Starting with a screen capture of the current makes both questions harder. The number on the screen may already have passed through a filter, a reporting interval and another processor.

This is the organizing question behind a series of 34 articles for firmware developers who can follow a C call and an interrupt but may be new to power electronics. The first 18 follow one control system. The remaining 16 revisit the assumptions underneath it, from binary interfaces to the analog input and the limits of fault evidence. This introduction is the map.

## Start with an uncomfortable observation

The central case in [Part 15](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference) is a reference that survives a transition. Historical engineering notes describe comparing values at several points and repeating transitions while investigating a lingering intermediate value. Static review also shows a conditional rewrite when targets differ. I cannot connect those observations into a verified sequence of software changes or say that a field failure was resolved.

That gap makes a good question for a synthetic exercise. Imagine three records carrying the same command identity. The host has a reply. The other processor has acknowledged receipt. At the next eligible tick the control calculation still uses an earlier reference. All three records can be accurate. The useful question is how far the new request traveled before its identity disappeared.

If your first instinct is to inspect the network, start with 13 and 14. If you suspect the controller was supposed to keep the old value during a ramp, read 09 and 10 first. Then come back to 15. The distinction between a requested target and a reference adopted for this calculation is the point where the two readings meet.

## Draw the power stage with a pencil

I remember a battery application with two buck outputs serving opposite terminals and a supply from an upstream inverter stage. Static evidence supports paired PWM modules per logical channel, one duty held at a baseline and a bounded change applied to the other. It also shows signed charge and discharge requests and a separate path for sharing work across channels. Those facts do not establish the terminal wiring, isolation or a path for returning energy to the grid.

For the exercises, assume a shared bus and reference, two ideal average sources and a reversible series path with inductance L, resistance R and battery EMF E. Current into the positive battery terminal is positive. With A on that side and B on the negative side, the model gives `vΔ ≈ (dA − dB) × Vbus` and `L × di/dt = vΔ − E − R × i`.

In [Part 03](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output), a positive 4 V difference goes with either +0.5 A or −0.5 A in two invented equilibria. You can change direction without reversing that difference. You also need to distinguish the direction of current now from its slope. That distinction will matter again when a stop request arrives.

## Follow one sample

The diagrams below condense roles identified in static review. Arrows express dependencies and requests. There is no synchronized execution capture behind the spacing. A saved link map and a source file with a later timestamp cannot establish exactly what ran together.

```text
CPU1 timer
  ├─ request next channel → external conversion
  │     → alternating CLA tasks via completion interrupts
  │     → store voltage and current by channel
  └─ read current channel from storage + prior bus result
        → scale → filter → current check
        → select reference if allowed → compute
        → write both compares → eligible zero load
        → output action and dead band
```

Read the second branch while the first is still in progress. A timer can request another channel and consume previously stored results for the current one. The Control Law Accelerator (CLA) handles separate acquisition work. Completion of one task can lead to a request for the other. Even two plausible values in adjacent memory locations may have different ages.

The bus measurement adds another history. A previously available internal ADC result can feed a calculation while the next conversion is requested. A feedback value then depends on calibration and the selected filter. Before blaming a compensator for a lagging response, I want the channel, sample age and filter selection at the instant it ran.

## Follow a command out and a report back

```text
host request → CPU2 validation → reply to host
  └─ if accepted → stage data or event → CPU2 operating state
        └─ command via message RAM and flag → CPU1 reception
              ├─ IPC acknowledgment
              └─ procedure → readiness and mode back to CPU2
                    └─ reference → control tick → periodic feedback
                          → CPU2 accumulation → transmission → host display
```

A stage definition can arrive before the event that selects it. A readiness notification can also change what CPU2 sends next. On CPU1 the procedure can introduce waits or a ramp before a reference becomes eligible. The diagram deliberately gives the host reply and the interprocessor communication (IPC) acknowledgment separate endpoints.

On the return path the report can select only some control visits. CPU2 can accumulate data before transmission. A host display is a useful place to notice a problem but a difficult place to assign it to one specific sample. The firmware tells me what it prepares for transmission. I lack the host implementation needed to reconstruct every display choice.

## Follow a stop all the way to the unknowns

```text
filtered current → conditions → fault mark → stop request
    → report error and context to CPU2
CPU2 supervision or incoming error → fault state
    → fault command → CPU1 procedure
    → zero request / wait / release → gate state?  current?

normal stage end → reason → next stage or finish
independent trip → routing?  output?  residual path?
```

A software check can depend on mode, enable state and exceptions. A fault report can travel between processors while other actions are pending. A normal end of stage has a different reason and may permit a transition that a fault should block. I would record the first failed condition separately from the eventual state shown to the host.

A zero reference says what the controller was asked to do. An independent hardware trip would require its own evidence from routing, configuration and the electrical path. Even knowing the PWM state would leave a question about current through other paths. That is why the last two articles examine both polarities and the evidence left by damaged parts. They offer no destructive reproduction and assign no unverified cause.

## Choose a route through the series

For a first pass, work from 01 through 12 and then reconstruct the command and response in 13–18. MCU readers can preview 06 and return to 04 for startup. Systems readers can start with 16 and trace a reported number backward. For migration and maintenance, take 19–25 in order and keep the two image identities separate.

The other route I recommend starts at 26. I worked on both the sensing circuits and the DSP inputs. In 26–29 I follow the decisions between a voltage at the shunt and a number used by a loop. Read those alongside 06–10 and 20. The examples use invented components and values. The 18-bit exercise teaches decoding without claiming that a particular build selected that format. For timing and protection in 30–34, revisit 03 and 17 first.

Each topic links to its lab folder. Open the English or Korean article from the lab README, then compare your prediction with the supplied example.

| Part | Topic | Check |
| --- | --- | --- |
| 01 | [What a buck controls](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics) | Derive the equilibrium |
| 02 | [Sample to PWM](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm) | Check two timing margins |
| 03 | [Differential output](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output) | Set the current sign |
| 04 | [Dual-core startup](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/04-dual-core-startup) | Locate the executable loop |
| 05 | [Control ticks](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/05-control-ticks) | Count visits per channel |
| 06 | [CLA sample pair](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/06-cla-sample-pair) | Compare ages |
| 07 | [Measurement calibration](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/07-measurement-calibration) | Recover units |
| 08 | [Filter delay](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/08-filter-delay) | Trace a step across a transition |
| 09 | [Current loop](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/09-current-loop) | Locate the proportional term |
| 10 | [CC to CV](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/10-cc-cv-transition) | Find the reference owner |
| 11 | [PWM update](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/11-pwm-update) | Identify the accepting cycle |
| 12 | [Channel sharing](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/12-channel-sharing) | Distinguish totals from individual loops |
| 13 | [Host command](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/13-host-command) | Interpret a reply |
| 14 | [IPC ownership](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership) | Decide when a buffer is free |
| 15 | [The surviving reference](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference) | Find the first divergence |
| 16 | [Telemetry](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/16-telemetry) | Trace the displayed value |
| 17 | [Fault response](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/17-fault-response) | Separate detection and stop |
| 18 | [Cycle reconstruction](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/18-cycle-reconstruction) | Join evidence across paths |
| 19 | [COFF to EABI](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/19-coff-to-eabi) | Identify binary assumptions |
| 20 | [C28x octets](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/20-c28x-octets) | Count transferred units |
| 21 | [Peripheral ownership](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/21-peripheral-ownership) | Reassign processor roles |
| 22 | [Ethernet update](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/22-ethernet-update) | Distinguish receipt and acceptance |
| 23 | [Load and run](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/23-load-and-run) | Check execution placement |
| 24 | [Flash execution](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/24-flash-execution) | Trace live dependencies |
| 25 | [Dual-core recovery](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/25-dual-core-recovery) | Check image pairing |
| 26 | [Shunt current](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/26-shunt-current) | Follow gain and polarity |
| 27 | [Voltage sensing](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/27-voltage-sensing) | Identify the sense points |
| 28 | [SAR decoding](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/28-sar-decoding) | Reassemble an 18-bit example |
| 29 | [Settling error](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/29-settling-error) | Build an error budget |
| 30 | [Math accelerators](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/30-math-accelerators) | Compare with a deadline |
| 31 | [Hardware trip](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip) | Follow the possible route |
| 32 | [Real-time debugging](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug) | Bound an observation |
| 33 | [Back-to-back MOSFETs](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/33-back-to-back-mosfets) | Check both polarities |
| 34 | [Failure analysis](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis) | Separate evidence and cause |

## Keep the evidence with the claim

The [TI device page](https://www.ti.com/product/TMS320F28377D) identifies available resources. The [F2837xD technical reference manual](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf) describes how a path can be configured. The [TI buck design guide](https://www.ti.com/lit/ug/tidu986a/tidu986a.pdf) provides a single-output comparison on another family. None identifies the deployed build of the application discussed here.

Start the host exercises with the normal input, then change one assumption and read the reason for rejection. All numbers in the exercises are synthetic. No board, power source or firmware tool is required. The most useful result to keep is often a pair of rows that look identical at one observation point and differ at the next.

[Reading guide](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/00-overview) · [Decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/00-overview/ADR.md)

## Source Code & Tests

- [C11 Source & Test Index](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/README.md#c11-on-the-host--pc%EC%97%90%EC%84%9C-c11-%EC%8B%A4%ED%96%89)
- [Check All 34 C11 Labs](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/check-c.sh)
- [Python Lab Guide](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/README.md#python-reference--python-%EA%B8%B0%EC%A4%80-%EA%B3%84%EC%82%B0)
- [All Labs](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/README.md#all-articles--%EC%A0%84%EC%B2%B4-%EB%AA%A9%EC%B0%A8)
