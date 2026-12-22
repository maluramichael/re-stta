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
| `starshiptroopers.exe` | 3956 | 3942 |
| `d3d.dll` | 662 | 660 |

Named includes library functions recognised by Ghidra. The 16 without a name are not functions: padding, data and fragments that the analysis took for code (their comment says so). Since RST-5711 no placeholder (`sub_401700`, `fn_444590`) and no message handler with only a class number (`entry_8c_message_440190`) is left there. Code and docs in this repository still use many of the old names: look them up by address, `find 0x00440190` shows the current name (`brain_message_440190`) with its evidence.

14 structures are declared in `types/`, each size checked against `static_assert` in `src/re/game` where there is one.

## The older local project

`work/ghidra/re-stta.gpr` and the scripts in `ghidra/` still produce the function inventory for `tools/progress.py` (`ghidra/inventory.py`) and take `callees:` selectors (`ghidra/dump.py`). It is a cache: nothing should exist only there.
