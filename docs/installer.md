# Setup und Launcher für Spieler (Stand 30.11.2026, #3243)

Ziel (#3243): Der Spieler installiert das Spiel normal von CD, legt mit unserem Setup re-stta darüber, die Original-Exe wird gesichert, an ihrer Stelle steht unsere Exe. Gespielt wird über einen Launcher mit Einstellungen. Deinstallieren holt alle Originaldateien zurück.

Grundlage ist Setup und Launcher des Community-Patches 0.2.0 (`stta-community-patch/src/patcher`, MIT, eigenes Repo, Doku dort in `docs/installer.md`). Übernommen nach `src/setup` und angepasst. Bauweise unverändert: C ohne C-Laufzeit, Subsystem 5.01, das Setup startet auch unter XP SP3.

## Spielordner nach der Installation

| Datei | Herkunft | Manifest |
|---|---|---|
| `StarshipTroopers.exe` | unser Starter `stta.exe` (`src/launcher`) | `B` (Original gesichert) |
| `StarshipTroopers.orig.exe` | Exe des Nvidia-Stands: bei 1.0 und 1.1 per Delta des Community-Patches erzeugt, bei Nvidia die vorhandene | `N` |
| `D3D.dll` | eigene D3D.dll (`src/d3d`) | `B` |
| `D3D_orig.dll` | D3D.dll des Nvidia-Stands, wie oben | `N` |
| `stta-re.dll`, `stta-re-locale.txt` | Nachbau und Zusatztexte | `N` |
| `restta-launcher.exe` | Kopie des Setups, ist im Spielordner der Launcher | `N` |
| `stta-image.bin` | zum Schluss vom installierten Starter erzeugt (`--make-image`): Nvidia-Exe mit gelöschten Rümpfen, damit läuft das Spiel im eigenen Image (#3175, `docs/architektur.md`) | `N` (vor dem Erzeugen eingetragen) |
| `stta-d3d-image.bin` | ebenso aus `D3D_orig.dll` (`d3d_make_image` unserer `D3D.dll`), damit lädt das Spiel `D3D_orig.dll` nicht mehr | `N` (vor dem Erzeugen eingetragen) |
| `FONTS\...` (nur 1.0) | Schriften des Nvidia-Stands per Delta | `B` bzw. `N` |

- Alte Verknüpfungen auf `StarshipTroopers.exe` (Startmenü der CD-Installation) starten damit re-stta.
- Liegt `stta-image.bin` im Ordner, startet `stta.exe` das Spiel im eigenen Image, die Original-Exe wird nicht geladen. Scheitert das vor dem ersten Spielcode (Bereich `0x400000` belegt, Image defekt), fällt es auf den Weg über die Original-Exe zurück, das Log des Versuchs liegt dann als `stta-re-image.log` daneben.
- Im Hook-Betrieb startet `stta.exe` `StarshipTroopers.orig.exe`, wenn sie neben ihm liegt, sonst wie bisher `StarshipTroopers.exe` (Entwicklungsordner `D:/Games/stta/restta`). Liegt keine `.orig.exe` daneben und heißt der Starter selbst `StarshipTroopers.exe`, bricht er mit Meldung ab, statt sich selbst zu starten.
- Das Spiel läuft als `StarshipTroopers.orig.exe` (Test 30.11. 09:02, Kartenkommentar #3243). `tools/run.ps1 -Launcher StarshipTroopers.exe -Dir <ordner>` testet einen installierten Ordner und findet den Spielprozess unter beiden Namen.
- Icons: Nach dem Schreiben kopiert das Setup `RT_ICON` und `RT_GROUP_ICON` aus `StarshipTroopers.orig.exe` in den Starter (`copy_icon`, `UpdateResourceW`), das Spiel-Icon kommt so aus der Installation des Spielers und nie ins Repo. Kopfzeile, Verknüpfung und Apps-Eintrag nehmen es direkt aus der `.orig.exe`.
- Keine `dinput.dll`: Mit ihr laufen die drei Fixes des Community-Patches vor den re-stta-Hooks, `input_poll` (`0x533660`), `locale_get_string` und `cpu_measure_tsc_rate` blieben Original (Test 30.11. 08:58, `stta-re.log` meldet drei FEHLER). Maus-, Text- und Zeitfix hat der Nachbau selbst.

## Sicherung und Community-Patch

Sicherung und Manifest liegen wie beim Community-Patch in `sttafix-backup\files.txt` (Format von 0.1.0: `B <pfad>` gesichert, `N <pfad>` neu). Folge: Beide schließen sich aus. Das re-stta-Setup entfernt einen installierten Community-Patch vor der eigenen Installation (samt `dinput.dll`, `sttalauncher.exe` und dessen Apps-Eintrag). Das Setup des Community-Patches 0.2.0 entfernt umgekehrt alle re-stta-Dateien, lässt aber den Apps-Eintrag `re-stta` (Deinstallation zeigt dann auf eine fehlende Exe), eine re-stta-Verknüpfung sowie `stta-re.log` und `stta-d3d.log` stehen: Sein `core_undo` kennt nur den eigenen Eintrag und `sttafix.log`. Beheben lässt sich das nur in einer neuen Fassung des Community-Patches. Eigene Namen: Apps-Eintrag `HKCU\...\Uninstall\re-stta`, Einstellungen `HKCU\Software\re-stta`, Verknüpfung "Starship Troopers (re-stta)". Die Deinstallation löscht auch `stta-re.log`, `stta-re-image.log` und `stta-d3d.log`.

Gegen doppelte Zieldateien prüft `core_install` vor dem Schreiben, ob jede Datei nur einmal vorkommt (sonst würde die Sicherung mit dem neuen Stand überschrieben). Test: `src/setup/test_patchcore.c` (ctest `patchcore`).

## Windows XP

Seit #3248 (30.11.2026) laufen auch die re-stta-Dateien unter XP SP3:

- Die statische C-Laufzeit von VS 2022 importiert zehn Funktionen, die es erst ab Vista gibt (`FlsAlloc`, `FlsFree`, `FlsGetValue`, `FlsSetValue`, `InitializeCriticalSectionEx`, `LCMapStringEx`, `AcquireSRWLockExclusive`, `ReleaseSRWLockExclusive`, `SleepConditionVariableSRW`, `WakeAllConditionVariable`). `src/xp/xp_imp.asm` legt deren Importzeiger selbst an, `src/xp/xp_thunks.c` ruft die echte Funktion, wenn kernel32 sie hat, sonst einen XP-Ersatz (Tls statt Fls, `InitializeCriticalSectionAndSpinCount`, `LCMapStringW`, Spinlock statt SRW). Gelinkt in `stta.exe`, `stta-re.dll` und `D3D.dll`, alle mit Subsystem 5.01.
- `/Zc:threadSafeInit-` für allen C++-Code: Die threadsichere Initialisierung lokaler Statics braucht implizites TLS, und XP richtet das für per `LoadLibrary` geladene DLLs nicht ein (`stta-re.dll`). Alle drei Dateien haben jetzt kein TLS-Verzeichnis mehr.
- Prüfung: `tools/check_xp.py work/xp <dateien>` vergleicht jeden Import mit den Exporten der echten XP-SP3-DLLs vom XP-Testrechner (geholt mit `xpctl get C:/WINDOWS/system32/<dll>`), dazu Subsystem- und OS-Version. Ergebnis 30.11.: `stta.exe`, `stta-re.dll`, `D3D.dll` und `restta-setup.exe` "XP ok".
- Falle im Setup: `UpdateResourceW` von XP SP3 hängt beim Icon-Einbau an den Starter (der seit `/MANIFEST:NO`, #3175, kein `.rsrc` hat) einen leeren Abschnitt und setzt `SizeOfImage` auf 0, danach startet der Starter nicht mehr. Unter XP überspringt das Setup den Icon-Einbau (`copy_icon`); Verknüpfungen und Uninstall-Eintrag nehmen das Icon aus `StarshipTroopers.orig.exe`. Windows 11 legt den Abschnitt korrekt an (`restta-inst11`, 30.11.: fünfter Abschnitt `.rsrc`, `SizeOfImage` 0x25000, Hauptmenü über den installierten Starter).

Test auf dem XP-Testrechner (XP SP3, Pentium 4, 30.11.) in einer Kopie `C:/Games/Starship Troopers/restta-test` des Nvidia-Stands, ohne `dinput.dll` des Community-Patches: `restta-setup.exe /install ... /noshortcut /quiet` installiert, der Starter lädt `StarshipTroopers.orig.exe` mit `stta-re.dll`, 3930 von 3940 Funktionen ersetzt, btlog mit `debuglog` bis in den Sound-Init (ohne CD, #3247). Weiter kam der Lauf nicht, und Bilder gingen nicht: Der Desktop vom XP-Testrechner war gesperrt oder ohne Konsole (`BitBlt` scheitert, DirectInput meldet keinen Kooperationslevel). Die Original-Exe kam im selben Zustand nur bis zum Kopf des btlog, auch mit eingehängter CD. Offen: Lauf bis ins Menü an einem entsperrten XP-Testrechner.

## Bauen

```sh
cmake --build build --config Release        # build/src/setup/Release/restta-setup.exe (rund 7 MB)
ctest --test-dir build -C Release           # re_tests und patchcore
```

Payload (`src/setup/CMakeLists.txt`, CMake erzeugt `payload.h` und `payload-<config>.rc`): `stta.exe` als `StarshipTroopers.exe`, `stta-re.dll`, `D3D.dll`, `stta-re-locale.txt` aus `RESTTA_SETUP_LOCALE` (Standard: Spielordner, erzeugt von `tools/gen_locale_extra.py`) und die Deltas aus `RESTTA_SETUP_DELTAS` (Standard: `stta-community-patch/build/package/data`, dort von `tools/build.ps1` erzeugt, nur lesen). `patch_table.h` (Hashes der Fassungen) ist eine Kopie aus dem Community-Patch und muss zu diesen Deltas passen. Versionsnummer: `-DRESTTA_VERSION=...`.

## Tests am 30.11.2026 (Build-Rechner, Windows 11)

Kopien der unveränderten Installationen `fresh10` und `fresh11` nach `D:/Games/stta/restta-inst10` und `restta-inst11`, dazu `DDraw.dll`, `D3DImm.dll`, `dgVoodoo.conf` aus `nvidia-dgv`. SHA256 aller Dateien vorher festgehalten, VirtualStore-Zweig `BTS` vorher exportiert.

| Test | Ergebnis |
|---|---|
| 1.0, `restta-setup /install ... /quiet /noshortcut` | Rückgabe 0, 11 Dateien, `StarshipTroopers.orig.exe` und `D3D_orig.dll` mit den Hashes des Nvidia-Stands (`e0a4c8ad...`, `47da4949...`), Apps-Eintrag mit Icon aus der `.orig.exe` |
| 1.0, Spiel über `StarshipTroopers.exe` (`tools/run.ps1 -Launcher StarshipTroopers.exe`) | Hauptmenü nach 20 s, `stta-re.log`: 3930 von 3940 Funktionen ersetzt, kein FEHLER |
| 1.0, `restta-launcher.exe /uninstall ... /quiet` | alle 7636 Dateien byte-gleich mit vorher außer `btlog.log` (schreibt das Spiel), Apps-Eintrag weg |
| 1.1 mit Community-Patch 0.2.0 (`sttafix-setup-0.2.0.exe /install`), dann `restta-setup /install` | entfernt erst 0.2.0 (`dinput.dll`, `sttalauncher.exe`, dessen Apps-Eintrag), installiert dann re-stta |
| 1.1, `restta-setup /install` zweimal (Weg jeder künftigen Aktualisierung) | Rückgabe 0 und 0, der zweite Lauf entfernt erst re-stta, die Sicherung bleibt die 1.1-Exe (`9681f204...`), Spiel bis ins Hauptmenü, 3930 von 3940 ersetzt |
| 1.1, Community-Patch 0.2.0 über re-stta | Rückgabe 0, re-stta-Dateien entfernt, übrig bleiben Apps-Eintrag `re-stta`, `stta-re.log`, `stta-d3d.log` (siehe oben, von Hand entfernt) |
| Setup-Fenster, Ordner `restta-inst11` | Anzeige "re-stta or the community patch is installed in this folder" |
| Launcher, Play (per `WM_COMMAND IDOK`) | Spiel läuft als `StarshipTroopers.orig.exe` bis ins Hauptmenü, 3930 von 3940 ersetzt, kein FEHLER |
| 1.1, Deinstallation über den Launcher | byte-gleich außer `btlog.log` und `interface\textures\tcache\*.txf` (legt das Spiel an) |
| VirtualStore `BTS` nach allen Tests | unverändert |
| 1.1, Setup 0.1.0 mit Icon-Kopie | Icon von `StarshipTroopers.exe` bildgleich mit dem der `.orig.exe`, Spiel bis ins Hauptmenü (3930 von 3940, kein FEHLER), Deinstallation byte-gleich bis auf Dateien des Spiels |

Bilder: `~/.claude/screenshots/re-stta/installer-*.png`.

**Nicht getestet:** Spielordner unter `C:\Program Files` mit UAC (runas-Weg wie in 0.2.0), Spiellauf bis ins Menü unter Windows XP, Desktop-Verknüpfung über die Oberfläche (Code unverändert aus 0.2.0).

**Grenzen:**

- Windows 10/11: Das Spiel startet nur mit einem DirectDraw-Wrapper wie dgVoodoo2. Das Setup bringt keinen mit (wie 0.2.0), für die Tests lagen die Dateien von Hand im Ordner.
- Fehlermeldungen von `stta.exe` sind deutsch.
