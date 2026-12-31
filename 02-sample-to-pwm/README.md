# When Does a Sample Reach the PWM?

[Article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

Use one row per event, shuffled, with integer ticks on a single invented clock. Trigger starts acquisition, hold ends it, ready denotes readable data, entry starts the handler and read is its first use of this result. Write means the shadow write has arrived. Load is the intended transfer. Edge is a candidate output event only.

Read at ready is accepted. Write at load fails the strict deadline. Printed order at a tie follows CSV order and has no hardware meaning. The early case buys spare ticks with an invalid read. The late case loses all write margin. Move write to 29 in a scratch copy of the latter and expect one tick of margin. This checks one result and one target boundary. It cannot resolve clock crossings, actual old data, overwritten registers, output qualification or gate motion.

## Reproduce locally

Use Python 3.8 or later with its standard library, from this folder. All inputs are synthetic. No device is involved. Run the commands after the dollar signs. The exit lines give expected process status.

```text
$ python3 -B src/timeline.py fixtures/normal.csv
trigger hold entry ready read write load edge
read-ready=+1 load-write=+6 ticks
PASS
exit 0

$ python3 -B src/timeline.py fixtures/early.csv
trigger hold entry read ready write load edge
read-ready=-2 load-write=+8 ticks
FAIL early read
exit 1

$ python3 -B src/timeline.py fixtures/late.csv
trigger hold entry ready read load write edge
read-ready=+1 load-write=+0 ticks
FAIL missed deadline
exit 1
```

## Check the boundaries

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 6 tests and OK. See [source](src/timeline.py), [inputs](fixtures/) and [tests](tests/test_timeline.py). Use complete nonempty tables in the supplied schema. Malformed files fall outside this exercise.
