# Admit complete events before changing state

Digital Power Control on the TMS320F28377D · Part 13

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## Run locally

Use Python 3.8 or later with the standard library. Run each command separately from this directory. All inputs are synthetic. No hardware is involved.

Each ASCII CSV row is one read. Join the rows without separators. In a frame such as `~2PB92!`, the digit counts letters and the uppercase sum covers the body modulo 256. The fictional vocabulary is PA, PB and GO. A new marker abandons any unfinished frame. The command compares chunked, combined and character-at-a-time parsing. The tests also check the expected sequence independently.

Damage must leave PB and GO visible while rejecting a partial frame and a frame with an incorrect sum. An accepted label only enters a list. No socket, authorization, command execution, device protocol or timeout is simulated.

## Replays

### Reads · exit 0

```sh
python3 -B src/stream.py fixtures/reads.csv
```

```text
reads=3 accepted=PA,PB,GO
PASS same order
```

### Damage · exit 1

```sh
python3 -B src/stream.py fixtures/damage.csv
```

```text
reads=3 accepted=PB,GO
FAIL truncated,checksum
```

## Unit tests

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 10 tests and `OK`. A deliberate replay failure is a successful test when the expected reason matches.
