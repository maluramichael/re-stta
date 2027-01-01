# Setup und Launcher für Spieler (Stand 3.12.2026, #3243)

Archiv: beschreibt die Setups bis 0.3.4, die den Hook-Build installieren. Heute: `docs/installer.md`.

**Stand 18.12.2026 (#4031):** Das Setup enthält keine Spieldaten, keine Deltas und keine Spieltexte. Es setzt nur auf dem Nvidia-Stand (29.10.2001) des Spielers auf; 1.0 und 1.1 lehnt es ab (seit 0.3.3). Die Testtabellen unten vom 30.11. und 3.12.2026 stammen von den Setups 0.1.0 und 0.2.0, die 1.0 und 1.1 noch annahmen. Belege: [setup-inhalt.md](setup-inhalt.md).

Ziel (#3243): Der Spieler installiert das Spiel normal von CD, legt mit unserem Setup re-stta darüber, die Original-Exe wird gesichert, an ihrer Stelle steht unsere Exe. Gespielt wird über einen Launcher mit Einstellungen. Deinstallieren holt alle Originaldateien zurück.

Grundlage ist Setup und Launcher des Community-Patches 0.2.0 (`stta-community-patch/src/patcher`, MIT, eigenes Repo, Doku dort in `docs/installer.md`). Übernommen nach `src/setup` und angepasst. Bauweise unverändert: C ohne C-Laufzeit, Subsystem 5.01, das Setup startet auch unter XP SP3.

## Spielordner nach der Installation

| Datei | Herkunft | Manifest |
|---|---|---|
| `StarshipTroopers.exe` | unser Starter `stta.exe` (`src/launcher`) | `B` (Original gesichert) |
| `StarshipTroopers.orig.exe` | die Exe des Nvidia-Stands aus dem Spielordner, unverändert | `N` |
| `D3D.dll` | eigene D3D.dll (`src/d3d`) | `B` |
| `D3D_orig.dll` | D3D.dll des Nvidia-Stands, unverändert | `N` |
| `stta-re.dll` | Referenz-Build | `N` |
| `restta-launcher.exe` | Kopie des Setups, ist im Spielordner der Launcher | `N` |
| `stta-image.bin` | zum Schluss vom installierten Starter erzeugt (`--make-image`): Nvidia-Exe mit gelöschten Rümpfen, damit läuft das Spiel im eigenen Image (#3175, `docs/architektur.md`) | `N` (vor dem Erzeugen eingetragen) |
| `stta-d3d-image.bin` | ebenso aus `D3D_orig.dll` (`d3d_make_image` unserer `D3D.dll`), damit lädt das Spiel `D3D_orig.dll` nicht mehr | `N` (vor dem Erzeugen eingetragen) |
| `DDraw.dll`, `D3DImm.dll`, `dgVoodoo.conf` (ab Windows 7) | dgVoodoo 2.87.6 (siehe unten) | `N`, eigene Wrapper-Dateien des Spielers `B` |

- Alte Verknüpfungen auf `StarshipTroopers.exe` (Startmenü der CD-Installation) starten damit re-stta.
- Liegt `stta-image.bin` im Ordner, startet `stta.exe` das Spiel im eigenen Image, die Original-Exe wird nicht geladen. Scheitert das vor dem ersten Spielcode (Bereich `0x400000` belegt, Image defekt), fällt es auf den Weg über die Original-Exe zurück, das Log des Versuchs liegt dann als `stta-re-image.log` daneben.
- Im Hook-Betrieb startet `stta.exe` `StarshipTroopers.orig.exe`, wenn sie neben ihm liegt, sonst wie bisher `StarshipTroopers.exe` (Entwicklungsordner `<game folder>`). Liegt keine `.orig.exe` daneben und heißt der Starter selbst `StarshipTroopers.exe`, bricht er mit Meldung ab, statt sich selbst zu starten.
- Das Spiel läuft als `StarshipTroopers.orig.exe` (Test 30.11. 09:02, Kartenkommentar #3243). `tools/run.ps1 -Launcher StarshipTroopers.exe -Dir <ordner>` testet einen installierten Ordner und findet den Spielprozess unter beiden Namen.
- Icons: Nach dem Schreiben kopiert das Setup `RT_ICON` und `RT_GROUP_ICON` aus `StarshipTroopers.orig.exe` in den Starter (`copy_icon`, `UpdateResourceW`), das Spiel-Icon kommt so aus der Installation des Spielers und nie ins Repo. Kopfzeile, Verknüpfung und Apps-Eintrag nehmen es direkt aus der `.orig.exe`.
- Keine `dinput.dll`: Mit ihr laufen die drei Fixes des Community-Patches vor den re-stta-Hooks, `input_poll` (`0x533660`), `locale_get_string` und `cpu_measure_tsc_rate` blieben Original (Test 30.11. 08:58, `stta-re.log` meldet drei FEHLER). Maus-, Text- und Zeitfix hat der Referenz-Build selbst.

## dgVoodoo und unbekannte Fassungen (seit 3.12.2026)

Anlass: Rückmeldung eines Spielers zu 0.1.0 auf GitHub (2.12.2026, Windows 11, Retail-CD). Drei Punkte: Das Setup lehnte seine CD-Fassung ab (nach Patch 1.1 ging es), das Spiel stürzte beim Start ab (c0000005 in `StarshipTroopers.orig.exe`, Modul unbekannt; sein `stta-re.log` endet nach `cpu_measure_tsc_rate`), dgVoodoo musste er selbst besorgen und einstellen.

- **Absturz:** auf dem Build-Rechner nachgestellt, 0.1.0 auf frischer 1.1-Kopie mit dgVoodoo (`d3d11_fl11_0`): im Fenster Hauptmenü, mit `FullScreenMode = true` derselbe Absturz, Ereignis 1000 mit Fault offset `0x2`. Das ist der Fehler aus f049692 (Tastatur-Rückruf in `0x401ad0`, Feld +0x488 bekam Stapelinhalt, Sprung nach `0x00000002`), in 0.1.0 noch enthalten. Der Stand von master läuft im selben Ordner im Image- und im Hook-Betrieb bis ins Hauptmenü, ohne CD (8d93c3c).
- **Wrapper:** Ohne `DDraw.dll` im Spielordner erscheint unter Windows 11 kein Spielfenster, der Prozess hängt (geprüft 3.12. mit dem eigenen Stand, wie in `stta-community-patch/docs/testaufbau.md` für das Original). Das Setup liefert darum ab Windows 7 (`is_win7`, dgVoodoo braucht Direct3D 11) `DDraw.dll` und `D3DImm.dll` aus `MS/x86` von `dgVoodoo2_87_6.zip` mit (SHA256 `f68cd82b...` und `85aa1d15...`, unverändert) und eine eigene knappe `src/setup/dgVoodoo.conf` (`OutputAPI = bestavailable`, `FullScreenMode = true`, `ScalingMode = stretched_ar`, `FreeMouse = true`, siehe `docs/anzeige.md`, kein Wasserzeichen). Unter XP und Vista bleiben die drei Dateien weg. Erlaubnis: Readme von dgVoodoo 2.87.6, Abschnitt "Redistribution rights": Spiele und Mods dürfen einzelne, unveränderte Komponenten mitliefern. Die DLLs liegen nicht im Repo, CMake nimmt sie aus `RESTTA_SETUP_DGVOODOO`.
- **Vollbild:** Mit `FullScreenMode = true` entscheidet das Spiel selbst (Registry-Wert "Full Screen", seit #3314 aus der Launcher-Auswahl "Mode": nur Full screen schreibt 1; geprüft: 0 ergibt ein Fenster). Fenster und randlos skaliert unsere D3D.dll selbst, darum `KeepWindowAspectRatio = false` (sonst hält dgVoodoo beim Ziehen das Seitenverhältnis fest, `docs/anzeige.md`). Der Launcher fasst die `dgVoodoo.conf` darum nicht an. Das könnte er unter Program Files ohne Adminrechte auch nicht (geprüft: Datei bleibt unverändert).
- **Rand im Menü:** Die eigene D3D.dll bleibt im Vollbild bei kleinerem Modus in der Desktop-Auflösung und setzt einen Rand (#3248). Kommt `ddraw.dll` aus dem Spielordner (Wrapper), ist das aus (`ddraw_wrapper` in `src/d3d/game/d3d_04.cpp`), sonst skalierte dgVoodoo das schon gerahmte Bild noch einmal (Menü gestaucht in einem kleinen Kasten, Launcher mit Vollbild, Desktop 2056x1169). Ohne eigenen Rand: 4:3 mit Rand links und rechts von dgVoodoo.
- **Unbekannte Fassung:** `core_detect` nimmt nur Exe und `D3D.dll` des Nvidia-Stands (SHA256, `src/setup/patchcore.h`). Das Setup-Fenster zeigt im Protokollfeld die gefundenen Hashes und den Hinweis auf den Nvidia-Patch, das Protokoll steht immer in `%TEMP%\restta-setup.log`. Die README hat dazu den Abschnitt "Troubleshooting". Die Fassung des Spielers kennen wir nicht, ohne seinen Hash lässt sie sich nicht aufnehmen.
- **VirtualStore:** Unter Program Files schreibt das Spiel (ohne Manifest) seine Logs nach `%LOCALAPPDATA%\VirtualStore\Program Files (x86)\...`. Die Deinstallation entfernt die re-stta-Logs auch dort.
- **Erster Start, Video-Konfigurator (#4024):** Das Spiel liest die Treiber-GUID in `0x5318b0` über `RegCreateKeyEx` auf `HKLM\software\BTS\SPPD\v1.00.000\Display\General` (ohne Adminrechte virtualisiert). Fehlt der Zweig im VirtualStore, legt es ihn leer an (Disposition 1) und der Wert `Driver` fehlt: `0x5318b0` gibt -1, `driver_open` scheitert, `game_init` ruft `0x401e50` und das startet `Setup.exe` (der Video-Konfigurator des Originals, `_spawn` mit `Setup.exe` aus `0x560554`); danach läuft das Spiel nicht. Ein vorhandener leerer Zweig im VirtualStore verdeckt die Werte aus HKLM vollständig. Gemessen mit einer 32-Bit-Sonde, die dieselben drei Aufrufe macht: Zweig fehlt: Disposition 1, kein `Driver`; Zweig leer: Disposition 2, kein `Driver`; Zweig mit `Driver`: gelesen. Alt: `launcher_save` schrieb `Driver`, `DirectDraw`, `D3D Driver` und `Z Depth` nur, wenn `bts_read` sie nirgends fand, und `bts_read` fällt auf HKLM zurück. Mit einer Original-Installation in HKLM blieb der VirtualStore deshalb ohne `General` und mit unvollständigen `Preferences`. Neu: `bts_fill` schreibt diese Vorgaben in jeden Speicher, dem sie fehlen (`bts_write` prüft je Speicher mit `bts_has`), vorhandene Werte bleiben. Der Launcher ruft das Original-Setup damit nie mehr auf. Test: `pwsh -File tools/test_launcher_registry.ps1 -Dir <installierte Testkopie>` (Launcher per `IDCANCEL` speichern lassen, Werte prüfen; die Fassung vor der Änderung fällt durch).

## Nvidia-Patch ohne FONTS-Ordner (GitHub #5, 22.12.2026, #5624)

Die README des Nvidia-Patches nennt nur `StarshipTroopers.exe` und `D3D.dll`. Wer nur die beiden über eine 1.0-Installation kopiert, hat keine `FONTS\Fonts_<sprache>.b2d`; die Nvidia-Exe stürzte beim Start ohne Meldung ab (nachgestellt mit Setup 0.3.3 auf einer Kopie des 1.0-Stands: `c0000005` in `stta-re.dll`, Lesezugriff auf `0x58`). Seit 0.3.4 lädt `fonts_load_402dc0` (`0x402dc0`) in dem Fall `fonts\font.b2d` der CD. Sie hat dieselben vier Rahmen; gegen `Fonts_eng.b2d` weicht in "FrontEnd" und "text blocks" nur das Leerzeichen ab, das auf die 1.1-Textur zeigt. Mit den 1.0-Texturen sind Hauptmenü und Trainingseinsatz fehlerfrei. Grenze: Eine gemischte Installation (1.1-Texturen ohne die `.b2d`) zeigte statt Leerzeichen ein Komma.

## Sicherung und Community-Patch

Sicherung und Manifest liegen wie beim Community-Patch in `sttafix-backup\files.txt` (Format von 0.1.0: `B <pfad>` gesichert, `N <pfad>` neu). Folge: Beide schließen sich aus. Das re-stta-Setup entfernt einen installierten Community-Patch vor der eigenen Installation (samt `dinput.dll`, `sttalauncher.exe` und dessen Apps-Eintrag). Das Setup des Community-Patches 0.2.0 entfernt umgekehrt alle re-stta-Dateien, lässt aber den Apps-Eintrag `re-stta` (Deinstallation zeigt dann auf eine fehlende Exe), eine re-stta-Verknüpfung sowie `stta-re.log` und `stta-d3d.log` stehen: Sein `core_undo` kennt nur den eigenen Eintrag und `sttafix.log`. Beheben lässt sich das nur in einer neuen Fassung des Community-Patches. Eigene Namen: Apps-Eintrag `HKCU\...\Uninstall\re-stta`, Einstellungen `HKCU\Software\re-stta`, Verknüpfung "Starship Troopers (re-stta)". Die Deinstallation löscht auch `stta-re.log`, `stta-re-image.log` und `stta-d3d.log`.

Gegen doppelte Zieldateien prüft `core_install` vor dem Schreiben, ob jede Datei nur einmal vorkommt (sonst würde die Sicherung mit dem neuen Stand überschrieben). Test: `src/setup/test_patchcore.c` (ctest `patchcore`).

## Windows XP

Seit #3248 (30.11.2026) laufen auch die re-stta-Dateien unter XP SP3:

- Die statische C-Laufzeit von VS 2022 importiert zehn Funktionen, die es erst ab Vista gibt (`FlsAlloc`, `FlsFree`, `FlsGetValue`, `FlsSetValue`, `InitializeCriticalSectionEx`, `LCMapStringEx`, `AcquireSRWLockExclusive`, `ReleaseSRWLockExclusive`, `SleepConditionVariableSRW`, `WakeAllConditionVariable`). `src/xp/xp_imp.asm` legt deren Importzeiger selbst an, `src/xp/xp_thunks.c` ruft die echte Funktion, wenn kernel32 sie hat, sonst einen XP-Ersatz (Tls statt Fls, `InitializeCriticalSectionAndSpinCount`, `LCMapStringW`, Spinlock statt SRW). Gelinkt in `stta.exe`, `stta-re.dll` und `D3D.dll`, alle mit Subsystem 5.01.
- `/Zc:threadSafeInit-` für allen C++-Code: Die threadsichere Initialisierung lokaler Statics braucht implizites TLS, und XP richtet das für per `LoadLibrary` geladene DLLs nicht ein (`stta-re.dll`). Alle drei Dateien haben jetzt kein TLS-Verzeichnis mehr.
- Prüfung (Playbook Abschnitt 1, #3942): `uv run --no-project python -I tools/xp_check.py --skip DDraw.dll,D3DImm.dll build/src/setup/Release/restta-setup.exe` prüft das Setup und jede eingebettete PE: x86, OS- und Subsystem-Version höchstens 5.1, nur Importe aus `tools/xp_exports.txt` (XP SP3). Läuft in der CI nach dem Build. `--skip` nimmt die dgVoodoo-DLLs aus (Subsystem 6.0), die das Setup erst ab Windows 7 ablegt (`setup.c` `is_win7`); das prüft das Skript nicht. Ergebnis 11.12.: 6 PEs, die vier eigenen "ok". Statisch geprüft ist nicht auf XP gelaufen.
- Falle im Setup: `UpdateResourceW` von XP SP3 hängt beim Icon-Einbau an den Starter (der seit `/MANIFEST:NO`, #3175, kein `.rsrc` hat) einen leeren Abschnitt und setzt `SizeOfImage` auf 0, danach startet der Starter nicht mehr. Unter XP überspringt das Setup den Icon-Einbau (`copy_icon`); Verknüpfungen und Uninstall-Eintrag nehmen das Icon aus `StarshipTroopers.orig.exe`. Windows 11 legt den Abschnitt korrekt an (`restta-inst11`, 30.11.: fünfter Abschnitt `.rsrc`, `SizeOfImage` 0x25000, Hauptmenü über den installierten Starter).

Test auf dem XP-Testrechner (XP SP3, Pentium 4, 30.11.) in einer Kopie `<games folder on the XP machine>/restta-test` des Nvidia-Stands, ohne `dinput.dll` des Community-Patches: `restta-setup.exe /install ... /noshortcut /quiet` installiert, der Starter lädt `StarshipTroopers.orig.exe` mit `stta-re.dll`, 3930 von 3940 Funktionen ersetzt, btlog mit `debuglog` bis in den Sound-Init (ohne CD, #3247). Weiter kam der Lauf nicht, und Bilder gingen nicht: Der Desktop vom XP-Testrechner war gesperrt oder ohne Konsole (`BitBlt` scheitert, DirectInput meldet keinen Kooperationslevel). Die Original-Exe kam im selben Zustand nur bis zum Kopf des btlog, auch mit eingehängter CD. Offen: Lauf bis ins Menü an einem entsperrten XP-Testrechner.

## Bauen

```sh
pwsh -File tools/build-setup.ps1 [-Version 0.3.0]   # build/src/setup/Release/restta-setup.exe, danach alle Tests per ctest
pwsh -File tools/release.ps1 -Version 0.3.0         # Tag v0.3.0 setzen und pushen, GitHub baut und legt das Release an
```

GitHub (`.github/workflows/build.yml`, Vorlage re-playbook HANDBUCH.md Abschnitt 13, #3355): Jeder Push nach `master` (außer reiner Doku) baut auf `windows-2022` mit `tools/build-setup.ps1` und hängt das Setup als Artefakt an, ein Tag `v*` legt ein Release mit `restta-setup-<version>.exe` an. Kein Nachinstallieren von `v141_xp`: der Hook-Weg baut mit v143, XP über die Thunks in `src/xp`. Spieldaten gibt es dort nicht: `re_tests` und `test_patchcore` brauchen keine, die Engine-Tests überspringen ihre Datenfälle ohne `RESTTA_DATA`.

Payload (`src/setup/CMakeLists.txt`, CMake erzeugt `payload.h` und `payload-<config>.rc`): `stta.exe` als `StarshipTroopers.exe`, `stta-re.dll`, `D3D.dll`, `LICENSE`, `NOTICE` und dgVoodoo aus `RESTTA_SETUP_DGVOODOO`. Lokal kommt dgVoodoo aus dem Ordner der Community-Patch-Arbeit (nur lesen), auf GitHub lädt `tools/build-setup.ps1` `dgVoodoo2_87_6.zip` (`MS/x86`) und prüft die SHA256. Versionsnummer: `-DRESTTA_VERSION=...`.

## Tests am 30.11.2026 (Build-Rechner, Windows 11)

Kopien der unveränderten Installationen `fresh10` und `fresh11` nach `<games folder>/restta-inst10` und `restta-inst11`, dazu `DDraw.dll`, `D3DImm.dll`, `dgVoodoo.conf` aus `nvidia-dgv`. SHA256 aller Dateien vorher festgehalten, VirtualStore-Zweig `BTS` vorher exportiert.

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

## Tests am 3.12.2026 (Build-Rechner, Windows 11, Setup 0.2.0 aus master)

Kopien von `fresh10` und `fresh11`, ohne Wrapper und ohne eingehängtes ISO, Registry-Zweig `BTS` vorher gesichert und danach zurückgespielt.

| Test | Ergebnis |
|---|---|
| 0.1.0 auf 1.1 mit dgVoodoo (`d3d11_fl11_0`) im Fenster / im Vollbild | Hauptmenü / Absturz c0000005, Fault offset `0x2` (wie beim Spieler) |
| master auf 1.1 mit dgVoodoo im Vollbild, Image- und Hook-Betrieb | Hauptmenü, kein Absturz |
| master ohne Wrapper im Fenster | kein Spielfenster, Prozess hängt |
| 1.0 und 1.1, `restta-setup /install ... /quiet` | Rückgabe 0, mit `DDraw.dll`, `D3DImm.dll`, `dgVoodoo.conf` im Manifest (`N`), Images erzeugt |
| 1.1, Launcher "Full screen" aus, Spiel ohne CD | Hauptmenü im Fenster |
| 1.0, Launcher "Full screen" an, Play | Hauptmenü im Vollbild 4:3 mit Rand (nach dem Ausschalten des eigenen Rands bei Wrapper) |
| 1.0, Setup erneut über die Installation | Rückgabe 0, entfernt erst die alte Installation |
| 1.0 und 1.1, Deinstallation | byte-gleich bis auf `btlog.log` und `interface\textures\tcache\*.txf` |
| 1.1 mit eigenen dgVoodoo-Dateien des Spielers, Installation und Deinstallation | Wrapper-Dateien als `B` gesichert, danach byte-gleich zurück |
| Unbekannte Exe (ein Byte angehängt) | Setup-Fenster: "not supported yet", Hashes und Hinweis auf Patch 1.1, Install gesperrt, `%TEMP%\restta-setup.log` geschrieben |
| 1.1 unter `C:\Program Files (x86)\Hasbro Interactive\Starship Troopers` (nur Admin schreibt) | Setup findet den Ordner selbst, startet per runas (UAC), installiert; Neuinstallation ebenso; Spiel ohne Adminrechte bis ins Hauptmenü, Logs im VirtualStore; Deinstallation per runas byte-gleich bis auf `btlog.log`, Apps-Eintrag weg, Logs im VirtualStore weg |

Bilder: `~/.claude/screenshots/re-stta/issue1-*.png`.

**Nicht getestet:** Spiellauf bis ins Menü unter Windows XP, Windows 7 und 8 mit dgVoodoo, Desktop-Verknüpfung über die Oberfläche (Code unverändert aus 0.2.0).

**Grenzen:**

- Andere Fassungen als den Nvidia-Stand erkennt das Setup nicht. Abhilfe für den Spieler: den Nvidia-Patch einspielen (ersetzt Exe und `D3D.dll` ganz).
- Fehlermeldungen von `stta.exe` sind deutsch.
