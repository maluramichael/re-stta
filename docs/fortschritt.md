# Fortschritt (erzeugt von `tools/progress.py`, nicht von Hand ändern)

Stand `nvidia`, Modul `StarshipTroopers.exe`. Grundlage: `progress/nvidia-StarshipTroopers-functions.csv`
(Funktionen laut Ghidra-Analyse, `ghidra/inventory.py`) und die Marker in `src/re/game/*.cpp`.

| | Anzahl | Anteil | Byte | Anteil |
|---|---:|---:|---:|---:|
| Funktionen gesamt | 3438 | | 818751 | |
| nachgebaut (`RE_HOOK`) | 11 | 0.32 % | 713 | 0.09 % |
| benannt (Code oder Ghidra) | 57 | 1.66 % | | |
| CRT laut Function ID | 36 | 1.05 % | 2872 | 0.35 % |

`D3D.dll` (575 Funktionen) ist noch nicht begonnen.

## Namen aus dem Code

| Adresse | Name | Status | Byte | Datei |
|---|---|---|---:|---|
| `0x401730` | `locale_get_string` | nachgebaut | 16 | `src/re/game/locale.cpp` |
| `0x401740` | `locale_get_string_offset` | nachgebaut | 22 | `src/re/game/locale.cpp` |
| `0x401760` | `locale_set_language` | nachgebaut | 77 | `src/re/game/locale.cpp` |
| `0x4017b0` | `locale_current_index` | nachgebaut | 6 | `src/re/game/locale.cpp` |
| `0x4017c0` | `locale_entry` | nachgebaut | 13 | `src/re/game/locale.cpp` |
| `0x4017d0` | `locale_current` | nachgebaut | 15 | `src/re/game/locale.cpp` |
| `0x4017e0` | `locale_load` | nachgebaut | 190 | `src/re/game/locale.cpp` |
| `0x4018a0` | `locale_store_line` | nachgebaut | 111 | `src/re/game/locale.cpp` |
| `0x401910` | `locale_free` | nachgebaut | 80 | `src/re/game/locale.cpp` |
| `0x401960` | `locale_find_by_ext` | nachgebaut | 54 | `src/re/game/locale.cpp` |
| `0x403820` | `ini_read_section` | original | 194 | `src/re/game/locale.cpp` |
| `0x531e00` | `bt_log` | original | 81 | `src/re/game/locale.cpp` |
| `0x531f30` | `bt_fatal` | original | 82 | `src/re/game/locale.cpp` |
| `0x532310` | `heap_alloc` | original | 203 | `src/re/game/locale.cpp` |
| `0x5323e0` | `heap_alloc_zero` | original | 49 | `src/re/game/locale.cpp` |
| `0x532420` | `heap_free` | original | 170 | `src/re/game/locale.cpp` |
| `0x534830` | `cpu_measure_tsc_rate` | nachgebaut | 129 | `src/re/game/profile.cpp` |
| `0x54d5fe` | `crt_fclose` | original | 86 | `src/re/game/locale.cpp` |
| `0x54d674` | `crt_fopen` | original | 19 | `src/re/game/locale.cpp` |
| `0x54d687` | `crt_sprintf` | original | 82 | `src/re/game/locale.cpp` |
| `0x5ac3d0` | `g_locale_table` | global | - | `src/re/game/locale.cpp` |
| `0x5b18a0` | `g_locale_index` | global | - | `src/re/game/locale.cpp` |
| `0x869d3c` | `g_main_heap` | global | - | `src/re/game/locale.cpp` |
