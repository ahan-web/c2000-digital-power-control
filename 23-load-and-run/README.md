# 23 · Audit one execution claim

[English article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

The selected synthetic map and ordered events describe one CPU and one image. Each section uses integer slots in a single invented address space. `memory` labels the run region. The flash source for the loop is a scenario assumption. The checker compares the source slot but has no independent load-region classification. The run interval includes `run` and excludes `run + length`. Directly placed sections are assumed present. For a relocated section the model needs an exact, completed copy before a PC sample. Only the named section, run memory and exact sampled slot can support a claim.

Try changing the last PC and the claimed PC together from 126 to 132 in a copy of `sample.json`. The end is exclusive, so there are zero matching ranges. Changing only the claim to 125 fails even though that slot lies inside the loop.

## Reproduce locally

Run each command separately in this folder with Python 3.8 or newer. Only the standard library is used. All input is local JSON. The first case should exit 0. Each deliberate defect should exit 1 with the line shown below its command.

```sh
python3 -B src/placement.py fixtures/sample.json
# PASS selected=mixed loop@ram pc=126

python3 -B src/placement.py fixtures/inactive.json
# FAIL selected=mixed claimed=debug

python3 -B src/placement.py fixtures/whole.json
# FAIL samples cannot establish whole-image execution

python3 -B -m unittest discover -s tests -v
# 10 tests, OK (exit 0)
```

## Scope

This assumes well-formed maps, trusted memory labels and events, no overlays or subsequent writes, and a single address space. It cannot parse a TI map, verify bytes, infer boot mode or establish whole-image coverage. No board access or firmware writes are involved.
