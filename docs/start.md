# Startpunkt: was benannt ist und was fehlt (Stand 28.11.2026)

Grundlage: die sechs Ghidra-Projekte und die Doku von `stta-community-patch` (`docs/patches.md`, `fix-menuetexte.md`, `fix-zeitmessung.md`, `testaufbau.md`, `recherche.md`). Adressen sind virtuelle Adressen im **Nvidia-Stand** (Exe-Basis `0x400000`, `D3D.dll`-Basis `0x10000000`), andere Stände nur, wo die Quelle nichts anderes hergibt (dann mit Stand markiert).

## Was die Ghidra-Projekte hergeben

Der Export (`ghidra/export_symbols.py`, Ergebnis in `symbols/`) zeigt: **In den sechs Projekten ist nichts von Hand benannt** (0 Symbole mit Quelle `USER_DEFINED`). Die Patch-Arbeit hat ihre Erkenntnisse nur in die Markdown-Doku geschrieben. In den Projekten stehen nur Namen, die Ghidra beim Import und bei der Analyse selbst vergibt:

| Modul | belegt (`symbols/<stand>-<modul>.txt`) | Function ID (`-fid.txt`) |
|---|---|---|
| `StarshipTroopers.exe` | 19: `entry` (`0x54eb3a`) und 18 Ressourcen (Dialoge, Icons, String-Tabellen) | 36 CRT-Funktionen (`_malloc`, `_strncpy`, `__ftol`, `__aulldiv` ...) |
| `D3D.dll` | 89: 74 Exporte (67 Funktionen `SPPD_*`, das Datum `SPPD_GUID` bei `0x10026ee0`, 6 Funktionen mit gemangeltem C++-Namen und Parametertyp `tag_spw_dobjnode`), dazu die 6 entmangelten Funktionsnamen, `entry` und 8 Ressourcen | 30 CRT-Funktionen |

Die Zahlen sind in allen drei Ständen gleich, nur die Adressen unterscheiden sich. Die Exe exportiert nichts. Sie importiert die `SPPD_*`-Funktionen aus `D3D.dll`. Damit ist die Schnittstelle zwischen Spiel und Renderer der einzige Teil, der schon Namen hat.

Auffällig in `D3D.dll`: `SPPD_DrawIndexedPrimitive`, `SPPD_MaterialTouch`, `SPPD_MaterialUntouch`, `SPPD_PostRender` und `SPPD_SetBackground` zeigen alle auf `0x10003610`. Vermutung, nicht verifiziert: eine leere Funktion, die als gemeinsamer Stub für nicht umgesetzte Exporte dient.

## Was die Doku schon benennt (noch nicht in `symbols/`)

Diese Stellen sind in `stta-community-patch/docs` mit Code oder Laufzeitmessung belegt, aber in keinem Ghidra-Projekt benannt. Kandidaten für die erste eigene Symbolliste.

### Lokalisierung (`localedata`)

| Adresse | Was | Beleg |
|---|---|---|
| `0x5ac3d0` | Sprachtabelle, 4 × 16 Byte `{Endung, Name, Zeilenzahl, Puffer}`, Zeilenzahl `0x450` = 1104 | patches.md |
| `0x4017e0` | Loader: öffnet `Locale/LocaleData.<endung>`, legt Zeigerpuffer an | patches.md |
| `0x403820` | INI-Leser `[LocaleStrings]`, `line0` ... per `GetPrivateProfileStringA` | patches.md |
| `0x4018a0` | Callback, speichert jede Zeile bis zur Zeilenzahl | patches.md |
| `0x401730` | Getter `const char *getter(int zeile)`, ohne Bereichsprüfung | patches.md, fix-menuetexte.md (16 Byte, gepatcht im Community-Patch) |
| `0x4019a0` | liest `HKLM\Software\BTS\Locale\CurrentLocale` | patches.md |
| `0x401e70` | ruft die Sprachwahl auf | patches.md |
| `0x402dc0` | lädt `Fonts/Fonts_<endung>.b2d` | patches.md |

### Start, Umgebung, Kommandozeile

| Adresse | Was | Beleg |
|---|---|---|
| `0x401b10` | Startschalter `debuglog`, `nomovies`, `nonexclusive`, `ConfigTest` | testaufbau.md |
| `0x4012b0` | CD-Prüfung: `GetDriveTypeA == DRIVE_CDROM`, Volume-Label `Troopers` | testaufbau.md |
| `0x532c20` (1.1) | setzt Arbeitsverzeichnis per `_fullpath`/`_splitpath`/`_makepath`, scheitert an Punkt im Ordnernamen | testaufbau.md |

### Eingabe (BTINPUT, DirectInput)

| Adresse | Was | Beleg |
|---|---|---|
| `0x532e30` | Maus-Leseroutine: Rohdeltas, eigener Cursor, Felder `0xa3`/`0xa4`, Bereich `0xab`..`0xae` der Gerätestruktur | testaufbau.md |
| `0x533660` | ruft die Maus-Leseroutine (`0x533664`) und `SetCursorPos` | testaufbau.md |
| `0x55c218` | Import `user32!SetCursorPos` | testaufbau.md |
| `0x53326d`, `0x533286` | `SetCooperativeLevel` der Maus (5 bzw. `0xA`) | testaufbau.md |
| `0x533403` | `SetCooperativeLevel` der Tastatur (`0x15`) | testaufbau.md |
| `0x533cb0`, `0x533e20` (1.1) | System-Maus und System-Tastatur anlegen | patches.md |

### Zeitmessung und Profiler

| Adresse | Was | Beleg |
|---|---|---|
| `0x534830` | CPU-Takt messen (QPC, `rdtsc`, `Sleep(10)`), `div` bei `0x5348a3` läuft auf schnellen CPUs über | fix-zeitmessung.md, Frida |
| `0x5bca68` | Ergebnis TSC-Ticks pro Sekunde, nur für `[BTPROFILE]` genutzt | fix-zeitmessung.md |

### Menüs und Bildschirme

| Adresse | Was | Beleg |
|---|---|---|
| `0x524e90` | Bildschirm "Trooper Profile" (`getter(0x408)` bis `getter(0x413)`) | patches.md |
| `0x51d900`, `0x51dc70` | fragen Zeilen 1055 ff. ab (`getter(0x434)`, `getter(0x435)`) | patches.md |
| `0x51d400` | "Mission Briefing" (Zeile 1059) | fix-menuetexte.md |
| `0x5200be` | "Retry"/"Retries" (Zeilen 1061/1062) | fix-menuetexte.md |
| `0x51dcfa` | "Xenograph" (Zeile 1077) | fix-menuetexte.md |

### Renderer (`D3D.dll`)

| Adresse | Was | Beleg |
|---|---|---|
| `0x10005040` | Device-Erzeugung, Surface-Flags der Flip-Kette (`0x2218`) und des Back Buffers (`0x2040`) | patches.md |
| `0x100105c0`, `0x100108d0` | Textur-Surfaces anlegen (`DDSCAPS2_TEXTUREMANAGE`) | patches.md |
| `0x100139b0` | rekursive Terrain-Sichtbarkeit, prüft `index < terrain->count` (Feld `0x1da4`) | patches.md |
| `0x10013bf0`/`0x10013c00`, `0x10013d20`/`0x10013d40` | Aufrufer der Terrain-Rekursion | patches.md |
| `0x1000a450` | `SPPD_RenderFVFPolygonPhysical` (Absturzstelle mit 1.1, in allen Ständen inhaltlich gleich) | patches.md, Export |
| `0x10005cc0` (1.1) | liest Registry `HKLM\Software\BTS\SPPD\v1.00.000\Display\...\Preferences` | patches.md, testaufbau.md |
| `0x100059d0` (1.1) | Konfigurationsdialog, schreibt diese Werte | testaufbau.md |
| `0x10004b30` (1.1) | vergleicht den eingestellten Anzeigemodus mit der DirectDraw-Liste | testaufbau.md |
| `0x10026ef0` (1.1) | Platzhalter-GUID `{246C510F-1813-11D3-A1CE-000001219738}` für die primäre Anzeige | testaufbau.md |
| `0x10007560` (1.1) | Aufräumen, Zugriffsverletzung nach gescheiterter Initialisierung | testaufbau.md |

Gemeinsame Struktur: Die Terrain-Struktur, die die Exe an `SPPD_InitTerrain` übergibt, ist im Nvidia-Stand um 4 Byte gewachsen (Felder ab `0x1da4` verschoben). Nvidia-Exe und Nvidia-DLL gehören darum zusammen (patches.md).

## Was fehlt

Bisher hat niemand STTA zurückentwickelt (recherche.md). Außer den Stellen oben ist die Exe unbenannt. Offen, grob nach Nutzen für einen Reverse:

- **Spielschleife und Zustände**: Hauptschleife, Zustandswechsel Menü/Mission/Debriefing, Zeitschritt (PCGamingWiki: Spiel läuft bei hoher Bildrate schneller).
- **Speicher und Grundbibliothek**: Allokator, Strings, Listen, Logger (`btlog.log`, `[BTPROFILE]`, `[STLOCALE]`). Hilft beim Benennen von allem anderen.
- **Dateiformate**: `.pow`, `.pdo`, `.ter`, `.b2d`, `.ppm` (Kennung `P7`, wie in JPOG), Level-Skripte und Bug-Hole-Dateien (`Missions\cXmY\bh_*.txt`), `st_db_attr.txt`, `interface.txt`, Spielstand `inplay.plt` (INI). Laut recherche.md gibt es nur zu `.ppm` fremde Werkzeuge.
- **Einheiten und Kampf**: Trooper-Werte, Waffen, Schaden, Erfahrung, Bugs und ihre KI, Wegfindung.
- **Missionen**: Laden, Ziele, Auslöser, Briefing/Debriefing-Daten.
- **Oberfläche**: UI-Framework auf `.b2d`, Fonts, Tooltips, Tastaturbelegung pro Sprache (patches.md, nicht nachverfolgt).
- **Renderer-Seite der Exe**: wie die Exe Szenen, Materialien und Terrain für die `SPPD_*`-Schnittstelle aufbereitet; `D3D.dll` intern jenseits der Exporte (575 Funktionen, Großteil unbenannt).
- **Ton und Video**: Ton-Ausgabe (1.0 liefert `fmod.dll` mit, Nutzung durch die Exe nicht geprüft), Video (`SPPD_*VideoFrame`, `SPPD_StreamSurface*`).
- **Strukturen**: BTINPUT-Gerätestruktur, Terrain-Struktur (Größe ab `0x1da4` bekannt), `tag_spw_dobjnode` (Name aus den gemangelten Exporten).
