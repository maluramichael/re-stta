# Datenfluss und Abhängigkeiten (4.3, 4.4)

Teil von [docs/engine/dateien-formate.md](../dateien-formate.md).

### 4.3 Datenfluss

```
Start: CommandLine::parse -> Settings::load (Datei, sonst LegacyValues, sonst Standard)
     -> FileSystem: Wurzel exe_dir (Spielordner), optional CD-Wurzel nur für sound/, fmv/, Texturen
     -> LocaleTable::load(Sprache) + apply_overlay(stta-re-locale.txt) -> Oberfläche, Spiel
     -> load_unit_tables -> Einheiten-Subsystem (Typregister liefert UnitTypeLookup zurück)
Menü Spielstände: für 0..10 parse_platoon(read_all(save_slot_path(i))) -> Liste
Missionsstart: load_mission_text, parse_mission_interface, Textdateien (bh_*, *_data) -> Missionen, Briefing (der Zwischenspeicher TextCache ist entfernt)
Missionsende: write_platoon -> write_all(kInPlayPath | kTrainingPath)
Optionsmenü: Settings::save
```

### 4.4 Abhängigkeiten

- Braucht: `core/files.h`, `core/text.h`, `core/binary.h`, `platform/` (Registry lesen), Log (`platform::log`).
- Wird gebraucht von: Oberfläche (Locale, Schrift-Pfade, `.b2d` über `Ini`), Ton (Optionen, `sounddef.txt` über `Ini`, CD-Pfade), Video (`no_movies`, Pfade), Welt (`PowFile`, `sized_payload`, `pdo_path_for`), Spiel (Einheitentabellen, Spielstand, Missionstexte, `interface.txt`), Renderer (Anzeige-Einstellungen).
- OpenGL: keine Berührung. XP: nur Win32-APIs, die XP hat (`RegOpenKeyExW`, `FindFirstFileW` in `platform/`), kein `std::filesystem`.
