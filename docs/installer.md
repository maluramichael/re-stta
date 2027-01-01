# Setup der Engine für Spieler (Stand 24.12.2026, #5470, #5473)

`restta-setup.exe` (`src/setup`) installiert die eigene Engine in eine vorhandene Installation, ab Release 0.4.0. Die Setups bis 0.3.4 lieferten den Hook-Nachbau (`docs/archiv/installer-hook-nachbau.md`).

Aufruf: `restta-setup.exe` (Fenster), `/install "<Ordner>" [/noshortcut] [/quiet]`, `/uninstall "<Ordner>" [/yes] [/quiet]`.

## Spielordner nach der Installation

| Datei | Herkunft | Manifest |
|---|---|---|
| `restta.exe` | Engine | `N` |
| `StarshipTroopers.exe` | ebenfalls die Engine, damit alte Verknüpfungen sie starten | `B` |
| `restta-launcher.exe` | Launcher der Engine (`engine/launcher`), Ziel der Desktop-Verknüpfung | `N` |
| `restta-uninstall.exe` | Kopie des Setups, Ziel von "Apps": neu einspielen oder entfernen | `N` |
| `re-stta-LICENSE.txt`, `re-stta-NOTICE.txt`, `re-stta-OFL.txt` | Lizenz (OFL: Schrift Archivo im Launcher) | `N` |
| `sttafix-backup/` | verdrängte Originale und das Manifest `files.txt` (`B` = gesichert, `N` = neu angelegt) | |

Bis 0.3.4 hieß die Kopie des Setups `restta-launcher.exe`. Den Namen trägt jetzt der Launcher der Engine, der `restta.exe` neben sich startet (`engine/launcher`, Kern und Oberfläche aus anvil); vorhandene Verknüpfungen bleiben damit gültig. Die Icons beider Engine-Exes kommen aus der gesicherten `StarshipTroopers.exe` (nicht unter XP, siehe `setup.c`, `copy_icon`). dgVoodoo, `D3D.dll` und `stta-re.dll` liegen nicht mehr bei: Die Engine zeichnet selbst mit OpenGL.

Das Setup fasst außer `StarshipTroopers.exe` keine Datei des Spiels an und löscht nie eine Datei, die nicht in seinem Manifest steht (Ausnahme: die Protokolle von Engine, Launcher und Hook-Nachbau bei der Deinstallation).

## Welche Fassungen angenommen werden

`core_detect` (`patchcore.h`) verlangt `StarshipTroopers.exe`, `Locale`, `units`, `missions` und `Fonts\font.b2d`. Die Engine selbst läuft mit den Spieldaten. Für den Eintrag `Edition` in `restta.log` liest sie den PE-Zeitstempel der Original-Exe, wenn sie im Spielordner oder als Sicherung vorliegt. Fehlt ein bekannter Zeitstempel, steht dort `Unknown`.

- Nvidia-Patch und Patch 1.1: angenommen (beide tragen dieselben Daten).
- 1.0 von CD (auch nur mit der Exe und `D3D.dll` des Nvidia-Patches): angenommen. `Fonts_<sprache>.b2d` bringen erst die Patches, die Engine lädt dann `Fonts/font.b2d` der CD (RST-5625). Sonst unterscheiden sich die Daten von 1.0 und 1.1 nur in `font.ppm` und `verdana.ppm`.

## Update einer Installation bis 0.3.4 oder des Community-Patches

Ein Weg für alles (`core_install`): vorhandene Sicherungen und Manifestzeilen bleiben, die Dateien des Hook-Nachbaus und des Community-Patches werden zurückgenommen (`core_retire`), aber nur, wenn sie im Manifest stehen (`is_obsolete`: `StarshipTroopers.orig.exe`, `D3D_orig.dll`, `D3D.dll`, `stta-re.dll`, `stta-image.bin`, `stta-d3d-image.bin`, `stta-re-locale.txt`, `DDraw.dll`, `D3DImm.dll`, `dgVoodoo.conf`, `dinput.dll`, `sttalauncher.exe`). `N` wird gelöscht, `B` aus der Sicherung zurückgeholt (auch eigene Wrapper-Dateien des Spielers). Schriften, die ein altes Delta-Setup über 1.0 angelegt hat, bleiben: Die Engine nutzt sie.

## Spielstände

Die Engine speichert in den Spielordner, wenn er beschreibbar ist, sonst nach `%APPDATA%\restta\` (`choose_save_root`). Der Hook-Nachbau lief ohne Manifest: Unter `Program Files` liegen seine Spielstände in `%LOCALAPPDATA%\VirtualStore\...`, das die Engine mit Manifest nicht sieht. Beim ersten Start ohne `platoons/` im Benutzerordner kopiert sie sie dorthin (`take_virtual_store_saves`, `engine/app/front_end_host.cpp`); die Quelle bleibt.

Deinstallation: Spielstände und `restta.ini` bleiben, alles aus dem Manifest geht, die Sicherung kommt zurück.

Der Eintrag unter "Apps" und der Wert `Shortcut` gehören immer zum zuletzt installierten Ordner. Ein Setup mit `/noshortcut` in einen anderen Ordner entfernt den Wert, damit dessen Deinstallation die Verknüpfung der ersten Installation stehen lässt (`record_install`, RST-5265).

## Windows XP

Setup, Engine und Launcher sind gegen die Exporte von XP SP3 geprüft (`tools/xp_check.py`, auch in der CI). Die Engine braucht dafür `std::filesystem`-freien Code: dessen Importe gibt es unter XP nicht. Ein Spiellauf unter XP ist nicht belegt.

## Bauen

`uv run --no-project python -I tools/build_setup.py [--version x.y.z]`, Ergebnis `build/src/setup/Release/restta-setup.exe`. `src/setup/CMakeLists.txt` legt die Payload als Ressourcen in die Exe.

## Tests

- `test_patchcore` (ctest) und dieselben Fälle in `restta_tests` ("app: Installer der Engine"): frisch, Update über Hook-Nachbau und Community-Patch, Deinstallation byte-gleich, Annahme von 1.0, Ablehnung ohne Schrift, VirtualStore.
- 22.12.2026 an Kopien (Windows 11), Vergleich per SHA-256 über alle Dateien und Ordner:
  - Nvidia-Stand: Installation, dann über `restta-launcher.exe` und `StarshipTroopers.exe` vom Hauptmenü über Training in den Einsatz C1M1A. Nach der Deinstallation kam nur der beim Spielen gespeicherte `platoons/training.plt` hinzu.
  - 1.1: Installation und Deinstallation, byte-gleich.
  - 1.0: damals abgelehnt. Seit RST-5625 angenommen (`test_patchcore`); die Engine lief auf einer 1.0-Kopie ohne `Fonts_<sprache>.b2d` vom Hauptmenü bis in C1M1A.
  - Release 0.3.4 installiert, neues Setup darüber: `D3D.dll` wieder die des Spiels, Hook- und dgVoodoo-Dateien weg; nach der Deinstallation byte-gleich mit dem Stand vor 0.3.4.
