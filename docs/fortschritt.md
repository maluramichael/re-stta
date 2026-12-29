# Fortschritt (erzeugt von `tools/progress.py`, nicht von Hand ändern)

Stand `nvidia`, Modul `StarshipTroopers.exe`. Grundlage: `progress/nvidia-StarshipTroopers-functions.csv`
(Funktionen laut Ghidra-Analyse, `tools/inventory.py`) und die Marker in `src/re/game/*.cpp`.

| | Anzahl | Anteil | Byte | Anteil |
|---|---:|---:|---:|---:|
| Funktionen gesamt | 3940 | | 1364327 | |
| nachgebaut (`RE_HOOK`) | 3171 | 80.48 % | 593517 | 43.50 % |
| benannt (Code oder Ghidra) | 3940 | 100.00 % | | |
| CRT laut Function ID | 36 | 0.91 % | 2875 | 0.21 % |

`D3D.dll` (660 Funktionen laut Ghidra): eigene DLL (`src/d3d`), 3 von 74 Exporten nachgebaut (`SPPD_DriverInfo`, `SPPD_GUID`, `SPPD_GetRequirements`), die übrigen springen über Thunks in die Original-DLL (`D3D_orig.dll`). Innerhalb der Original-DLL per `D3D_HOOK` ersetzt: 447 von 660 Funktionen (67.73 %, `src/d3d/game`, `src/d3d/hook.h`). Ohne Hook bleiben nur unerreichbare oder über Datenzellen ersetzte Funktionen (`docs/architektur.md`).

Namen aus dem Code (Adresse, Name, Art): `symbols/nvidia-StarshipTroopers-code.txt`. Wo eine Funktion nachgebaut ist,
zeigt ihr Marker `STTA 0x...` in `src/re/game`.

The drop on 24 December is on purpose: we removed assembly copied from the original program from the repository.
