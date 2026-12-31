# 25 · Interrupt a paired update on paper

[English article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## Host C11 lab · Replay the reset boundaries

[Source](src/recovery.c) · [Types](src/recovery.h) · [Tests](tests/test_recovery.c)

Repeated readiness messages during trial are idempotent. Trial readiness expires at reset. At cut 8 the partial record still selects J+K. Replies from M+N leave that restart waiting even when both CPUs answer.

Run this block here on a Unix-like host with a C11 compiler. The C program embeds the synthetic inputs as typed records. Python reads the editable fixtures separately.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-25.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"             # exit 0, 6=WAIT 7=J+K 8=J+K 9=M+N
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"        # silent on success, exit 0
    "$out/lab" --fault     # exit 1, cut=8 record=partial expected=WAIT claimed=M+N
)
```

The default covers all ten cuts in the Python example. Use `--fault` for torn or pass `half` or `silent`. The model allows ten events and two compatible pairs. Single-character labels identify images and zero marks absence. C28x reset behavior, IPC freshness and persistent writes are outside this replay.

## Python exercise

Each pair needs two nonempty image labels in CPU1, CPU2 order. `previous` is assumed intact and confirmed, or null if unavailable. `allowed` lists compatible identities. The two `checks` supply independent verification outcomes for the two received candidates. A new receipt clears that CPU's verification. A trial needs both checks and compatibility. Trial readiness from both CPUs permits `begin`. Only `seal` makes the new pair selectable after reset.

Cut 0 precedes the first event. Cut k immediately follows event k. Each cut starts a separate restart experiment. `restart` supplies fresh identity replies by cut. Missing or unequal replies yield WAIT. `claims` must state exactly one outcome per cut. PASS can include WAIT. An invalid event sequence fails before claim comparison.

In a copy of `cuts.json`, remove the second reply at cut 9. The seal remains intact but the expected decision becomes WAIT. Replace the last claim with WAIT to make the report accurate again.

## Reproduce locally

Run each command separately in this folder with Python 3.8 or newer. Only the standard library is used. All input is local JSON. The first case should exit 0. Each deliberate defect should exit 1 with the line shown below its command.

```sh
python3 -B src/recovery.py fixtures/cuts.json
# PASS 0=J+K 1=J+K 2=J+K 3=J+K 4=J+K 5=J+K 6=WAIT 7=J+K 8=J+K 9=M+N

python3 -B src/recovery.py fixtures/half.json
# FAIL cut=2 record=empty expected=J+K claimed=M+K

python3 -B src/recovery.py fixtures/torn.json
# FAIL cut=8 record=partial expected=WAIT claimed=M+N

python3 -B src/recovery.py fixtures/silent.json
# FAIL cut=6 record=empty expected=WAIT claimed=J+K

python3 -B -m unittest discover -s tests -v
# 10 tests, OK (exit 0)
```

## Scope

Identities are unique toy labels. Replies are assumed fresh and in CPU order. The model assumes a reliable way to distinguish a partial record from a sealed one and trusts verification results. It omits physical storage, retry timing, power behavior and image authentication. No board access or firmware writes are involved.
