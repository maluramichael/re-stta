# The Ghidra repository of the original

Names, types and comments of the original live in a private repository, `re-stta-ghidra`, cloned next to this one (RST-5661, layout from the RE Playbook, handbook section 49). This repository holds only our own code and docs. There is no second Ghidra project here any more (RST-5687).

It contains `StarshipTroopers.exe` and `D3D.dll` of the Nvidia build (checksums in its `game.json`). CD version 1.0 and patch 1.1 are not in it: their names are exports, resources and library functions only (`symbols/v1.*`).

## Look something up, write it back

```sh
uv run tools/ghidra.py build                      # once per clone, a few minutes
uv run tools/ghidra.py find 0x005363c0            # or a name: view_draw
uv run tools/ghidra.py name 0x005363c0 view_draw  # commits and pushes
uv run tools/ghidra.py comment 0x005363c0 "..."   # mark guesses with "assumption:"
```

Then summarise the finding with its address in `docs/` here. Comments in the Ghidra repository quote this repository as of 2026-12-22 (`file:line`).

A pull that changes `game.json` or `fixups/` needs `uv run tools/ghidra.py build --fresh` there: both only act at import.

Source comments and older docs name the removed scripts. `ghidra/dump.py <address>` is `tools/ghidra.py find <address>` today (for `callees:`, pass the callees it lists to a second `find`), `ghidra/inventory.py` is `tools/inventory.py`, and `ghidra/import_binary.py` is `tools/ghidra.py build`. The lists `symbols/*-entries.txt` and `-disasm.txt` are `fixups/starshiptroopers.exe.txt` there.

## Function inventory

```sh
uv run --no-project python -I tools/inventory.py   # about a minute
uv run --no-project python -I tools/progress.py
```

`tools/inventory.py` reads the local project of `re-stta-ghidra` and writes `progress/nvidia-*-functions.csv`, `src/re/bodies.inc` and `src/d3d/bodies.inc`. Two rules of its own (in the script): entries without a name are no functions and are left out, and `0x552059` and `0x557fc9` count as part of `0x552046` and `0x555b61`, whose C++ versions contain their code.

| Program | Functions in the Ghidra project | In the inventory | With a hook |
|---|---:|---:|---:|
| `starshiptroopers.exe` | 3942 | 3940 | 3940 |
| `d3d.dll` | 662 | 660 | 597 |

State 2026-12-23. The 63 functions of `d3d.dll` without a hook are unreachable or replaced through data cells (`docs/architektur.md`, step 5). 14 structures are declared in `types/`, each size checked against `static_assert` in `src/re/game` where there is one.
