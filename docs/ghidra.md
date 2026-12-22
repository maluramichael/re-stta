# The Ghidra repository of the original

Names, types and comments of the original live in a private repository, `re-stta-ghidra`, cloned next to this one (RST-5661, layout from the RE Playbook, handbook section 49). This repository holds only our own code and docs.

It contains `StarshipTroopers.exe` and `D3D.dll` of the Nvidia build (checksums in its `game.json`, the same as in `ghidra/import_binary.py`). CD version 1.0 and patch 1.1 are not in it: their names are exports, resources and library functions only (`symbols/v1.*`).

## Look something up, write it back

```sh
uv run tools/ghidra.py build                      # once per clone, a few minutes
uv run tools/ghidra.py find 0x005363c0            # or a name: view_draw
uv run tools/ghidra.py name 0x005363c0 view_draw  # commits and pushes
uv run tools/ghidra.py comment 0x005363c0 "..."   # mark guesses with "assumption:"
```

Then summarise the finding with its address in `docs/` here. Comments in the Ghidra repository quote this repository as of 2026-12-22 (`file:line`).

## State on 2026-12-22

| Program | Functions | Named |
|---|---:|---:|
| `starshiptroopers.exe` | 3956 | 3940 |
| `d3d.dll` | 662 | 597 |

Named includes library functions recognised by Ghidra. A hex suffix (`sub_401700`, `fn_444590`) means the purpose is still open. 14 structures are declared in `types/`, each size checked against `static_assert` in `src/re/game` where there is one.

## The older local project

`work/ghidra/re-stta.gpr` and the scripts in `ghidra/` still produce the function inventory for `tools/progress.py` (`ghidra/inventory.py`) and take `callees:` selectors (`ghidra/dump.py`). It is a cache: nothing should exist only there.
