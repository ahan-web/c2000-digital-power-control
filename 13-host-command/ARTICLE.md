# What Does a Command Acknowledgment Mean?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Three reads complete zero, two and one commands](cover.png)

*The second read finishes one command, contains another in full and leaves the third hanging. Which of them should get a reply?*

I used three reads to deliver three commands in a small host exercise. That sounds like a poor test of a stream parser until you count how many commands become eligible after each read. The answer is 0, 2 and 1. A program that assumes one operation per receive call can get the total exactly right while making a mistake on every boundary.

In a power controller the more expensive mistake comes a little later. Suppose a host gets a successful reply to a request to begin a step. If I mark that instant as the start of current regulation, every timing calculation that follows inherits an assumption about the reply. I want to know what the controller had actually done by the time it could send those bytes back.

## Reading backward from a reply

For this part of Digital Power Control on the TMS320F28377D, I started at the application response and traced what had to happen before it. I will call the communications processor CPU2 in this simplified account. The receive path I reviewed uses a TCP server. Network support moves data into a buffer. Application code looks for a frame, checks its length and contents, and dispatches a command. There are separate responsibilities here even when several of them execute in one pass through the main loop.

I found it helpful to group the handlers by what they can change. Start, stop, pause and resume affect the course of an operation. A different group prepares step data, updates it, restores it or asks for the next step. There are also queries about versions and operations involving calibration or gains. An unsolicited measurement report travels in the other direction and may appear near a reply without belonging to that request.

In the operating path I examined, registering an event can precede a reply. For step data, I found processing followed by a conditional error check before the response. This ordering matters. A negative reply alone would be weak evidence that every earlier change had been rolled back. To establish that, I would need to trace the writes and any undo path for that particular command. Conversely, seeing an event registered says little about whether the next state will allow it to run.

Those observations come from reading firmware. I have no host-side trace here to establish a retry policy or what a particular screen displays. The distinction is worth keeping even in a system with a beautifully simple user interface. A button labeled Start may depend on a whole series of events after the request leaves the computer.

## Put the receive boundaries where they hurt

[TCP as specified in RFC 9293, §3.7](https://www.rfc-editor.org/rfc/rfc9293.html#section-3.7) gives the application a stream of bytes. A segment boundary does not establish a corresponding read or write boundary for the application. A transport acknowledgment and the application reply I am interested in also answer different questions. The former concerns transport of data. Only the application can say what it made of a command.

I wanted a test small enough to check with a pencil. The [fictional input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/13-host-command/fixtures/reads.csv) uses ASCII letters. PA and PB stand for preparing steps A and B, and GO represents an operating request. They are just labels in an event list. Nothing in the program operates a device. The entire grammar, including the punctuation, is invented for the lab.

| Read | Characters | Newly accepted |
| --- | --- | --- |
| 1 | `~2P` | none |
| 2 | `A91!~2PB92!~2` | PA, PB |
| 3 | `GO96!` | GO |

The tilde starts a candidate. A single decimal digit gives the number of letters. Two uppercase hexadecimal digits carry the sum of their ASCII values modulo 256. The exclamation mark ends the candidate. P is 80 and B is 66, so their sum is 146, written as 92 in base 16. The 2 ahead of PB counts letters only. That detail is easy to miss when a length in another layer measures storage words.

After read 1 the parser owes the caller no event. It does owe the next call the partial candidate. At the first exclamation mark in read 2, the saved P joins A and the check succeeds. If the parser returns immediately without preserving the rest of that read, it loses a whole valid request and the beginning of another. A receive buffer can be empty at the end of a call while a frame remains unfinished.

The [parser](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/13-host-command/src/stream.py) consumes characters until the input runs out, carrying only the current candidate between chunks in addition to its result lists. For this grammar the largest pending candidate before the terminator is 13 characters. A new tilde always starts over. That rule works because neither the letters nor the check field can legitimately contain a tilde. I would have to revisit it for an arbitrary binary payload.

## A successful recovery should still fail the test

I truncated the first candidate and inserted a bad one in the [damaged input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/13-host-command/fixtures/damage.csv). A new tilde cuts off `~2P`. Then `~2PA92!` supplies the check for PB alongside the letters PA. The parser rejects both candidates and accepts PB and GO farther along the stream.

The command line prints `reads=3 accepted=PB,GO` followed by `FAIL truncated,checksum` and exits with status 1. I wanted both parts of that result. Checking only whether an error occurred would let a parser discard everything after the first error. An accepted list alone would hide damage whenever the remaining commands happened to look reasonable.

There is another trap in that output. GO has passed a syntax and vocabulary check. Whether the sequence is meaningful after losing a preparation event is a question for an operating state machine. This lab stops at admission to an event list. It makes no claim that executing the surviving requests would be permissible.

For a different kind of failure, swap PB to BP and leave 92 in place. Addition gives the same answer in either order. The vocabulary check rejects BP, but the sum itself is blind to the swap. I would give this check credit for catching some transmission errors and no credit for authenticating a sender.

## What the parser can promise

The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/13-host-command/tests/test_stream.py) move a cut through every position of the clean stream. The command line also compares the supplied grouping with a single combined read and with one character per read. All three produce `PA,PB,GO` for the clean table. Splitting a message never gives the parser permission to reorder it. Seeing GO twice in the input, on the other hand, produces two events. We have no request identity that could distinguish a retry from an intentional repeat.

Why keep an event list at all? A short receive handler could call the operating code directly as soon as a frame passes. That saves storage and a scheduling step. It also makes the work done on a receive call depend on how many complete commands happen to arrive together. A slow operation can delay parsing the next one. A separate consumer can make state changes in one place, at the cost of waiting time and a decision about what happens when its queue fills.

I chose the latter separation for the [exercise](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/13-host-command). As the [decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/13-host-command/ADR.md) explains, the list is unbounded for a finite file. A real acceptance reply would need a precise rule about capacity. If a queue can refuse a request, a reply promising that it was queued must wait for the insertion to succeed. It would also need a policy for duplicates and for commands that can no longer be used after a transition.

## Carry one question to the next processor

For a request involving step B I would label the first observation “accepted by CPU2” and keep the next field empty until I could associate a transfer with it. [TI's IPC example on CPU1](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/driverlib/f2837xd/examples/dual/ipc/ipc_ex3_basic_sysconfig_c28x1.c#L134-L145) illustrates why that extra field is useful. Its sender waits for acknowledgment and then reads a response. The example has its own direction and purpose. It does not define a host command.

Part 14 follows the lifetime of that next buffer. Only after we know when its reader finished can we ask which current reference a control tick consumed. That last question is the one I would want answered before putting a vertical line marked “regulation began” on a plot.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/13-host-command/src/stream.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/13-host-command/tests/test_stream.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/13-host-command/src/stream.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/13-host-command/README.md)
