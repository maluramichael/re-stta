# Methodik: vom Reverse Engineering über den Referenz-Build zur eigenen Engine: Ziel, Werkzeuge, Reverse, Referenz-Build (1 bis 4)

Teil von [docs/methodik.md](../methodik.md).

## 1. Ziel und Ausgangslage

### Das Spiel und seine Stände

Starship Troopers: Terran Ascendancy ist ein PC-Spiel von Blue Tongue Software (Hasbro Interactive, 2000) für Windows (`README.md`). Es besteht aus einer Exe (`StarshipTroopers.exe`), einer eigenen Renderer-DLL (`D3D.dll`, Schnittstelle `SPPD_*`, Direct3D 7) und den Spieldateien. Es gibt drei Stände, die alle untersucht wurden:

| Stand | Datum | Rolle |
|---|---|---|
| `v1.0` | 13.10.2000 (CD) | Vergleich; enthält noch viele Menütexte als Literale |
| `v1.1` | 21.11.2000 (Patch) | Vergleich |
| `nvidia` | 29.10.2001 (Nvidia-Patch) | Hauptbasis: alle Namen und Doku zuerst hier |

Die Patches sind vollständige Neukompilate; Adressen unterscheiden sich zwischen den Ständen fast überall (`AGENTS.md`, Abschnitt "Versions of the original"). Die Exe liegt fest bei `0x400000`, die DLL bei `0x10000000`. Alle Adressen in diesem Dokument sind virtuelle Adressen des Nvidia-Stands.

### Ausgangslage

Vor diesem Projekt gab es einen inoffiziellen Patch (STTA Community Patch, eigenes Repo, in `README.md` verlinkt) mit sechs Ghidra-Projekten (drei Stände, je Exe und DLL) und Markdown-Notizen zu einzelnen Fehlern. Der erste Schritt war eine Bestandsaufnahme (`docs/start.md`, Commit `2f0581f`):

- In den sechs Ghidra-Projekten war kein einziges Symbol von Hand benannt. Erkenntnisse standen nur in der Doku des Patches.
- Die Exe hatte 19 belegte Namen (Einsprungpunkt und 18 Ressourcen) und 36 Funktionen, die Ghidras Function ID der MSVC-Laufzeit zuordnete; die DLL 89 belegte Namen (darunter 74 Exporte) und 30 Laufzeitfunktionen (`docs/start.md`, Tabelle "Was die Ghidra-Projekte hergeben").
- Laut der Recherche des Patches hatte vorher niemand das Spiel zurückentwickelt (`docs/start.md`, "Was fehlt").

### Was am Ende stehen soll

Ursprünglich zwei Ergebnisse (`docs/architektur.md`, "Ziel"):

1. Eine lauffähige Exe aus eigenem Code, die das Spiel mit den Dateien einer vorhandenen Installation startet. Ausgeliefert werden weder Spieldateien noch Original-Exe noch fremde DLLs; der Spieler bringt seine Installation mit.
2. Ein vollständig benanntes Ghidra-Projekt, das sich jederzeit per Skript aus dem Repo neu bauen lässt.

Am 30.11.2026 kam ein drittes Ziel dazu (`docs/engine.md`, Kopf): eine saubere Engine in modernem C++, eine einzige Exe ohne Code und Adressen aus dem Original, mit OpenGL statt Direct3D 7, lauffähig von Windows XP bis heute und später auch unter Linux und macOS.

### Zeitachse

| Abschnitt | erster Commit | letzter Commit |
|---|---|---|
| Bestandsaufnahme, Symbole, eigenes Ghidra-Projekt | `1485c34` (28.11.2026) | `2f0581f` (28.11.2026) |
| Referenz-Build der Exe mit Hooks | `e476b6f` (28.11.2026, erste 11 Funktionen) | `4b10619` (30.11.2026, Welle 26) |
| Referenz-Build der D3D.dll | `9ce29ab` (28.11.2026, eigene DLL) | `4e019c8` (30.11.2026, 573 von 575) |
| eigenes Image, Spiel ohne Original-Exe | `1b8c8bd` (30.11.2026, Plan) | `851f9d8` (30.11.2026) |
| eigene Engine (`engine/`, damals Branch `engine`) | `36261dd` (30.11.2026, Meilenstein 0) | `7de73f7` (2.12.2026, Vorbereitung Welle 4) |

## 2. Werkzeuge und Ablage

### Ghidra im Headless-Betrieb

Stand beim Referenz-Build. Seit dem 23.12.2026 (RST-5687) gibt es den Ordner `ghidra/` und das Projekt unter `work/ghidra/` nicht mehr: das Ghidra-Projekt liegt im privaten Repo `re-stta-ghidra`, die Funktionsliste schreibt `tools/inventory.py` (`docs/ghidra.md`).

Ghidra läuft nur über `analyzeHeadless`, angesteuert von Python-Skripten in `ghidra/`, die Java-Skripte im selben Ordner aufrufen. Das Ghidra-Projekt selbst liegt unter `work/ghidra/` und wird nie eingecheckt; eingecheckt sind nur die Skripte und die Symbollisten, aus denen es entsteht (Commits `8ca1a98`, `d1d2be7`).

| Skript | Aufgabe |
|---|---|
| `ghidra/export_symbols.py` mit `ExportSymbols.java` | Namen aus fremden Projekten read-only exportieren und nach Herkunft trennen |
| `ghidra/import_binary.py` | SHA256 der Exe und DLL prüfen, mit voller Analyse importieren, Symbole einspielen; mit `--symbols-only` nur Namen ins vorhandene Projekt |
| `ghidra/ImportSymbols.java` | Symbolimport headless; das mitgelieferte Importskript gibt es in Ghidra 12.1.4 nur noch als Jython-Erweiterung mit Dateidialog |
| `ghidra/CreateFunctions.java`, `ghidra/Disassemble.java` | Funktionen an bekannten Eingängen anlegen, ausgelassenen Code disassemblieren und dem Rumpf zuschlagen |
| `ghidra/dump.py` | Disassembly, Decompilat, Aufrufer und Aufgerufene einer Adresse ausgeben (read-only) |
| `ghidra/inventory.py` | Funktionsliste beider Module als CSV nach `progress/`, Rumpfbereiche für das Image |

### Symbolformat

Eine Zeile je Symbol: `Name 0xADRESSE f|l` (Funktion oder Stelle), nach Adresse sortiert, ohne Kommentare. Das ist genau das Format des Importskripts von Ghidra. Je Stand und Modul gibt es getrennte Dateien in `symbols/`:

- `<stand>-<modul>.txt`: belegt, also Namen aus der Datei selbst (Exporte, Einsprungpunkt, Ressourcen) und von Hand vergebene Namen.
- `<stand>-<modul>-fid.txt`: Laufzeitfunktionen, die Function ID per Hash erkannt hat. Ein starkes Indiz, aber kein Beleg aus der Datei, darum getrennt und als niedrigere Quelle importiert.
- `nvidia-StarshipTroopers-code.txt`: Namen aus dem Referenz-Build, geschrieben von `tools/progress.py` (4894 Zeilen am 2.12.2026, Zeilenzahl der Datei).
- `nvidia-StarshipTroopers-entries.txt`, `-disasm.txt`: Funktionsanfänge und Codestellen, die Ghidra selbst nicht gefunden hat (Abschnitt 4.6).

Grenzen des Formats: keine Leerzeichen in Namen, keine Namensräume. Ghidra-Standardnamen (`FUN_`, `DAT_`, `LAB_`) werden nie exportiert (`ghidra/export_symbols.py`, Test `ghidra/test_export_symbols.py`).

### Belegt und vermutet

Die wichtigste Regel des Projekts: Belegtes und Vermutetes stehen nie vermischt. Belegt heißt, die Aussage steht so im Maschinencode, in den Bytes einer Datei oder im Verhalten eines Laufs, mit Adresse oder Datei als Beleg. Vermutet heißt Deutung aus Namen, Zusammenhang oder Rechnung. Nur Belegtes kommt in `symbols/`. Die Spezifikationen der Engine übernehmen dieselbe Kennzeichnung (Kopf von `docs/engine/start-schleife.md` und `docs/engine/renderer.md`).

### Doku je Subsystem

Ergebnisse stehen als Markdown je Subsystem in `docs/` (zum Beispiel `docs/grundbibliothek.md`, `docs/start-und-schleife.md`, `docs/eingabe.md`, `docs/renderer.md`, `docs/formate.md`, `docs/locale.md`, `docs/objekte.md`, `docs/frame.md`), jede Aussage mit Adresse und Beleg, dazu ein Abschnitt "Offen". Die Doku ist deutsch, das README englisch.

### Fortschritt messen

`tools/progress.py` liest die Funktionsliste aus Ghidra (`progress/nvidia-StarshipTroopers-functions.csv`) und die Marker im Referenz-Build und schreibt daraus `docs/fortschritt.md`, den Verlauf `progress/verlauf.csv`, die Kurve `docs/fortschritt.svg` und den Statusblock des README. Ein `pre-push`-Hook in `.githooks/` lässt keinen Push mit veraltetem Stand durch (Commit `dbe4298`). So ist der Stand im öffentlichen Repo immer gemessen, nie von Hand eingetragen.

### Vorbilder und eine bewusste Nicht-Wahl

Gelesen, nicht kopiert (`docs/architektur.md`, "Vorbilder"):

| Projekt | übernommen |
|---|---|
| gta-reversed (GTA San Andreas) | DLL in der Original-Exe, Hooks je Modul, umschaltbar |
| isledecomp/reccmp (LEGO Island) | Annotationssyntax `// FUNCTION: STTA 0x...` |
| OpenRCT2 (Anfang 2014) | Zugriff auf Original-Globals über Adresse, bis das Subsystem portiert ist |
| OpenBarnyard, OpenJPOG (ebenfalls Blue Tongue) | Fortschritt aus einer Ghidra-Funktionsliste gegen Marker im Code |

Nicht gewählt wurde ein Matching-Decomp, also ein byte-gleiches Rekompilat mit dem Original-Compiler (MSVC 6). Das wäre genauer, aber um ein Vielfaches teurer und für das Ziel nicht nötig (`docs/architektur.md`, "Weg").

## 3. Phase 1: Reverse Engineering

In diesem Projekt sind Reverse Engineering und Referenz-Build keine getrennten Zeitabschnitte. Jede Funktion wird gelesen, verstanden und sofort umgesetzt; der Referenz-Build ist die Probe aufs Verständnis, und seine Namen gehen zurück nach Ghidra. Was hier als Phase 1 steht, ist der Teil, der vor dem ersten C++-Ersatz liegt und bei jeder Funktion wiederkehrt.

### Einstieg

1. Bestandsaufnahme aus vorhandenem Material (`docs/start.md`): was schon benannt ist, welche Stellen fremde Doku mit Code oder Messung belegt (Kandidaten für die ersten eigenen Namen), welche Subsysteme völlig offen sind.
2. Die Schnittstelle zwischen Exe und Renderer-DLL war der einzige Teil mit Namen: Die Exe holt die `SPPD_*`-Funktionen der DLL über eine Tabelle, die statische Importtabelle nennt nur eine davon (`docs/renderer.md`, "Treiber-Architektur"). Daraus folgte früh, dass sich die DLL über ihre Exporte allein ersetzen lässt.
3. Einstiegspunkte mit sichtbarer Wirkung zuerst: Hauptprogramm und Startschalter, Fenster, Hauptschleife, Logger, Allokator, INI-Leser (`docs/grundbibliothek.md`, `docs/start-und-schleife.md`, Commits `293d684` bis `278e6f5`). Wer Logger und Allokator kennt, kann den Rest leichter benennen (`docs/start.md`, "Was fehlt").

### Lesen

Für jede Funktion: `ghidra/dump.py callees:0xADRESSE` gibt Disassembly, Decompilat, Aufrufer und Aufgerufene aus. Das Decompilat dient der Orientierung; maßgeblich ist die Disassembly. Beispiele, wo das Decompilat in die Irre führt, stehen in `docs/frame.md` ("Blätter in Wellen"): Rückgabe ist, was beim `RET` in EAX oder ST0 steht, auch wo Ghidra `void` zeigt.

### Messen statt raten

Wo der Code allein nicht reicht, wird zur Laufzeit gemessen. Beispiel: Direct3D 7 stellt die x87-FPU des Hauptthreads auf 24 Bit Mantisse; per Trace im Spiel gemessen (Steuerwort `0x007f`), danach rechnet jeder C++-Ersatz in `float`, weil Werte in `double` abwichen (`docs/architektur.md`, "Regeln für C++-Fassungen"; `docs/frame.md`, "FPU-Steuerwort").

## 4. Phase 2: Referenz-Build in einer DLL mit Hooks

### 4.1 Prinzip

Die Original-Exe hat keine Relocations und muss bei `0x400000` liegen. Darum läuft der eigene Code zunächst im Prozess der Original-Exe (`docs/architektur.md`, "Weg"):

- Ein Starter (`src/launcher`, `stta.exe`) startet die Original-Exe angehalten und biegt den Einsprungpunkt auf einen Stub um, der die Referenz-Build-DLL lädt, die Originalbytes zurückschreibt und weiterspringt. Zu diesem Zeitpunkt hat der Windows-Lader alle Importe aufgelöst, Spielcode lief noch nicht.
- Die Referenz-Build-DLL (`src/re`, `stta-re.dll`) ersetzt Originalfunktionen per 5-Byte-`JMP` auf den C++-Ersatz (`RE_HOOK`), aber nur, wenn die erwarteten Bytes am Original stimmen.
- C++-Fassungen rufen noch nicht umgesetzte Originalfunktionen über `re::orig<Signatur>(adresse)` und lesen Globals über `re::global<Typ>(adresse)`. So lässt sich jede Funktion einzeln ersetzen, in beliebiger Reihenfolge.
- Gegenprobe: Ein Schalter (`STTA_RE_OFF=all` oder eine Liste von Namen) lässt das Original laufen. Jede Änderung wird im echten Spiel gegen das Original verglichen.

Die erste Fassung ersetzte 11 Funktionen (Commit `e476b6f`; erste Zeile in `progress/verlauf.csv`: 28.11.2026 20:01, 11 von 3438 Funktionen).

### 4.2 Rezept je Funktion

1. Auswahl: Blätter zuerst, also Funktionen ohne noch nicht umgesetzte Aufrufe. `tools/progress.py --blaetter N` listet sie (Commit `ab5ad57`).
2. Lesen mit `ghidra/dump.py`.
3. Schreiben in `src/re/game/<subsystem>.cpp`: Marker `// FUNCTION: STTA 0xADRESSE` über der Funktion (reccmp-Syntax), dieselbe Aufrufkonvention wie das Original, darunter `RE_HOOK(0xADRESSE, name, "erste Bytes")`.
4. Prüfen: Build, Unit-Tests (`tests/`), Spiellauf über ein Testskript (`tools/run.py`: Start im Hintergrund ohne Fokus, Screenshots, Logs), Log zeigt "ersetzt", Gegenprobe mit ausgeschaltetem C++-Ersatz. Reine Rechenlogik liegt in Headern und wird einzeln getestet.
5. Abschließen: `tools/progress.py`, Namen zurück nach Ghidra (`ghidra/import_binary.py --symbols-only`), Subsystem-Doku ergänzen, Commit.

Regeln dafür (`docs/architektur.md`, "Regeln für C++-Fassungen"): Aufrufkonvention aus der Disassembly ablesen (`ret` gegen `ret N`, `ecx` als `this`); Speicher und Dateien, die das Original freigibt, über die Allokatoren und die Laufzeit der Exe holen, solange gemischt wird; Strukturen mit `static_assert` auf die Größe; bewusste Abweichungen als `ABWEICHUNG` markieren. `tools/progress.py --check` prüft Marker und Hook gegeneinander, `tools/check_hooks.py` die erwarteten Bytes jedes Hooks gegen die Exe, ohne das Spiel zu starten.

### 4.3 Skalierung in Wellen

Ab der vierten Runde wurden Funktionen in Wellen nach Größe umgesetzt, von 28 Byte aufwärts bis zu den größten (`docs/frame.md`, Tabelle "Blätter in Wellen", Wellen 4 bis 22). Damit mehrere Schreiber parallel arbeiten können, ohne sich in die Quere zu kommen, liegen die C++-Fassungen nach Adressblock: `text_XX.cpp` enthält die Funktionen von `0xXX0000` bis `0xXXffff`. Die Übersetzungseinheiten des Originals liegen im Codeabschnitt zusammenhängend, ein 64-KB-Block fasst also benachbarte Quelldateien zusammen. Fällt ein Block auf zwei Schreiber, bekommt der zweite eine eigene Datei. Geprüft wurde zentral nach jeder Welle: Build, Tests, `check_hooks.py`, Missionslauf und Gegenprobe mit der ganzen Welle ausgeschaltet.

Ab Welle 18 sind große Funktionen mit viel x87-Gleitkomma naked asm, Befehl für Befehl aus dem Listing übersetzt und nach dem Übersetzen per `dumpbin` gegen die Exe verglichen. Erlaubt sind nur Abweichungen in der Kodierung (Präfixe, Sprunglängen bei gleichem Ziel); wo der Compiler einen Befehl anders kodiert, stehen die Originalbytes per `_emit` (`docs/frame.md`, "Blätter in Wellen").

Verlauf laut `progress/verlauf.csv` (Funktionen umgesetzt von Funktionen gesamt):

| Zeitpunkt | Stand |
|---|---|
| 28.11.2026 20:01 | 11 von 3438 |
| 29.11.2026 00:14 | 421 von 3439 |
| 29.11.2026 21:49 | 2804 von 3439 |
| 30.11.2026 05:13 | 3439 von 3439 |
| 30.11.2026 06:07 | 3439 von 3908 (Nenner korrigiert, Abschnitt 4.6) |
| 30.11.2026 08:39 | 3940 von 3940, 1364327 von 1364327 Byte |

Die D3D.dll folgte demselben Muster in eigenen Wellen (Commits `53c7a02` bis `04c2247`, Wellen D1 bis D5, zuletzt 507 von 575 Funktionen), danach Startcode, Heap und SEH der DLL (Commit `4e019c8`, 573 von 575; `docs/fortschritt.md`).

### 4.4 Prüfwerkzeuge

- Gegenprobe mit ausgeschalteten C++-Fassungen, einzeln, je Welle oder alle.
- Halbierung der Abschaltliste, wenn ein Fehler erst im Spiel sichtbar wird. So wurde eine Zugriffsverletzung beim Missionsstart auf eine Funktion zurückgeführt, die einen überschriebenen Stapelplatz des Originals falsch nachbildete (`docs/frame.md`, `tess_link_create_53e5f0`).
- Lesen gegen Lesen: In späteren Wellen fielen beim erneuten Lesen der Disassembly Fehler früherer C++-Fassungen auf, etwa eine falsche Aufrufkonvention (`__cdecl` statt `__stdcall`), die bei jedem DirectInput-Fehler den Stapel um 12 Byte verschoben hätte (`docs/frame.md`, `dx_error_string_55a9e0`).
- Giftlauf: `STTA_RE_POISON` füllt nach dem Setzen der Hooks jeden Rumpf einer ersetzten Funktion mit `0xCC`. Läuft dann noch Originalcode, hält das Spiel an genau dieser Adresse. Missionslauf damit: 3946 Bereiche, 1341292 Byte vergiftet, Trainingseinsatz erreicht wie ohne (`docs/frame.md`, "Welle 26"; Commit `5c50aa8`).
- Statische Suchen nach Sprüngen, Zeigern und Direktwerten, die mitten in Rümpfe zeigen (`docs/frame.md`, "Welle 25" und "Welle 26").

Grenze aller Spieltests: Der Missionslauf deckt Hauptmenü, Training und die ersten Sekunden eines Einsatzes ab. Funktionen aus Kampagnenmissionen, Ausnahme- und Fehlerpfade belegen nur der Bytevergleich und die statischen Prüfungen (`docs/frame.md`, "Welle 23" und "Welle 24").

### 4.5 Was im Prozess blieb

Bis Welle 22 blieben 57 Funktionen bewusst Original: Startcode, SEH, `_chkstk`, Heap und ein 3-Byte-Fragment. Sie ließen sich erst ersetzen, als der Starter alle Hooks setzte, bevor irgendein Startcode der Exe lief; dann wurden 56 davon naked asm 1:1, das Fragment ruft sein einziger, umgesetzter Aufrufer direkt im Referenz-Build auf (`docs/frame.md`, "Welle X"; Commits `7307c0d`, `cec6197`). Einzelne Stücke unter 5 Byte, die kein `JMP` ersetzen kann, laufen über umgebogene Zeiger in Datentabellen (`RE_REDIRECT`, `docs/frame.md`, "Welle 25"; Commit `393d2c7`).

### 4.6 Die Lücke in der Funktionsliste

Am 30.11.2026 um 05:13 meldete der Verlauf 3439 von 3439 Funktionen (`progress/verlauf.csv`). Das war falsch: Die 3439 Funktionen deckten nur 818886 von 1420460 Byte des Codeabschnitts ab. Eine Bestandsaufnahme fand 469 weitere Funktionen mit rund 546 KB, die Ghidra nie angelegt hatte, weil sie nur als Direktwert im Code vorkommen: Rückrufe für Tabellen und Listen, Dialogprozeduren, Teile der Laufzeitbibliothek. Sie liefen die ganze Zeit im Original, aufgerufen aus umgesetztem Code (`docs/frame.md`, Nachtrag zu "Welle X"; Commit `fbabb17`). Ihre Anfänge stehen jetzt in `symbols/nvidia-StarshipTroopers-entries.txt`, und `ghidra/CreateFunctions.java` legt sie beim Import an. Danach suchten Welle 25 und 26 gezielt nach Code außerhalb jedes Rumpfs, nach Zeigern mitten in Rümpfe und nach SEH-Tabellen, bis keine Lücke mehr blieb (`docs/frame.md`, "Welle 26").

### 4.7 Eigenes Image: das Spiel ohne Original-Exe

Auch mit allen Funktionen ersetzt lief das Spiel im Prozess der Original-Exe. Der Referenz-Build setzt das Adresslayout des Originals voraus: 13132 verschiedene absolute Adressen im naked asm, 1136 `re::global`, 1401 `re::orig`, Aufrufe über die Importtabelle, Vtables und Funktionszeiger in den Daten (`docs/architektur.md`, "Feste Bedingung"). Darum baut der Starter selbst ein Image an der Originaladresse (`docs/architektur.md`, Schritte 1 bis 6):

- Bereich `0x400000` bis `0x871000` reservieren, bevor etwas anderes ihn belegt. Vorher gemessen mit einer Probe: 20 von 20 Durchgängen auf dem Entwicklungsrechner (Windows 11), später ebenso unter Windows XP SP3 (`docs/architektur.md`, Schritt 3 und 4; Commits `c334f7d`, `264a788`).
- Daten und Ressourcen kommen aus der Installation des Spielers, nicht aus dem Repo: Ein Einrichtungsschritt (`stta.exe --make-image`) liest die Nvidia-Exe (SHA256-Prüfung), füllt die Rümpfe aller 3940 ersetzten Funktionen mit `0xCC` (1364327 Byte) und legt das Ergebnis als `stta-image.bin` in den Spielordner. Grund: Das Repo ist öffentlich, und die gebaute Exe soll weitergebbar sein (`docs/architektur.md`, "Woher die Startwerte kommen").
- Die 175 Importe aus 11 DLLs löst der Starter selbst auf (`docs/architektur.md`, "Feste Bedingung").
- Ergebnis: Trainingseinsatz in einem Spielordner ohne Original-Exe (Commits `b8a3146`, `ae0b956`); Image-Betrieb ist seit Commit `023b948` Standard, mit Rückfall auf den Hook-Betrieb, wenn das Image vor dem ersten Spielcode scheitert.
- Strengster Beweis: Ein Testschalter füllt den ganzen Codeabschnitt im Image mit `0xCC`, auch Lücken und Tabellen. Das Spiel läuft damit bis in den Trainingseinsatz (Commit `7a2c78b`). Dafür mussten Sprungtabellen und zwei DirectInput-Datenformate, die im Original im Codeabschnitt liegen, als eigene Daten umgesetzt werden (`docs/architektur.md`, Schritt 5).

Eine Falle aus diesem Schritt: Ein Manifest im Starter schaltete die Registry-Virtualisierung von Windows ab; das Spiel öffnet einen Registry-Schlüssel unter HKLM mit Schreibrechten, scheiterte und brach ab (`docs/architektur.md`, Schritt 4).

### 4.8 Die Renderer-DLL

Eine eigene `D3D.dll` mit allen 74 Exporten des Originals, gleiche Namen und Ordinalzahlen; drei Exporte umgesetzt, die übrigen als Sprung-Thunks in die umbenannte Original-DLL (Commit `9ce29ab`, `docs/renderer.md`, "Eigene D3D.dll"). Innerhalb der Original-DLL werden Funktionen per `D3D_HOOK` ersetzt, relativ zur Ladeadresse, weil die DLL unter einem DirectDraw-Wrapper verschoben geladen wird (`docs/renderer.md`, "C++-Fassungen in der Original-DLL"). Wie bei der Exe gibt es ein eigenes Image (`stta-d3d-image.bin`, Commit `6cc106d`); seitdem lädt das Spiel die Original-DLL nicht mehr.

### 4.9 Auslieferung

Ein Setup (`src/setup`, `docs/installer.md`) bringt eine CD-Installation auf den Nvidia-Stand, sichert jede ersetzte Datei, legt die Images an und stellt bei der Deinstallation alle Originaldateien wieder her. Alle Dateien laden unter Windows XP SP3: Zehn Funktionen der statischen C-Laufzeit gibt es erst ab Vista, eigene Thunks ersetzen sie dort; `tools/xp_check.py` vergleicht jeden Import mit den Exporten von XP SP3 (`docs/installer.md`, "Windows XP"). Laut `docs/renderer.md` (Abschnitte "C++-Fassungen in der Original-DLL" und "Menü ohne Strecken") erreichte das Spiel auf dem XP-Testrechner im Image-Betrieb den Einsatz und endete sauber; `docs/installer.md` und `docs/architektur.md` Schritt 4 führen den vollen XP-Lauf noch als offen.

### 4.10 Warum der Referenz-Build nicht das Ende ist

Der Referenz-Build läuft ohne Originalcode, bleibt aber an das Original gebunden: an dessen Adresslayout (Abschnitt 4.7), an die Daten aus dem Image der Installation, an Direct3D 7 und DirectDraw (unter Windows 10 und 11 braucht das Spiel einen DirectDraw-Wrapper, `README.md`) und an x86 unter Windows. Lesbar ist er nur teilweise: große Teile sind naked asm. Er ist darum die Referenz für Verhalten und Formate, nicht die Grundlage des Neubaus (`docs/engine.md`, Kopf).
