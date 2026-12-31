# 24 · Check the reads during a flash operation

[English article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

A and B label CPU1 and CPU2 private banks in this synthetic example. `pump` lists declared holders throughout one operation. The clock and ECC flags represent external reviews. `issued` and `status_ok` are command acceptance and final status. Every row of `reads` gives an invented tick, writer-side role and region. The model requires RAM for all listed reads from issue inclusive to ready exclusive, with evidence for api, caller and wait. It checks strict event order and compares every unsigned 32-bit value, requiring both arrays to cover `count32`. There is no independent reference for the complete image length. Shortening both arrays and the count together can still pass.

Move the table read in a copy of `constant.json` to tick 9. That read falls outside the interval. Keep the tick at 7 and change only its region to ram for a different way to restore the evidence. Neither edit measures hardware timing.

## Reproduce locally

Run each command separately in this folder with Python 3.8 or newer. Only the standard library is used. All input is local JSON. The first case should exit 0. Each deliberate defect should exit 1 with the line shown below its command.

```sh
python3 -B src/window.py fixtures/clear.json
# PASS CPU1 bank=A busy=[3,9) verified=2 words32

python3 -B src/window.py fixtures/constant.json
# FAIL tick=7 table reads busy bank A

python3 -B src/window.py fixtures/owners.json
# FAIL pump must belong to writer alone

python3 -B src/window.py fixtures/early.json
# FAIL require issue < ready < verify < accept

python3 -B src/window.py fixtures/mismatch.json
# FAIL word[1] expected=81 read=80

python3 -B -m unittest discover -s tests -v
# 8 tests, OK (exit 0)
```

## Scope

This assumes a complete declared access table, a fixed holder and one abstract interval. It cannot find omitted interrupt paths, simulate ECC, validate timing or alignment, or inspect another bus master. The input words are invented comparison data. No board access or firmware writes are involved.
