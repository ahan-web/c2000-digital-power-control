# ADR 21 · Assign startup and service separately

Accepted for the [host exercise](README.md).

## Evidence and choice
Earlier code divided control and communication across two C28x CPUs. It cannot establish a later CM deployment. For the host model only, split pin and clock coordination from servicing. CPU1 coordinates both pins and clocks by assumption in this lab. Specific devices and boards need their own assignment checks. Give a fictional sample resource to CPU2 and a network resource to CM. Require one successful initialization per resource. Test polling and delivery separately.

## Alternatives and cost
Keeping an external interface on a C28x core could reduce changes to message handling if the board and peripheral permissions allow it. Using the integrated Ethernet path on F28388D brings the CM into the design. A separate network schedule costs another startup dependency and an IPC contract across different processor architectures. No latency improvement is assumed.

## Revisit
Replace the illustrative rules before applying this reasoning to a specific package, board, reset domain or resource. Require device access tables, boot order, memory visibility, vector routing and buffer ownership evidence. Introduce reset epochs if one processor can restart while another retains data.

[TI SPRACQ1 §3.1.10](https://www.ti.com/lit/pdf/spracq1) · [TI SPRU514W §6.3](https://www.ti.com/lit/ug/spru514w/spru514w.pdf)
