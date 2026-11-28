# Dateien und Formate (Nvidia-Stand)

Nachgebaut bisher: `src/re/game/files.cpp` (Datei-Helfer, Prüfsumme, Beförderungstabelle). Beispieldateien liegen im Testordner `D:/Games/stta/restta` und werden nicht eingecheckt.

## Dateischicht

Es gibt keine zentrale Dateischicht. Jeder Lader öffnet seine Datei direkt mit `fopen` der statisch gelinkten CRT (`0x54d674`, 22 Aufrufstellen), Pfade sind relativ zum Arbeitsverzeichnis (`set_working_directory`, siehe `docs/start-und-schleife.md`). Von CD lesen Ton, Musik, Video und Texturen über eigene Pfade (Install-Optionen, `docs/start-und-schleife.md`). Alle `FILE*` gehören der CRT der Exe, Nachbauten nutzen darum deren Funktionen (`fopen` `0x54d674`, `fclose` `0x54d5fe`, `ftell` `0x54d975`, `fseek` `0x54d8e9`, `fread` `0x54dbd7`, `fwrite` `0x54dacd`, `fscanf` `0x54e84a`, `fprintf` `0x54e502`, `_chmod` `0x54dcbf`).

| Adresse | Name | Was |
|---|---|---|
| `0x403410` | `file_length` | Länge über `ftell`/`fseek(SEEK_END)`, Position bleibt |
| `0x403450` | `checksum_bytes` | Summe aller Bytes (int32) |
| `0x403470` | `file_append_checksum` | `_chmod(pfad, 0x180)`, Datei lesen, Summe als 4 Byte mit `"ab"` anhängen; Aufrufer: Spielstand-Schreiber `0x4afa00` |
| `0x403550` | `file_verify_checksum` | letzte 4 Byte == Summe über den Rest; Aufrufer `0x4af3b0` (Spielstand laden) |
| `0x4037f0` | `file_exists` | `fopen(pfad, "r")` gelingt |

## Lader und Schreiber nach Format

| Adresse | Datei | Art |
|---|---|---|
| `0x4aff40` | `units/st_promote.txt` | **nachgebaut** (`promote_table_load`): 8 Zeilen à 7 Zahlen (`%f` x 7) nach `0x5b7a00` (Tabelle 9 x 7 float, Zeile 0 bleibt 0). Bedeutung der Spalten offen. |
| `0x4b0980` | `units/st_db_attr.txt` | Einheitenwerte, Zeilen `%d %d %d %d %d %d %d %f %d %f %f ...` |
| `0x495d00`, `0x495990` | `units/ST_WeaponMods.txt` | Waffenmodifikationen |
| `0x4afa00` | `platoons/*.plt` (Spielstand, z.B. `inplay.plt`) | Schreiber, siehe unten |
| `0x4876c0` / `0x487a90` | `missions/<name>/placement.txt` | Platzierung exportieren / importieren |
| `0x48c5d0` / `0x48c240` | Wegnetz ("Generated network file", Knoten und Verbindungen) | schreiben / lesen |
| `0x4efc80` | `Export/Terrain/<name>/terrain.ter`, `dobjsample.dat`, Terrain-POW | Terrain laden ("Loading terrain: [%s]...") |
| `0x5344a0` | Objektpakete (`SPW_PACKDOBJ_LoadObjectFile`) | Engine, 519 Byte |
| `0x5346f0`, `0x534780` | Engine-Dateien (vermutlich `EXPORT/Pows/tset.dat`, `qtset.dat`, `materials.dat`, deren Pfade WinMain setzt; nicht verifiziert) | |
| `0x4017e0` | `Locale/LocaleData.<ext>` | **nachgebaut**, siehe `docs/locale.md` |
| `0x532000`, `0x532110` | `btlog.log` | **nachgebaut**, siehe `docs/grundbibliothek.md` |

## Spielstand `.plt`

INI-artiger Text, geschrieben von `0x4afa00`, am Ende 4 Byte Prüfsumme (Summe aller Bytes davor, little endian). Geprüft am 28.11.2026 an `platoons/inplay.plt` (4727 Byte, gespeicherte und berechnete Summe 295877). Abschnitte laut Schreiber-Strings:

- `[Info]`: `l0` bis `l3` Kommentarkopf ("Blue Tongue Software (c) 2000", "Auto-Generated on %s"), `Name="%s"`
- `[GUID]`: `guid=%s`
- `[Platoon]`: `LtName`, `PlatoonName`, `Profile=%d`, `Insignia=%d`, `CurrentLevel="%s"`, `UP=%d`, `Unit%d="%s" %d %f %f %f %f %f %f ...`
- `[UPGRADES]`: `unit%d=%s`
- `[END]`

Fehlertexte: "ARGH! Empty Save Name!", "ARGH! Empty lieutenant name!", "ARGH! Empty platoon name!" (Platzhalter `NoName`, `LtName`, `PlatName`), "STPLATMAN: Platoon checksum writ...".

## Offen

- Lader `0x4b0980` (Einheitenwerte), `0x495d00`/`0x495990` (Waffen), Spielstand lesen `0x4af3b0` und schreiben `0x4afa00`, Platzierung, Wegnetz, Terrain, Objektpakete; Binärformate `.pow`, `.pdo`, `.ter`, `.b2d`, `.ppm` (Kennung `P7`, wie in JPOG laut stta-community-patch/docs/recherche.md).
