# Methodik: vom Reverse Engineering über den Referenz-Build zur eigenen Engine: Eigene Engine, Lehren, Anleitung (5 bis 9)

Teil von [docs/methodik.md](../methodik.md).

## 5. Phase 3: eigene Engine

### 5.1 Entscheidungen zum Neubau

Entscheidungen des Projektinhabers vom 30.11.2026 (`docs/engine.md`, Kopf): Neubau von Grund auf in modernem C++, eigener Branch `engine` (seit 4.12.2026 auf `master`, den Branch gibt es nicht mehr). Eine Exe, die man in den Ordner einer Installation legt. OpenGL, lauffähig auch unter Windows XP, kein Image, keine Hooks, kein Code aus Original-Exe oder -DLL, kein Rückfallweg. Dazu Multiplattform (Linux, macOS) und Bau mit vielen parallelen Agenten.

Aus dem Referenz-Build wird nichts kopiert, was an Adressen hängt: keine Zugriffe über Offsets, kein naked asm, kein `re::orig` oder `re::global`. Jede Struktur bekommt Namen und, wo ein Dateiformat sie vorgibt, ein `static_assert` auf die Größe (`docs/engine.md`, Kopf).

OpenGL 2.1 mit GLSL 1.20 ist der gemeinsame Nenner: Der XP-Testrechner (GeForce 7800 GTX) meldet 2.1.2, macOS bietet im Legacy-Kontext 2.1 (`docs/engine.md`, "Plattformen und OpenGL").

### 5.2 Meilensteine

| Nr | Inhalt | fertig, wenn |
|---|---|---|
| 0 | Gerüst: Fenster, OpenGL-Kontext, Hauptschleife, Log | läuft unter Windows 11 und XP |
| 1 | Dateien, Locale-Texte, Text-Tabellen, Spielstand | Tests gegen die Installation |
| 2 | Grafik-Grundlage, 2D, Schrift | Hauptmenü-Hintergrund und Schrift sichtbar |
| 3 | Oberfläche, Menüs, Maus und Tastatur | durch die Menüs bis zur Missionsauswahl |
| 4 | Ton | Menümusik spielt |
| 5 | Welt: Terrain, Objekte, Modelle, Kamera | Trainingskarte sichtbar und begehbar |
| 6 | Spiel: Einheiten, Befehle, KI, Missionsskripte | Trainingseinsatz spielbar |
| 7 | Rest: alle Einsätze, Spielstände, Videos | Kampagne spielbar |
| 8 | Merge auf `master` | Exe ersetzt Starter und Referenz-Build |
| 9 | dieses Dokument | `docs/methodik.md` |

Quelle: `docs/engine.md`, "Meilensteine" (gekürzt). Reihenfolge innerhalb eines Meilensteins: erst Format und Verhalten aus Docs und Referenz-Build belegen, dann die saubere Fassung schreiben, dann gegen das laufende Original vergleichen.

### 5.3 Ablauf in Schritten

Der Bau folgt einem festen Wechsel aus seriellen und parallelen Schritten (`docs/engine.md`, "Arbeit mit vielen Agents"; `docs/engine/architektur.md`, Abschnitt 14):

1. Grundlage (Welle 1, ein Agent): Gerüst, Plattformschicht, Dateischicht, Leser, Log, Mathematik, Testrahmen, CMake für alle Plattformen (Commits `36261dd`, `cd82c78`; `docs/engine.md`, "Grundlage").
2. Spezifikationen je Subsystem (Abschnitt 5.4).
3. Architektur-Schritt (ein Agent): Modulkarte, Regeln, gemeinsame Header einfrieren, Widersprüche der Spezifikationen auflösen, Aufträge schreiben (Abschnitt 5.5).
4. Welle paralleler Agenten, je Paket ein Agent mit eigenen Dateien (Abschnitt 5.6).
5. Integration durch einen Agenten (Abschnitt 5.7).
6. Nächster Architektur-Schritt: Befunde der Welle eintragen, Nahtstellen schließen, nächste Welle planen. Dann weiter mit 4.

Bisher: Welle 2 mit 16 Paketen (Commit `d292aed`), Welle 3 mit 14 Paketen (Commit `20c5cac`), Welle 4 mit 10 Paketen in Arbeit (Vorbereitung Commits `9ef4b12`, `7de73f7`; `docs/engine.md`).

### 5.4 Spezifikationen aus Docs und Referenz-Build

Vor der ersten Welle entstand je Subsystem eine Spezifikation in `docs/engine/`: zehn Dateien (Start und Schleife, Dateien und Formate, Grafik-Assets, Renderer, Oberfläche, Eingabe, Ton und Video, Welt und Terrain, Objekte und Einheiten, KI und Missionen; Tabelle am Kopf von `docs/engine/architektur.md`, Commit `cd82c78`). Jede hat dieselbe Gliederung (zum Beispiel `docs/engine/start-schleife.md`): Zweck und Grenzen, beteiligte Dateien und Formate, Verhalten des Originals mit Adressen, Vorschlag für die saubere Umsetzung, Testideen, Arbeitspakete, offene Fragen. Grundlage sind die Subsystem-Docs aus Phase 1 und 2 und der Referenz-Build selbst, dessen Code jedes Verhalten genau zeigt.

Spezifikationen werden während einer Welle nicht geändert, weil mehrere Pakete sich eine Datei teilen. Was ein Paket am Original nachmisst und was der Spezifikation widerspricht, steht in seinem Bericht; der nächste Architektur-Schritt trägt es in `docs/engine/architektur.md` Abschnitt 16 ein, der vor dem Text der Spezifikationen gilt (`docs/engine/architektur.md`, Abschnitt 11). Abschnitt 16 hat nach zwei Wellen 71 Tabellenzeilen solcher Korrekturen (gezählt am 2.12.2026); Beispiele: ein Feld ist 0x104 statt 0x108 Byte groß, eine Bitmaske hat 16 statt 12 Bit, ein vermuteter Überlauf ist ein Bitmuster.

### 5.5 Architektur-Schritt mit eingefrorenen Headern

`docs/engine/architektur.md` legt fest, was die Spezifikationen offen lassen oder verschieden beantworten:

- Modulkarte (Abschnitt 2): Verzeichnis gleich Modul, Abhängigkeiten nur von unten nach oben (`platform` < `core` < `data` < ... < `ui` < `app`). Braucht ein Modul etwas von einem höheren, definiert es eine Schnittstelle bei sich, das höhere setzt sie um.
- Ablauf eines Ticks und eines Bildes (Abschnitt 3), Besitz von Zustand (Abschnitt 6: keine globalen Variablen außer dem Log), Namensregeln (Abschnitt 8), Fehlerbehandlung (Abschnitt 9: keine Ausnahmen, Parser liefern `Result<T>` und sammeln `Diagnostics`).
- Auflösung der Widersprüche (Abschnitt 12): Drei Spezifikationen schlugen je einen eigenen INI-Leser vor, drei einen eigenen POW-Leser; entschieden wurde je einer. Grundsatz "jedes Format genau ein Leser" (Abschnitt 1).
- Gemeinsame Header (Abschnitt 7): Ihre öffentliche Schnittstelle ist eingefroren. Das umsetzende Paket schreibt die `.cpp`, darf Privates ändern und Funktionen ergänzen, aber keine Signatur ändern. `engine/tests/test_schnittstellen.cpp` übersetzt alle diese Header in jedem Build.
- Markierungen im Code: `// ABWEICHUNG:` für bewusst Anderes (Abstürze und fehlende Prüfungen des Originals werden behoben), `// ORIGINAL:` für absichtlich nachgebildete Eigenheiten, mit Test (Abschnitt 1 und 8).

Zeit als Beispiel für eine Architektur-Entscheidung (Abschnitt 4): Das Original hat keine feste Rate, die Welt läuft mit `ms / 30` je Bild. Die Engine tickt fest mit 30 Hz und einem Zeitfaktor von 1,111, damit die Welt gleich schnell läuft, und interpoliert beim Zeichnen zwischen den Ticks. Begründet ist das mit Wiederholbarkeit der Tests und gleicher Weltgeschwindigkeit; dass das Original auf etwa 30 Bilder abgestimmt war, ist vermutet.

### 5.6 Wellen paralleler Agenten

Regeln, die sich bis Welle 4 herausgebildet haben (`docs/engine/architektur.md`, Abschnitte 7, 11, 14):

- Ein Paket hat eine Dateiliste, die sich mit keinem anderen Paket derselben Welle überschneidet. Es hängt nur von der Grundlage, den eingefrorenen Headern und Paketen früherer Wellen ab.
- Jeder Agent bekommt einen vollständigen Auftrag als Text (Dateien, Inhalt, Abnahme, Regeln), gesammelt in einer Auftragsdatei je Welle, die nicht im Repo liegt.
- `engine/CMakeLists.txt` sammelt Quellen je Modulordner selbst ein; kein Paket ändert CMake. Mit `-DRESTTA_ONLY="<regex>;..."` baut ein Paket nur die Grundlage und die passenden Dateien. So stören halbfertige Dateien paralleler Pakete nicht (geprüft mit einer absichtlich kaputten Datei, Abschnitt 11).
- Jedes Paket baut in einem eigenen Build-Ordner und löscht genau diesen am Ende.
- Vor der Welle baut der Architektur-Schritt jeden Filterausdruck einmal trocken mit den vorhandenen Dateien und prüft maschinell, dass kein Ausdruck eine Datei eines anderen Pakets trifft (vor Welle 4: 9 von 9 ohne Warnung, `docs/engine.md`, Abschnitt "Vorbereitung Welle 4", Prüfung vom 2.12.).
- Attrappen statt Nachbarpakete: Braucht ein Paket etwas, das ein paralleles Paket gerade schreibt, hängt es nur an abstrakten Schnittstellen, reinen Daten, inline-Funktionen oder übergebenen `std::span`/`std::function` und testet gegen eine Attrappe in seiner Testdatei. Weil bei der Integration alle Tests in einer Exe landen, darf eine Attrappe kein Symbol eines eingefrorenen Headers definieren (Abschnitt 7, seit Welle 4; Commits `3365cdd`, `9ef4b12`).
- Änderungswünsche an eingefrorene Header, an Spezifikationen und an fremde Dateien stehen im Bericht des Pakets, nicht im Code.

### 5.7 Integration durch einen Agenten

Ein einzelner Agent führt die Pakete zusammen: voller Build ohne Filter, alle Tests mit und ohne Spieldaten, alle Testwerkzeuge, XP-Prüfung der Exes, Lauf der Exe. Er behebt Brüche, gleicht die geänderten Dateien mit den Dateilisten der Pakete ab und trägt Befunde und offene Punkte in `docs/engine.md` ein (Abschnitte "Prüfung der Integration", "Behobene Brüche", "Offen nach Welle 2" und "Offen nach Welle 3").

| Welle | Pakete | Brüche bei der Integration | `restta_tests` mit Spieldaten |
|---|---|---|---|
| 2 | 16 | 1: Warnung `-Warray-bounds` unter g++ mit `-O2`, die das Paket mit reiner Syntaxprüfung nicht sah | 336 ok, 0 Fehler |
| 3 | 14 | 1: eine Konstante in zwei Headern definiert | 655 ok, 0 Fehler |
| Vorbereitung 4 | (Architektur-Schritt) | | 663 ok, 0 Fehler |

Quelle: `docs/engine.md`, Abschnitte "Welle 2", "Welle 3" und "Vorbereitung Welle 4".

### 5.8 Exe-Tabellen statt Lesen der Original-Exe

Manche Daten stehen nur in der Exe, nicht in den Spieldateien: Typkatalog, Ton-, Video- und Leveltabellen, Cursortabelle, Stufen und Ränge. Entscheidung des Projektinhabers (`docs/engine/architektur.md`, Entscheidung 13.1 und Abschnitt 15): eigene kleine Tabellen im Repo mit Quellenadresse, statt zur Laufzeit die Original-Exe zu lesen. Regeln:

- Nur Zahlen, Pfade, Dateinamen und interne Bezeichner. Texte, die der Spieler liest, stehen nie in der Tabelle; dort steht die Zeilennummer der Locale-Datei, der Text kommt zur Laufzeit aus der Installation.
- Der Kopf jeder Tabelle nennt Stand, Startadresse, Zahl und Größe der Einträge, Feldaufbau und die lesende Funktion. Unbelegte Felder heißen nach Offset.
- Ein Datentest vergleicht jeden Eintrag mit der Exe der Installation (`engine/tests/exe_image.h`) und überspringt sich, wenn die Exe nicht der Nvidia-Stand ist (PE-Zeitstempel).
- Die Engine selbst braucht die Original-Exe nie.

### 5.9 Tests gegen die Installation und gegen die Exe

Spieldateien liegen nie im Repo. Datentests lesen aus dem Ordner, den die Umgebungsvariable `RESTTA_DATA` nennt, und überspringen sich ohne ihn (`docs/engine.md`, "Regeln"). Damit wird jeder Leser gegen alle Dateien einer echten Installation geprüft, Beispiele aus `docs/engine.md` ("Welle 2", "Welle 3"):

- alle 5558 Bilder (PPM), alle 1050 WAV-Dateien bitgleich zum Windows-Dekoder (ACM), 322 von 322 Modelldateien, alle 25 Kartendateien;
- Differenztests gegen Bibliotheken, die das Original nutzt: der INI-Leser gegen `GetPrivateProfileStringA` (95 Dateien, 62445 Vergleiche, 0 Abweichungen), der Zahlenleser gegen `sscanf` der alten C-Laufzeit;
- ein Hauptmenü, aus den Spieldateien zusammengesetzt, gegen einen Screenshot des Originals (mittlere Abweichung 0,28 je Kanal);
- Testwerkzeuge mit Pixelprüfungen für den GL-Teil (`restta_gltest` 274 Prüfungen, `restta_scenetest` 1234, `restta_texview` 2244).

Die Pakete starten das Original-Spiel nicht (`docs/engine.md`, "Offen nach Welle 3": Start des Originals verboten). Verglichen wird mit dem, was Docs und Referenz-Build belegen, mit den Bibliotheken, die das Original aufruft, und mit Screenshots aus Läufen des Originalcodes: Die Gegenprobe des Referenz-Builds mit allen C++-Fassungen aus lässt das Original laufen, und ein solcher Screenshot des Hauptmenüs ist die Vorlage für den Pixelvergleich (`docs/engine.md`, Ergebnis von `w3-b2d` und Abnahme von `w4-canvas`). Das ist mit "gegen das laufende Original vergleichen" in Abschnitt 5.2 gemeint.

### 5.10 Entscheidungen des Projektinhabers

Offene Fragen sammelt der Architektur-Schritt und legt sie dem Projektinhaber vor (`docs/engine/architektur.md`, Abschnitt 13). Entscheidungen 1 bis 5 stammen vom Projektinhaber (Exe-Tabellen, Zwischenbilder, Videos erst mit eigenem Indeo-5-Dekoder in Meilenstein 7, Einstellungsdatei, Umgang mit Fehlern des Originals). Entscheidungen 6 bis 8 hat der Orchestrator gesetzt, damit Welle 4 bauen kann; sie sind als unbestätigt gekennzeichnet und gelten, bis der Projektinhaber anders entscheidet. Diese Trennung ist dieselbe wie zwischen belegt und vermutet.

## 6. Was sich bewährt hat und was nicht

### Bewährt

- Belegt und vermutet strikt trennen, in Symbolen, Docs, Spezifikationen und Code-Kommentaren. Die Korrekturen in `docs/engine/architektur.md` Abschnitt 16 zeigen, wie viele Annahmen erst beim Nachmessen fielen.
- Funktion für Funktion im laufenden Spiel ersetzen, mit Gegenprobe. Nach jeder Welle, die einen Spieltest zuließ, erreichte das Spiel den Trainingseinsatz, und Fehler, die erst im Spiel auftraten, ließen sich per Halbierung der Abschaltliste finden (`docs/frame.md`, "Blätter in Wellen" bis "Welle 26").
- Fortschritt messen statt schätzen: aus Funktionsliste und Markern, mit Hook gegen veraltete Zahlen (`tools/progress.py`, Commit `dbe4298`).
- Naked asm mit Befehlsvergleich für Code, den kein Compiler gleich erzeugt (x87, Startcode, SEH), statt ihn per Hand in C++ zu übersetzen (`docs/frame.md`, "Welle X").
- Giftlauf und vollständiges Löschen des Codeabschnitts als harte Prüfung, dass kein Originalcode mehr läuft (Commits `5c50aa8`, `7a2c78b`).
- Daten aus der Installation des Spielers statt aus dem Repo (Image, Exe-Tabellen nur mit Zahlen und Namen).
- Eingefrorene Header, getrennte Dateilisten und Filter-Build: Brüche bei der Integration gab es in Welle 2 und 3 je einen (`docs/engine.md`, "Behobene Brüche").
- Differenztests gegen die Bibliotheken des Originals und Datentests gegen eine vollständige Installation.
- Befunde der Pakete sammeln und erst im nächsten Architektur-Schritt in die Spezifikation übernehmen; so arbeiten parallele Pakete nie gegen eine sich ändernde Vorgabe.

### Nicht bewährt oder erst nach einem Fehler geregelt

- Die Funktionsliste der Analyse für vollständig halten. 100 % der bekannten Funktionen waren 818886 von 1420460 Byte des Codeabschnitts (`docs/frame.md`, Nachtrag zu "Welle X"). Erst eine Suche nach Rückrufen, Zeigern und Lücken ergab den echten Nenner.
- Spieltests bei gesperrtem Bildschirm: Das Spiel legt sein Fenster an, kann es aber nie zeigen; mehrere Wellen hatten darum nur Build und statische Prüfungen (`docs/frame.md`, Tabelle "Blätter in Wellen", Wellen 10 bis 22).
- Ein Manifest im Starter, das die Registry-Virtualisierung abschaltete (Abschnitt 4.7).
- Build-Ordner ohne feste Regel: Welle 2 baute neben `build/`, in Welle 3 löschten die Pakete ihre Ordner entgegen der damaligen Regel selbst; seit Welle 4 gilt eine Regel (`docs/engine/architektur.md`, Abschnitt 11).
- Aufräumen per Muster: Ein Paket löschte alle Python-Dateien im Wurzelordner seines Temp-Ordners, womöglich auch fremde (`docs/engine.md`, "Offen nach Welle 3"). Seitdem: nur eigene Dateien, mit vollem Pfad.
- Prüfungen, die nicht wie der echte Build laufen: Eine Warnung entsteht unter g++ erst beim Optimieren, das Paket hatte nur die Syntax geprüft (`docs/engine.md`, Welle 2).
- Unvollständige Filterausdrücke: Ein Paket brauchte eine Datei mehr, als sein Ausdruck enthielt (`docs/engine/architektur.md`, Abschnitt 11, Korrektur zu Welle 3). Seitdem baut der Architektur-Schritt jeden Ausdruck vorher trocken.
- Tests in Unterordnern: CMake sammelt Tests nicht rekursiv, ein Unterordner würde still nicht gebaut (`docs/engine/architektur.md`, Abschnitt 11).
- Doppelte Leser und Listen trotz Regel: zwei Leser derselben Zeile im Spielstand, zwei Videolisten. Beides fiel erst bei der Integration auf und wurde im nächsten Architektur-Schritt geschlossen (`docs/engine.md`, "Offen nach Welle 3" und "Nahtstellen aus Welle 3").
- Welle 3 lieferte 14 getestete Bibliotheken, aber zusammengebaut war nur die Hauptschleife; das Fenster blieb schwarz (`docs/engine.md`, "Welle 3"). Seit Welle 4 gibt es ein eigenes Paket für den Zusammenbau, und die Abnahmen fragen sichtbare Ergebnisse ab.

## 7. Anleitung für ein anderes Spiel

Die Schritte setzen ein Windows-Spiel aus einer Exe und wenigen DLLs voraus. Beispiele in Klammern beziehen sich auf dieses Projekt.

### Vorbereitung

1. Stände festlegen: alle Fassungen der Exe sammeln, Hashes festhalten, eine Hauptbasis wählen (hier der letzte Patch). Alle Namen und die Doku zuerst für diese Basis.
2. Ladeweise prüfen: Hat die Exe Relocations? Liegt die Grafik in einer eigenen DLL mit Exporten? Daraus folgt, ob ein Starter mit Hooks reicht und ob sich der Renderer über seine Exporte allein ersetzen lässt.
3. Rechtliches: nur eigenen Code veröffentlichen, keine Spieldateien, keine Originaldateien, Spieltexte höchstens als kurze Belege. Daten, die das Spiel braucht, zur Laufzeit aus der Installation des Spielers holen.
4. Ghidra headless und reproduzierbar: Import, Analyse und Symbolimport per Skript, Projektordner nie einchecken. Ein einfaches Symbolformat je Stand und Modul, getrennt nach belegt, Bibliothekserkennung und Namen aus dem Code.
5. Ein Startdokument: was benannt ist, was fremde Quellen belegen, was offen ist. Jede Aussage mit Adresse.

### Referenz-Build

6. Starter und Hook-DLL bauen: Exe angehalten starten, Referenz-Build-DLL vor dem ersten Spielcode laden, Funktionen per Sprung ersetzen, aber nur, wenn die Originalbytes stimmen. Zugriff auf noch originale Funktionen und Globals über Adresse.
7. Von Anfang an: Gegenprobe-Schalter für jeden C++-Ersatz, Testlauf-Skript ohne Fokus mit Screenshots und Log, Prüfung der Hook-Bytes ohne Spielstart, Fortschrittsmessung aus der Funktionsliste gegen Marker im Code.
8. Blätter zuerst, dann in Wellen nach Größe. Dateien nach Adressblock, damit mehrere Schreiber parallel arbeiten. Nach jeder Welle zentral prüfen: Build, Tests, Spiellauf, Gegenprobe mit der ganzen Welle.
9. Code mit x87-Gleitkomma, Startcode, SEH und Heap als naked asm 1:1, mit Befehlsvergleich gegen die Exe. Gleitkomma in der Genauigkeit rechnen, die das Original zur Laufzeit hat (messen).
10. Vollständigkeit unabhängig von der Funktionsliste prüfen: Lücken im Codeabschnitt, Zeiger in Datentabellen, Rückrufe als Direktwerte, SEH-Tabellen. Dann ein Giftlauf, der alle ersetzten Rümpfe unbrauchbar macht.
11. Optional ein eigenes Image an der Originaladresse, wenn das Spiel ohne Original-Exe laufen soll, solange der Referenz-Build noch am Adresslayout hängt. Daten dafür aus der Installation erzeugen.

### Eigene Engine

12. Je Subsystem eine Spezifikation aus Docs und Referenz-Build: Dateien und Formate, Verhalten des Originals mit Adressen, Vorschlag, Testideen, Arbeitspakete, offene Fragen; belegt und vermutet gekennzeichnet.
13. Grundlage durch einen Agenten: Plattformschicht, Dateischicht, Leser, Log, Mathematik, Testrahmen, Build für alle Zielsysteme.
14. Architektur-Schritt: Modulkarte mit Abhängigkeitsrichtung, Besitz von Zustand, Fehler- und Namensregeln, Widersprüche der Spezifikationen auflösen, gemeinsame Header schreiben und einfrieren, offene Fragen dem Projektinhaber vorlegen.
15. Wellen paralleler Agenten: überschneidungsfreie Dateilisten, Filter-Build je Paket, eigener Build-Ordner, vollständiger schriftlicher Auftrag mit Abnahme, Attrappen statt Nachbarpakete, Befunde und Wünsche in den Bericht. Filterausdrücke vor der Welle trocken bauen.
16. Integration durch einen Agenten: alles bauen, alle Tests, Brüche beheben, Befunde in die Architektur übernehmen, nächste Welle planen. Früh ein Paket für den Zusammenbau einplanen, damit aus Bibliotheken ein sichtbares Programm wird.
17. Tabellen, die nur in der Exe stehen, als eigene Daten mit Quellenadresse und Datentest gegen die Exe; Spieltexte nur als Verweis auf die Textdatei der Installation.
18. Tests gegen eine vollständige Installation (über eine Umgebungsvariable, ohne sie überspringen) und Differenztests gegen die Bibliotheken, die das Original nutzt.
19. Entscheidungen beim Projektinhaber lassen; was ein Orchestrator vorläufig setzt, als unbestätigt kennzeichnen.

## 8. Offene Punkte bis zum Merge

Stand 2.12.2026, aus `docs/engine.md` und `docs/engine/architektur.md`:

- Welle 4: Integration der zehn Pakete; erst sie verbindet Front End, Bildschirme, Schrift, Cursor, Leveltabelle und Ton zu einem Menü, durch das man bis zur Missionsauswahl klicken kann (Meilenstein 3). Ihre Zahlen und Brüche gehören in Abschnitt 5.7 und 6 dieses Dokuments.
- Meilensteine 4 bis 8: Ton im Spiel, Welt, Einsätze, Kampagne, Videos mit eigenem Indeo-5-Dekoder, Merge auf `master`.
- Linux und macOS: Kern und Tests liefen unter Linux bis Welle 3, das Spiel selbst ist dort nie gelaufen, macOS nie gebaut; Builds für andere Systeme sind ausgesetzt.
- Windows XP: Läufe der Testwerkzeuge und der Schleife auf dem XP-Testrechner stehen aus.
- Entscheidungen 6 bis 8 (Ort der Einstellungsdatei bei schreibgeschütztem Spielordner, Sprache ihres Kopfkommentars, eine Kopfzeile im Spielstandformat) sind vom Projektinhaber noch nicht bestätigt.
- Nicht geprüft: ob ein in der Engine gespeicherter Zug im Original lädt und umgekehrt.
- Dieses Dokument: Abschnitte 5 bis 8 mit jeder Welle fortschreiben, zum Merge die Anleitung in Abschnitt 7 an den Erfahrungen der späteren Wellen prüfen.

## 9. Quellen

Dateien im Repo: `README.md`, `AGENTS.md` (Arbeitsanweisung für die Agenten), `docs/start.md`, `docs/architektur.md`, `docs/fortschritt.md`, `docs/frame.md`, `docs/renderer.md`, `docs/installer.md`, `docs/locale.md`, `docs/grundbibliothek.md`, `docs/start-und-schleife.md`, `docs/engine.md`, `docs/engine/architektur.md`, `docs/engine/start-schleife.md`, `docs/engine/renderer.md`, `ghidra/*.py`, `tools/progress.py`, `tools/check_hooks.py`, `tools/xp_check.py`, `progress/verlauf.csv`, `symbols/`.

Commits (damals Branch `engine`, Kennung und Datum): `1485c34` und `2f0581f` (28.11.2026), `8ca1a98`, `d1d2be7`, `e476b6f`, `293d684`, `278e6f5`, `9ce29ab`, `ab5ad57` (28.11.2026), `dbe4298` (29.11.2026), `53c7a02`, `04c2247`, `cec6197`, `7307c0d`, `fbabb17`, `393d2c7`, `5c50aa8`, `4b10619`, `1b8c8bd`, `c334f7d`, `b8a3146`, `ae0b956`, `023b948`, `264a788`, `6cc106d`, `7a2c78b`, `4e019c8`, `851f9d8`, `36261dd`, `cd82c78`, `d292aed`, `20c5cac`, `3365cdd` (30.11.2026), `9ef4b12`, `7de73f7` (2.12.2026).
