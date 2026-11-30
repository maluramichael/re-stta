# KI, Wegfindung und Missionen (Spezifikation für den Neubau)

Stand 30.11.2026, Grundlage: Nvidia-Stand der Exe (`StarshipTroopers.exe`, Basis `0x400000`), der 1:1-Nachbau in `src/re/game/*.cpp`, `progress/nvidia-StarshipTroopers-functions.csv` und die Dateien der Installation `D:/Games/stta/restta`. Adressen beziehen sich auf den Nvidia-Stand. Funktionsnamen sind die des Nachbaus (Suffix = Adresse).

Kennzeichnung: **[B]** belegt (Code des Nachbaus, Strings der Exe oder Datei der Installation, Beleg steht dabei), **[V]** vermutet (geschlossen, nicht geprüft). Zählungen über Dateien stammen aus einem Lauf über alle 25 Missionsordner am 30.11.2026.

## 1. Zweck und Grenzen

### 1.1 Was das Subsystem im Original tut

1. **Leveltabelle**: 25 fest in der Exe stehende Einträge (Name, Kampagne, Klasse des Missionsskripts, Welt- und Wanzenlochvorgaben). Missionsstart kopiert den Eintrag des aktuellen Levels nach `0x5b7f28`. [B] `fn_4edb00` liest `CurrentLevel` aus dem Zug (`+0xd8`), sucht den Eintrag (`table_596478_entry_by_name_4f03e0`) und kopiert 0x32 Dwords (200 Byte) nach `0x5b7f28` (`text_w24_9.cpp`, Zeilen um `rep movsd`).
2. **Wegnetz (BSTAR)**: Knoten und Kanten aus `missions/<m>/bstarnetwork.txt`, daraus Regionen (Polygone) und zwei Kugelbäume; Wegsuche (A*-artig), Routen abfahren, Bewegungs- und Strahltests gegen das Netz.
3. **Platzierung**: Einheiten der Mission aus `missions/<m>/placement.txt`, optional je Einheit eine Datendatei (Rang, Name, Schlafzustand, KI-Gruppe).
4. **Wanzenlöcher (Bughole)**: entstehen an Netzknoten vom Typ 9, Einstellungen aus `missions/<m>/bh_<Notiz>.txt`, erzeugen Bugs nach Modus, Zeit und Typverteilung.
5. **Einheiten-KI**: Zielwahl, Zustandsautomaten der Bugs (Anlaufen, Verfolgen, Hinterhalt, Patrouille, Wegpunkte), Formationen der Trooper (`formations.txt`).
6. **Missionssteuerung (MISSCONT) und Missionsskripte**: allgemeine Dienste (Rückholzonen RZone/RWall/RDoor, Strike-Team anlegen, Uber-Wanzenlöcher, Features) und je Level eine eigene Klasse mit fest programmiertem Ablauf (Ziele, Auslöser, Dialoge, Sieg und Niederlage).
7. **Briefing- und Ausrüstungsdaten**: `missiontext.<sprache>` (Ziele, Briefing, Debriefing, Story, Zeit) und `interface.txt` (Ausrüstungsvorgaben).
8. **Kampagnenfortschritt**: nächster Level aus der Tabellenreihenfolge, Punkte im Debriefing, Verfügbarkeit in der Levelauswahl.

### 1.2 Grenze und Nachbarn

Im Subsystem: Entscheidung (KI, Skript) und Daten der Mission. Außerhalb, mit Schnittstelle:

| Nachbar | Was es liefert / bekommt | Beleg der Grenze |
|---|---|---|
| Objekt- und Nachrichtenmodell (Klassentabelle, `input_dispatch` `0x5381c0`) | Im Original sind Einheiten, Wanzenlöcher und Missionsskripte Instanzen von Klassen (`table_entry_init(id, handler, size)`), Kommunikation über numerische Nachrichten. Der Neubau ersetzt das durch Typen und Ereignisse (Abschnitt 4). | `table_entry_init_id07_4e9ab0` |
| Einheiten und Kampf | Befehlsausführung (`unit_command_update_424f70`, 22 Befehlsarten), Waffen, Treffer, Tod, Einheitenwerte (`units/st_db_attr.txt`). KI erteilt Befehle, führt sie nicht aus. | `0x424f70`, `docs/formate.md` |
| Welt und Physik | Geländehöhe (`ground_height_objects_488fd0`), Bewegungstest (`trace_point_move_4a0350`), Strahltest mit Abgleiten (`0x49fc60`), Kollision, Steuern auf Ziel (`0x49c720`, `0x49c880`). Diese Funktionen nutzen das Wegnetz als Raumstruktur, gehören aber zur Bewegung. | Kommentare im Nachbau |
| Darstellung, Ton, HUD | Ereignissymbole, Rückholsymbol (`Sprites/Icons/retrieval.ppm`), Dialoge und Sprachausgabe, Formationsknöpfe im HUD, Kamerafahrten | `0x4f2360`, Strings `HUD: Formation ...` |
| Skriptsequenzen | `scripted_sequence_load_51ad50` (INI mit Komponenten, Positionen, Befehlen), Abwurf- und Rückholsequenzen (SS1, SS2 ...). Missionsskripte starten sie und reagieren auf ihr Ende. | `0x51ad50`, Strings `Scripted Sequence Dying` |
| Spielstand `.plt` | Format und Prüfsumme (`docs/formate.md`); hier nur `CurrentLevel` und Punkte | `0x4afa00`, `0x4af3b0` |
| Oberfläche (Briefing, Debriefing, Ausrüstung, Levelauswahl) | Zeigt die Daten aus 2.6 und 2.7 an | `entry_27_message_529420`, `entry_2a_message_51e550` |

Nicht im Neubau (Editorpfade): KI-Editor mit Registry `BTS\AI_Edit\v1.00.000` (`0x485b40`, `0x485d00`), Bindungsdialog (`0x486280`), Platzierung exportieren (`0x4876c0`), Netz schreiben (`0x48c5d0`). Ihre Formatstrings sind trotzdem der beste Beleg für die Dateiformate und dienen als Vorlage für Rundlauftests.

## 2. Dateien und Formate

### 2.1 Bestand der Installation

Gezählt in `D:/Games/stta/restta/missions` (25 Ordner, 428 Dateien, 4,7 MB):

| Datei | Anzahl | Byte gesamt | Lader |
|---|---|---|---|
| `missions/<m>/bstarnetwork.txt` | 25 | 3 893 500 | `fn_48c240` (aus `net_construct_48da00`) |
| `missions/<m>/placement.txt` | 23 (fehlt in `c1m1a`, `endgame`) | 116 087 | `placement_file_import_487a90` |
| `missions/<m>/bh_*.txt` | 238 | 25 169 | `bughole_text_parse_43b990` |
| `missions/<m>/interface.txt` | 24 (fehlt in `endgame`) | 22 366 | `mission_interface_file_read_52b5d0` |
| `missions/<m>/missiontext.eng` | 25 | 72 297 | `mission_text_load_51e130` |
| `missions/<m>/missiontext.ger` | 24 (fehlt in `endgame`) | 76 082 | dieselbe |
| übrige `*.txt` (Einheiten- und Bugdaten, über `F`-Zeilen verwiesen) | 69 | 9 735 | `plparse_commands_493060`, `parse_state_lines_43e670` |
| `formations.txt` (Spielordner) | 1 | 13 300 | UNIMAN, `entry_89_message_497f50` (String `0x56b880`) |
| Leveltabelle (in der Exe, `0x596478`) | 25 × 200 Byte | 5000 | statisch |

Zeilenenden (Zählung 30.11.): 420 Dateien mit CRLF, 6 nur mit LF, 2 ohne jeden Zeilenumbruch; einige `bh_*.txt` enden ohne Zeilenumbruch. Parser müssen alle drei Fälle lesen. Ordnernamen sind klein (`c1m2`), die Leveltabelle nennt sie groß (`C1M2`), `F`-Verweise schreiben `.\MISSIONS\C1M7\Zim_Data.txt` (Rückstriche, führendes `.\`, andere Schreibung als die Datei `zim_data.txt`). [B] Dateien und `docs/formate.md` (Original öffnet alles relativ zum Arbeitsordner mit `fopen`).

**Folgerung für die Dateischicht (`engine/core/files.h`, Grundlage):** Rückstriche in Schrägstriche wandeln, führendes `./` entfernen, jede Pfadkomponente ohne Groß-/Kleinschreibung auflösen. Das gilt auch unter Windows für die Normalisierung, damit Tests auf allen Plattformen gleich laufen.

### 2.2 Wegnetz `bstarnetwork.txt`

Zeilenweise Text. Zeilenart nach dem ersten Zeichen ohne führende Leerzeichen und Tabs: `/` 1, `N` 2, `L` 3, `F` 4, `B` 5, `A` 6, `*` 7 (Ende), sonst übergangen. [B] `0x48bf90` (Kommentar im Nachbau `text_48.cpp`), Leser `fn_48c240` (`text_48_w151.cpp`). `L`, `F`, `B`, `A` gelten für den zuletzt gelesenen `N`-Knoten; ohne gültigen Knoten werden sie übergangen.

Formatstrings des Schreibers `0x48c5d0` und der Leser:

| Zeile | Lesen (Adresse) | Schreiben (String) | Felder |
|---|---|---|---|
| Kopf | übergangen | `0x56aa90` `%c%c Generated network file` | |
| `N` | `0x48c040`: `%c %d %d ( %f , %f , %f ) %f`, gültig nur mit 7 Feldern und `N` | `0x56aa78` `%c %d %d (%f,%f,%f) %f` | 1 Kennung, 2 Flags, 3..5 Position x, y, z, 6 Radius |
| `L` | `0x48c0a0`: `%c %d %d %d %f %d`, ohne letztes Feld gilt 1 | `0x56aa64` `%c %d %d %d %f %d` | 1 eigene Kennung, 2 Nachbar, 3 Kantenflags, 4 Gewicht in dieser Richtung, 5 Klasse (auf Bits 0..2 maskiert) |
| `F` | `0x48c150`: `%c %s`, Objekt dieses Namens im Objektbaum der Welt | `0x56aa5c` `%c %s` | Name eines Weltobjekts (Brücke, Mauerteil), wird mit dem Knoten verknüpft (`0x48ad00`) |
| `B` | `0x48c1a0`: `%c %d %d`, nur wenn Zahl 1 gleich Knotenkennung | `0x56aa50` `%c %d %d` | 1 Kennung, 2 Bindung: zwei Knotenkennungen als `(hi << 16) \| lo` (Bindungsdialog `0x486280`) |
| `A` | `0x48c1f0`: `%c %d %s`, nur wenn Zahl gleich Knotenkennung | `0x56aa44` `%c %d %s` | 1 Kennung, 2 Notiz (Text ohne Leerzeichen, im Knoten 7 Zeichen + 0 ab `+0x44`) |
| Fuß | übergangen | `0x56aa14` `%c%c Nodes = %d, Links = %d, FConnections=%d` | Anzahl `N`-, `L`- und `F`-Zeilen (der Schreiber zählt je geschriebene Zeile). Geprüft 30.11.: in allen 25 Dateien gleich den gezählten Zeilen, Summen 30 808 / 77 780 / 1 482 |

Jede Kante steht in der Datei zweimal, je einmal unter beiden Knoten, mit der eigenen Kennung zuerst und dem Gewicht der jeweiligen Richtung (Schreiber: `+0` wenn der Knoten Seite a ist, sonst `+4`). [B] `0x48c5d0`. Beim Lesen sammelt `fn_48c240` bis zu 3000 Kanten und 1000 Objekte je Knoten (Stapelrahmen), legt den Knoten mit `graph_node_find_or_add_48bc80` an und hebt den Zähler `0x5b312c` über die größte Kennung. Flags-Bits 0 und 2..8 werden beim Laden gelöscht (`&= 0xfffffe02` auf das zweite Wort des Satzes). [B]

**Knotenflags** (Feld 2 von `N`): Bits 16..23 sind der Knotentyp (Byte `+0xe` im Knoten), Bits 24..31 Schalter (Kontrollkästchen im Editor, `0x485f80`). Bestand über alle 25 Dateien (30 808 Knoten, Summe der Fußzeilen):

| Typ | Anzahl | Bedeutung |
|---|---|---|
| 0 | 7 222 (davon mit Bit 25: 352, Bit 26: 112, Bit 27: 19, Bits 25+27: 41, Bits 25+26: 8, Bit 24: 1) | Region: Kugelbaum `+0x1c` nur aus Objekten ohne Typbits (`tree_build_1c_48a080`), Punkt-in-Region über `0x488dc0`/`0x489230`. [B] Deutung als begehbares Polygon. [V] |
| 1 | 20 899 | Eckpunkt: Randverfolgung nimmt nur Gruppen mit Typ `0x10000` (`edge_loop_trace_48a830`), Bindungen müssen auf Typ 1 zeigen (`0x486280`). [B] Deutung: Ecken der Regionen. [V] |
| 2 | 216 | Kugel: eigener Kugelbaum `+0x24` mit Mittelpunkt und Radius des Knotens (`tree_build_24_489ed0`). [B] Zweck (Hindernis) [V] |
| 7 | 54 | Wegpunkt: `nearest_type7_waypoint_438c90` sucht den nächsten Knoten dieses Typs. [B] |
| 8 | 86 (82 mit Bit 25) | Parameterknoten (`nodes_type_8_params_msg_4fe6e0`, nur Name) [V] |
| 9 | 619 (310 mit Bit 24, 8 mit Bits 24+25) | Wanzenloch: `misscont_spawn_uber_bugholes_4f1330` legt für Typ-9-Knoten mit Bit 24 eine Einheit Typ `0x22` an, mit Bit 26 ein Uber-Wanzenloch. [B] |
| 12 | 16 | `nodes_type_c_cwarm_spawn_4fabd0` (nur Name) [V] |
| 5, 6, 10, 11, 13, 14, 32 | 335, 12, 150, 16, 63, 428, 692 | offen |

Häufige Notizen (`A`): Bughole-Kennungen (`1_1`, `2_1`, `B_1`), `RZone`, `RWall`, `RDoor` (Rückholzone, ihre Mauer, Tür), `SS1`..`SS5`, `SP_1`.., `Patrol`, `BOOM`, `H_1`. Missionsskripte und MISSCONT suchen Knoten per Notiz (`0x488170`, ohne Groß-/Kleinschreibung) oder Präfix (`node_search_by_prefix_43f9f0`). [B]

**Kanten**: Feld 3 in den Dateien: 0 (59 818), 256 (17 814), 4 (148). Bit 2 (Wert 4) sperrt die Kante für die Wegsuche (`fn_48b3c0`: `at<uint8_t>(e, 0x14) & 4`, `text_48_w161.cpp`) und wird von Missionsskripten umgeschaltet (`link_set_dir_488240`, `c1m7_wall_links_4d32d0`, `c2m6_bridge_links_4ba1a0`). [B] Bit 8 (256) offen. Feld 5 (Klasse 0..6 in den Dateien, maskiert auf 0..7) wird gegen die Höchstklasse der Suche geprüft. [B]

Speicherlayout des Originals (nur zur Orientierung, nicht nachbauen): Knotensatz `0x54` Byte (Kennung `+0`, Flags `+4`, Position, Radius, `+0x38` Bindung, `+0x3c` Notiz); Kantensatz `0x18` Byte (Gewichte `+0`/`+4`, Klasse `+8`, Knoten `+0xc`/`+0x10`, Flags `+0x14`). [B] `fn_48c240`, `0x48c5d0`.

### 2.3 Platzierung `placement.txt`

Zeilenart nach dem ersten Zeichen (Bytetabelle `0x487f24`). [B] `placement_file_import_487a90`, Strings `0x56a7c0` bis `0x56a818`.

| Zeile | Format | Felder | Verhalten |
|---|---|---|---|
| `#` | Kommentar | | übergangen |
| `I` | ` %c %d %d %d ` | Einheiten, belegte Spieler, größte Einheitenkennung (Schreiber `0x4876c0`) | gelesen, nicht genutzt |
| `C` | ` %c %s %d %d %d %d ` | Spielername (`Human`, `Computer`), dann vier Werte des Spielereintrags (`+8`, `+0x14`, `+0x18`, `+0x1c`) | Spieler anlegen über Nachricht `0x124`, Slot = niedrigstes gesetztes Bit. Alle 23 Dateien: `C Human 1 1 -2 1`, `C Computer 2 2 -3 0` |
| `P` | ` %c %s %d ( %f , %f , %f ) ( %f , %f, %f )` | Typname (`ST_UNIT_TYPE_...`), Besitzermaske (1 Mensch, 2 Computer), Position, Blickrichtung | Typ über `0x49b890` (Index 0..0xd5), Einheit über `0x49ade0` anlegen. Typen 8, 0x22, 0x3f, 0x4f, 0xc6, 0xc7 werden übergangen (`0x487f3c`), mit Logzeile `Placement file loader: Ignoring unit type`. |
| `F` | ` %c %s ` | Pfad einer Datendatei | gilt für die vorige `P`-Zeile; Datei einmal je Name laden (`0x487470`), über `0x487560` an die Einheit binden |
| `A` | | | `bt_fatal` "ST_PLACEMENT_LINE_APPENDAGE not implemented yet!" |

Bestand: 977 `P`-Zeilen, 112 `F`-Zeilen, häufigste Typen `BUG_WARRIOR` (111), `PE_DRUM` (103), `BUG_LARVAL` (101), `BUG_CHAMELEON` (101). Der Mensch-Zug selbst steht nicht in der Datei, er kommt aus dem Spielstand (MISSCONT, 3.1 Schritt 8). [B]

### 2.4 Einheiten-Datendateien (PLParser)

Gelesen von `plparse_commands_493060` beim Anlegen einer Einheit mit Datei (`uniman_create_unit_497420`). Zeilen `Schlüssel=Wert`, Schlüssel ohne Groß-/Kleinschreibung (`strcmpi`, Tabelle `0x56aef8`, 21 Paare). Unbekannter Schlüssel: Logzeile `PLParser: Invalid command [%s] in placement file [%s], UnitID=%d, Type=%d` und Abbruch der Datei. [B]

| Nr | Schlüssel | Wirkung im Nvidia-Stand [B] |
|---|---|---|
| 0 | `User` | Text an die Einheit (Nachricht `0x221`); ohne Wert weiter wie `Rank` |
| 1 | `Rank` | Ganzzahl nach Einheit `+0x58` |
| 2..6 | `AddWeapon`, `AddAmmo`, `HP`, `ARM`, `EXP` | gelesen, **ohne Wirkung** |
| 7, 8 | `AndFlagsC`, `OrFlags` | Bits in `+0x18` löschen / setzen |
| 9, 10 | `ExcAndFlagsC`, `ExcOrFlags` | Bits in `+0x3c` |
| 11, 12 | `IncAndFlagsC`, `IncOrFlags` | Bits in `+0x38` |
| 13 | `ProfileID` | Ganzzahl, Nachricht `0x222` |
| 14 | `Label` | Bezeichner der Einheit (`+0x100`), über ihn finden Skripte Sonderfiguren |
| 15 | `Name` | `"%d %d"` (zwei Textnummern), Nachricht `0x223` |
| 16 | `Grade` | gelesen, ohne Wirkung |
| 17 | `SetDormant` | Wahrheitswert, Nachricht `0x225` |
| 18 | `DormantActivity` | Ganzzahl, Nachricht `0x226` |
| 19 | `Visible` | Wahrheitswert, Nachricht `0x228` |
| 20 | `HPScale` | Gleitkommawert, wird gelesen, nicht angewandt |

Eigenheit [B, Kommentar zu `plparse_keyword_492e40`]: Eine Zeile ohne `=` oder mit Leerraum zwischen Schlüssel und `=` ergibt Befehl -1 und wird stillschweigend übergangen. Darum stören Kommentarzeilen nicht, darum hat aber auch `Rank = 7` (mit Leerzeichen) keine Wirkung; in Bugdateien (`group = 2`) greift dafür der Leser aus 2.5.

Werte stehen teils in Anführungszeichen (`label= "ZIM"`). Wie die Anführungszeichen entfernt werden (`string_next_token_492f40`), ist im Neubau per Test gegen die Dateien festzulegen. [V]

### 2.5 Bug-Datendateien

Für Bugs liest `parse_state_lines_43e670` dieselbe geladene Datei: Zeile in Kleinbuchstaben, Vergleich per `strncmp` mit der Länge des Tabellennamens (Tabelle `0x564658`, 7 Einträge), Auswertung in `0x43dec0` mit `"%s = %d"`, `"%s = %f"` oder `"%s = %i"`. [B]

| Index | Schlüssel | Wirkung [B] |
|---|---|---|
| 0 | `//` | Kommentar |
| 1 | `state` | Art `+0x18` (1 oder 2) mit Liste |
| 2 | `group` | Gruppenschlüssel `+0xb8` (`keyed_list_add_49b340`) |
| 3 | `group_dist` | Radius `+0xbc` (quadriert gespeichert) |
| 4 | `aggression` | Stufe `+0x54` |
| 5 | `psi_level` | Stufe, höchstens 5 |
| 6 | `brain_bughole_group` | Wert `+0x30c` am Unterobjekt, nur Typ 0xd/0xe (Gehirn); sonst Logzeile `[BUG_UNIT] Bug text file contains brain_bughole_group but bug is not a brain.` |

Befund [V, aus dem Code geschlossen, im Spiel prüfen]: Wegen des Präfixvergleichs trifft eine Zeile `group_dist = 10` schon den Eintrag `group` (Index 2) und wird als Gruppenschlüssel 10 gelesen; Index 3 wird nie erreicht. Der Neubau bildet das zunächst so nach und markiert es (Abschnitt 7).

### 2.6 Wanzenloch-Dateien `bh_<Notiz>.txt`

Pfad `missions/%s/bh_%s.txt` (`0x564640`), `%s` 1 = Missionsname aus dem Leveleintrag (`+4`), `%s` 2 = Notiz des Typ-9-Knotens (`+0x44`). Geladen von `send_300_mission_text_43cf10`, ausgewertet von `bughole_text_parse_43b990`: Zeile in Kleinbuchstaben, Zeilen mit höchstens 2 Zeichen und Leerzeilen übergangen, Schlüsselsuche per `strncmp` mit der Länge des Tabellennamens in `0x563b40` (22 Einträge), Auswertung in `bughole_read_key_43bae0`. Unbekannte Zeilen nur Logeintrag. [B]

| Nr | Schlüssel | Format | Wirkung [B] |
|---|---|---|---|
| 0 | `//` | | Kommentar |
| 1..3 | `passive`, `alert`, `special` | `%s = %i %d` | Modus n-1: erster Wert über Nachricht `0x346`, zweiter über `0x345` (nur wenn ≠ 0). Deutung Anzahl und Zeit in ms [V] |
| 4 | `bug_type` | `%s = %s %d` | Typname und Anteil in Prozent, Nachricht `0x34b(index, anteil)`; vor dem ersten `bug_type` einmal Nachricht `0x34a` (Deutung: Vorgabeliste leeren [V]); `worker` nur Meldung `Worker bug found` |
| 5 | `activated` | `%s = %s` | `true` löscht Bit 0 in `+0x18`, `false` setzt es |
| 6 | `id` | `%s = %d` | Kennung `+4` |
| 7 | `startmode` | `%s = %d` | 0..2 nach `+0x90`, andere Werte übergangen |
| 8 | `spawning_point` | | nur Erzeugungspunkt ohne Loch (`+0x10 = 2`, Markierung entfernt); bei schon gesetztem Feature Logzeile |
| 9 | `tanker_hole` | | Bit `0x4000` |
| 10 | `dormant` | | Bit `0x8000` |
| 11 | `threshold` | `%s = %f` | Schwelle `+0xc0` |
| 12 | `egg_cluster` | | Bit `0x80000` |
| 13 | `num_workers` | `%s = %i` | `+0x124` |
| 14 | `centrebugs` | `%s = %i` | `+0x1f4` |
| 15 | `totalbugs` | `%s = %i` | `+0x140` (-1 in vielen Dateien) |
| 16 | `cage` | | Käfig (`Export/Pows/c2m7bugcage.pdo`), Größe verdoppelt, nur einmal |
| 17 | `hopper_cage` | | Käfig für Hopper, Größe × 1,5 |
| 18 | `training_cage` | | Trainingsloch `c1m1_simbughole.pdo` |
| 19 | `queen` | | Königinnenloch `c3m5queenbughole.pdo`, eigener Netzknoten |
| 20 | `erupted` | | sofort ausbrechen (`erupt_start_43afc0`) |
| 21 | `wall` | | Loch in einer Wand, Objekt um die Richtung zum Knoten versetzt |

Typnamen für `bug_type` (Tabelle `0x563b98`, 15 Einträge, Vergleich als Präfix mit der Länge des Tabellennamens): `brain_level_0`, `holland`, `chameleon`, `chariot`, `cherrybomber`, `consorts`, `hopper`, `larval`, `plasma`, `rhino`, `royalwarrior`, `spitbug`, `tanker`, `warrior`, `psycho_worker`. Ohne `bug_type` gilt Index 13 (`warrior`) mit 100 % (`bughole_init_43cba0`: Nachricht `0x34b(0xd, 100)`). [B]

Befunde aus Code und Dateien, im Neubau nachbilden und per Test festhalten:

- `startmode 2` ohne `=` (19 Zeilen) und `special 0 0` (1 Zeile): `sscanf` mit `"%s = %d"` liefert dann nur ein Feld, die Zeile bleibt ohne Wirkung. [V aus `sscanf`-Semantik, im Spiel prüfen]
- `bug_type = larva` (3 Zeilen): `strncmp("larva", "larval", 6)` trifft nicht, der Eintrag wird übergangen. [V, gleiche Herleitung]
- In Dateien vorkommende, nicht bekannte Schlüssel ohne Wirkung: `bug_limit`, `reserve_bug_limit`, `reserve_timer`, `normal_timer`, `proximity_radius` (nur `c1m2/bh_sample.txt`), `bugtotal`, `bugcentre`, `hp`, `visible`. [B] Die Werte, die `bh_sample.txt` beschreibt, stehen heute im Leveleintrag (2.9).

Verteilung: 238 Dateien, häufigste Zeilen `bug_type` (281), `id` (117), `startmode` (85), `special` (84), `dormant` (77); Typen `warrior` 160, `royalwarrior` 58, `cherrybomber` 25. [B Zählung]

### 2.7 Missionstexte `missiontext.<sprache>`

INI, Abschnitte `objectives`, `briefing`, `debriefing`, `story`, `time` (Strings `0x58aedc`, `0x58aed0`, `0x58aec4`, Story, `0x58aeb4`), Zeilen `lineN=Text`. `mission_text_load_51e130` liest jeden Abschnitt über `ini_read_section`, hängt Zeilenumbrüche an und legt fünf Texte in einen Block (5 Zeiger, `0x14` Byte). Logzeile `Opening mission text file: [%s]`. Sprachendung aus dem Locale-Subsystem (`docs/locale.md`). [B]

- Zeile `.` dient als Leerzeile (in allen Dateien). [B Datei] Ob die Anzeige `.` ersetzt oder ob es als Punkt erscheint, ist offen.
- `^0`, `^1`, `^7`, `^8`, `^9` stehen im Text (257, 88, 75, 15, 28 Vorkommen). Deutung als Farb- oder Schriftwechsel. [V] Beispiel `line0=^0 Starship: ^1 TFT Valley ...` (gekürzt).
- `time`: eine Zeile Uhrzeit und Datum der Mission.
- Abschnittsnamen ohne Groß-/Kleinschreibung suchen: Die Exe fragt `Objectives`, `DeBriefing`, `Time`, die Dateien schreiben `[objectives]`, `[debriefing]`, `[time]`. [B] Strings und Dateien. Gilt ebenso für `interface.txt` (2.8).
- `endgame` hat keine `.ger`. Verhalten des Originals bei fehlender Datei offen.

### 2.8 Ausrüstungsvorgaben `interface.txt`

INI mit fünf Abschnitten, je eigene Zeilenfunktion; die Tabelle des Ziels hat 214 Einträge zu `0x1c` Byte, einer je Einheitentyp (`0x49b890`). Logzeilen `Opening interface file` / `Closing interface file`. [B] `mission_interface_file_read_52b5d0`.

| Abschnitt | Zeilenfunktion | Format | Wirkung [B] |
|---|---|---|---|
| `bugs` | `briefing_set_0_52b6d0` | Typname | Eintrag als erwarteter Gegner markieren (Feld `+0`) [Feld V] |
| `tech` | `briefing_unit_line_52b720` | `%s %d` | `+4 = 1`, `+8 = Zahl`; unbekannter Typ `bt_fatal` |
| `mandatory` | `briefing_read_mandatory_52b7a0` | `%s %d` | `+0xc = 1`, `+0x10 = Anzahl`; weibliche Einheit oder unbekannter Typ `bt_fatal` |
| `excluded` | `briefing_set_14_52b850` | Typname | `+0x14` setzen |
| `visitors` | `briefing_set_18_52b8a0` | Typname | `+0x18` setzen (in allen Dateien leer) |

Werte nach `tech` sind Höchstmengen im Ausrüstungsbildschirm. [V] Ein Typname mit Leerzeichen dahinter (`ST_UNIT_TYPE_TECH_NERVEGAS `) kommt vor und muss gelesen werden. [B Datei]

### 2.9 Leveltabelle (Exe, `0x596478`, 25 × 200 Byte)

Reihenfolge ist die Kampagne: Training `C1M1A`, `C1M1D`, `C1M1B`, `C1M1C`, dann `C1M2` bis `C1M7`, `C2M1` bis `C2M7`, `C3M1` bis `C3M7`, `ENDGAME`. [B] Dump der Exe.

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | int32 | Klassen-ID des Missionsskripts (5..29, jede genau einmal; Training in Tabellenreihenfolge 5, 8, 6, 7, ab `C1M2` = 9 aufsteigend) | [B] `fn_4edb00` instanziiert Klasse `*(0x5b7f28)`; Klasse 7 = Handler `0x4e9b10` mit Strings `C1M1C: Create`, Level `C1M1C` hat Schlüssel 7 |
| `+0x04` | char* | Name (`C1M1A` ...), zugleich Ordnername | [B] `0x4f0380`, `0x43cf10` |
| `+0x08` | char* | Titel für die Levelauswahl | [B] `level_select_list_draw_52a280` |
| `+0x0c` | int32 | Kampagne 0, 1, 2 | [B] Dump; Verwendung [V] |
| `+0x10`, `+0x14` | char* | Zusatz (`_d1`, `_a1`) und Gelände-/Weltname (`training`, `klendathu`, ...) | [V] Welt-Subsystem |
| `+0x18` .. `+0xa8` | gemischt | Farben, Licht, Nebel, Himmel, Texturen | [V] Welt-Subsystem, nicht hier |
| `+0xac` | int32 | Vorgabe `num_workers` je Wanzenloch | [B] `bughole_init_43cba0` → `+0x124` |
| `+0xb0` | int32 | Vorgabe `centrebugs` + 1 (Loch: Wert - 1, mindestens 1) | [B] → `+0x1f4` |
| `+0xb4` | int32 | Vorgabe für Loch `+0x138` | [B] Bedeutung offen |
| `+0xb8`, `+0xbc` | int32 | zwei Zeiten in ms (z.B. 20000, 10000) | [B] → `+0x1e8`, `+0x1ec`; Bedeutung [V] Nachfolger von `reserve_timer`/`normal_timer` aus `bh_sample.txt` |
| `+0xc0` | int32 | Vorgabe `totalbugs` (-1 = unbegrenzt [V]) | [B] → `+0x140` |
| `+0xc4` | int32 | 100 in allen gesehenen Einträgen | offen |

Die Tabelle wird beim Missionsstart als Kopie nach `0x5b7f28` gelegt (2.1 oben), Skripte und Wanzenlöcher lesen nur die Kopie. [B]

### 2.10 Formationen `formations.txt`

Abschnitte `[ Name ]` (9 Stück: `Launch_V`, `TPL_ArrowHead`, `TPL_SingleFile`, `TPL_ExtendedLine`, `TPL_Spearhead`, `TPL_TwinFile`, `TPL_Circle`, `TPL_SemiCircle`, `TPL_Scatter`), darin `Count = n`, `Offset[i] = ( x, y, z)`, `Orientation[i] = ( x, y, z)`. Die Indizes stehen nicht in Reihenfolge (`Offset[ 4]` vor `Offset[ 3]`), maßgeblich ist die Zahl in der Klammer. [B Datei] Geladen von UNIMAN (`entry_89_message_497f50`, Nachricht `0x12d` mit `formations.txt`), Logzeile `Formation %s loaded` (`0x56b770`). Der genaue Leser ist im Nachbau naked asm; Feldtypen und Grenzen (höchstens 24 Plätze laut `0x492390`) vor dem Bau prüfen. [V für Leserdetails]

## 3. Verhalten des Originals

### 3.1 Missionsstart (`fn_4edb00`, 7766 Byte, MISSCONT)

Reihenfolge der Aufrufe im Rumpf (`src/re/game/text_w24_9.cpp`, Funktion ab Zeile 284, Zeilennummern absolut); jeder Schritt steht dort in dieser Reihenfolge, Sprünge dazwischen (Abbruchpfade) sind nicht einzeln geprüft:

1. Zeile 450: Zug laden (`fn_4af440` → `0x5b7f24`), `CurrentLevel` (`+0xd8`) in der Leveltabelle suchen, Eintrag nach `0x5b7f28` kopieren. [B]
2. Zeile 903: Wegnetz bauen: `net_construct_48da00` (Halde `BSTAR_NetConstructorMB`, `missions/%s/bstarnetwork.txt`, `fn_48c240`, Pool, Bäume `0x48a240`, `0x48a080`, `0x489ed0`), Ergebnis in `0x5d20fc`. [B]
3. Zeilen 940 bis 1239, verteilt zwischen den folgenden Schritten: Verwaltungsobjekte anlegen (`table_instance_new_5379f0` für Klassen `0x89` UNIMAN, `0x84`, `0x81`, `0x80`, `0xf3`, `0x86`, `0x82` ...). [B] Rollen der Klassen außer UNIMAN offen.
4. Zeile 1020: Rückholzonen prüfen (`zone_reset_4f29c0`, `Validate RZones`, RWall ↔ RZone verbinden). [B]
5. Zeile 1156: Platzierung importieren (`placement_file_import_487a90`). [B]
6. Zeile 1171: Features an Weltobjekte hängen: `mission_object_callbacks_register_4f0df0` für `TelePort_Gate`, `Twin50_Base`, `Twin80_Base`, `GeoThermalGenerator`, `Target_Red/Green/Blue`, `WindMillShaft`. [B]
7. Zeile 1178: Wanzenlöcher und Uber-Wanzenlöcher an Typ-9-Knoten (`misscont_spawn_uber_bugholes_4f1330`): Bit 24 → Einheit Typ `0x22`, Besitzer `Computer`; Bit 26 → Uber-Loch, Notiz `"%d %d %d"`, zweite Zahl = Anzahl, Kandidaten zufällig aus bis zu 39 Knoten ohne Bit 26. Fehltexte `[MISSCONT] Uber-bughole creation, failed to parse note string.` / `less than minimum number of nodes.` [B]
8. Zeile 1191: Strike-Team anlegen (`misscont_create_units_4f00e0`, 21 Plätze ab `+0x1f4`, Logzeile `MISSCONT: Creating Unit [%d]: [%s],[%d]`). [B]
9. Zeile 1293 (`table_instance_new_5379f0` mit `*(0x5b7f28)`): Missionsskript: Ist die Klasse `*(0x5b7f28)` registriert (`table_500_find_by_key_5382c0`) und Feld `+4` von `table_58cd38_entry(...)` gleich dem Vergleichsregister `ebx`, entsteht die Skriptinstanz (`table_instance_new_5379f0(klasse, ...)`) nach `0x5b7ec8`. [B] Dass `ebx` hier 0 ist und die Bedingung den Spielmodus (Einzelspieler) prüft, ist vermutet. [V]

### 3.2 Wegnetz und Wegsuche

- **Aufbau** [B]: Nach dem Lesen bildet `0x48a240` aus den Knoten Polygone (Randverfolgung `edge_loop_trace_48a830`, höchstens `0x28` Ecken, sonst Fehlerzeile `N%x,L(...)` in einen Fehlerpuffer) und sucht gemeinsame Kanten benachbarter Polygone (Kante mit Bit `0x40` als besucht markiert, Nachbarnummer und Kantennummer in Flagwörter gepackt, Fehlerzeile `GEx%d:N%x,...` bei mehr als einem Treffer). Danach zwei Kugelbäume (Regionen und Typ-2-Kugeln), paarweise verschmolzen. Deutung: Navigationsnetz aus konvexen oder einfachen Polygonen mit Portalkanten. [V]
- **Region unter Punkt** [B]: `0x488dc0` sammelt Kandidaten (Radius 0, bis 500) aus dem Kugelbaum und prüft `point_in_polygon_489230`. Liegt ein Wanzenloch, ein Hinterhalt oder eine Patrouillenzone außerhalb, gibt es Logzeilen (`[BUGHOLE] Bughole created outside BStar net`, `[AMBUSH_ZONE] ... could not find the bstar pathfinding region`, `[PATROLZONES] ... outside bstar net`, `*** WARNING : Unit type [%s] at (%f,%f,%f) OUTSIDE BSTAR network`).
- **Suche `fn_48b3c0`** [B Ablauf, V Zweck "A*"]: offene Liste nach f sortiert (Einfügen `0x48b250`), g in `+0x18`, h = Manhattan-Abstand zum Ziel (`0x48b320`) in `+0x1c`, f = g + h. Kantenkosten: vom Start aus Abstand Startpunkt → Nachbar, zum Ziel Abstand Zielpunkt → Knoten, sonst Kantengewicht der Richtung. Übersprungen: Kante zum Vorgänger, Kantenklasse über `max_cost` (vorzeichenlos), Kantenbit 2, Knoten mit Typbits, Knoten mit Radius `+0x1c` unter `min_width`. Ziel erreicht: Pfad als Liste (`0x48ae30`), Rückgabe 1; Liste leer: 0. Suchlauf-Zähler (`0x48af10`) sparen das Zurücksetzen der Knoten; bei Überlauf werden alle Marken gelöscht.
  - Folge [V]: Manhattan überschätzt bei schrägen Wegen die euklidischen Kantenkosten, die Suche ist darum nicht immer kürzest. Für gleiches Verhalten genau so nachbauen.
- **Aufruf** [B]: nur aus `node_list_rebuild_49cef0` (Route einer Einheit neu aufbauen, Ort aus p5 nach `+0xc`, Bit 7 in `+0x7c` löschen).
- **Route abfahren** [B]: `object_follow_route_49d030` (Kante für Kante; Zielpunkt auf der Portalkante über `0x488a30`/`0x4885b0`, an beiden Enden um den Einheitenradius gekürzt; weiter, wenn näher als `+0x4c`; am Ende Ankunft bei Abstand unter `+0x50`, Nachricht `0x17`, sonst Bremsen mit Bremsweg `+0x48`) und `object_follow_route_ahead_49d180` (bis zu `ahead` Knoten voraus, vom entferntesten rückwärts den ersten direkt erreichbaren per Strahltest `0x49fc60` nehmen). `object_step_to_best_link_49d500` weicht über die nächste erlaubte Kante aus.
- **Laufzeitänderungen** [B]: Skripte sperren und öffnen Kanten (Bit 2, `link_set_dir_488240`, `wall_links_dir0_4f0540`, `link_open_except_name_4f06f0`), setzen Knotenbit 31 per Notiz (`node_flag31_set_by_name_4cf470`, 26 Aufrufer) und fügen Netzobjekte hinzu (`net_object_add_489930`, z.B. Wanzenloch als Knoten `BUG`).

### 3.3 Wanzenlöcher

- Anlage [B] `bughole_init_43cba0`: Region unter dem Loch suchen, Zeitgeber 2000 ms, Grundwerte aus der Levelkopie (2.9), Vorgabetyp warrior 100 %, Markierung mit Farben. Danach Datei `bh_<Notiz>.txt` (2.6).
- Aussehen [B] `fn_43c3a0`: nach Bits Käfig, Hopper-Käfig, Trainingsloch, Königinnenloch oder `Export/Pows/dynamicbughole.pow`; Königin und normales Loch tragen sich mit Radius als Netzobjekt `BUG` ein.
- Erzeugen [B Namen, V Ablauf]: Ereignis `event_bug_spawn_439550` am Animationspunkt, Position `spawn_pos_random_439940`, Typ nach Prozentverteilung. Modi passiv, alarmiert, speziell mit je Anzahl und Zeit (2.6), `startmode` wählt den Anfangsmodus. Wie die drei Modi wechseln (Nähe des Spielers, Schwelle `threshold`) und wie `totalbugs`/`centrebugs` zählen, ist im Nachbau naked asm (`entry_b5_message_439d20`, Klasse `0xb5`) und vor dem Bau zu lesen.
- Zerstörung: `bughole_explode_create_43c8b0`, `bughole_explosion_create_470160`. [B Namen]

### 3.4 Einheiten-KI

- **Steuerblock** [B] `unit_ai_init_4299a0`: Felder zurücksetzen, Animationen, Ausrichtung, Reichweiten `+0x1a4` (250 / 150 / -1 je Art) und `+0x1a8` (1 für Typ `0x5c` bis `0x5f`, sonst -1), Region der Position.
- **Zielwahl** [B] `target_find_nearest_423260`: Kandidaten aus der Sichtliste der Einheit (`+0xf0`, Anzahl `+0xf4`), Maske passt zu den Gegnern (Antwort `0x123`), bestimmte Typen ausgeschlossen, in Reichweite (`+0x88` mal Faktor aus `0x250`, im Quadrat). Das bisherige Ziel bleibt, wenn erlaubt und Modus 3 oder Zähler `+0x84` > 0. Ohne Ziel Abstand 1e17.
- **Bug-Verhalten** [B Einzelfunktionen]: Zustandsautomaten in `+0xf8`: `target_state_step_4361e0` (1 wählen, 2 annähern, 3 warten, 4 angreifen), `node_walk_state_438e40` (1..7, Knoten anlaufen, warten, Elternknoten), `follow_path_437030`, `follow_waypoint_4375c0`, `follow_node_437790`, `ambush_goal_436c60`, `chase_target_434f10`, `seek_target_436e90`, `acquire_target_436d80`, `pick_target_435180` (Rasterabfrage), `goal_reached_437920`. Zufall über `rand` (`random_pick_1_2_5_6_433eb0`, `state_7_random_advance_433d70`).
- **Zonen** [B Strings]: Patrouillenzonen (`[PATROLZONES]`, Eltern-/Kindzonen), Hinterhaltzonen (`AmbushZones`, höchstens n Einheiten, Start spätestens nach 20 s), Schwarmzonen der Gehirn-Bugs. Ziele `Ambush`, `AmbushAttack`, `StandAmbushPoint`.
- **Bewegungsbild** [B] `motion_init_430ec0`: Stufen Bewegungsart, zufälliges Schwanken (`wander_angle_update_430b70`), Bodenstrahlen, Winkel glätten, Ausrichtung, Abprallen. Gehört zur Bewegung (Nachbar), wird aber von der KI gesetzt.
- **Formationen** [B]: `formation_apply_492390` (Gruppe bis 24, Anführer nach vorn, übrige sortiert, Plätze mit der Blickrichtung drehen, Ziel über Bewegungstest `0x4a0350`, sonst Anführer + Versatz, Nachricht `0x24b`), `unitman_formation_place_492600` und `unitman_formation_create_492a40` aus dem HUD (Markierungsobjekte `FormationGO.POW` / `FormationNO.POW`, je nachdem ob der Punkt genau erreichbar ist), Zeitgeber 500 ms (`0x492270`).

### 3.5 Missionssteuerung (MISSCONT) und Missionsskripte

- **Klassen** [B]: Je Level eine Klasse, Kennung = Leveltabelle `+0`. Belegt sind `table_entry_init(id, handler, size)` für 5 (`0x4e6b20`, 0x90 Byte, C1M1A), 6 (`0x4e8df0`, 0x224), 7 (`0x4e9b10`, 0x368, C1M1C), 8 (`0x4eb210`, 0x74, C1M1D), 0xd (`0x4e27f0`), 0x1a..0x1d (`0x4e0640`, `0x4e3ee0`, `0x4e5600`, `0x4ecc50`). Die übrigen Kennungen werden anders registriert (nicht geprüft).
- **Lebenslauf** [B aus Logstrings je Mission]: `Create` → `Begin mission` → `Find Special Units` (Einheiten per `Label`) → `Initialise Event icons` → `Set retrieval zone` → Dialoge `SS1A`, `SS1B` ... über Skriptsequenzen und Sprechköpfe (`TalkingHead dialogue finished`) → Ereignisse (`SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED`, `SGM_ST_MISSCONT_EVENT_LT_CALL_RETRIEVAL`, Flags `SGF_<M>_CLEARED_FOR_RETRIEVAL`, `SGF_<M>_RETRIEVAL_START`) → `Mission completed` oder `Mission failed - <Grund>` (Zeit abgelaufen, Sonderfigur tot, Leutnant tot) → `Halt mission` (Zustand 5, z.B. `c1m3_halt_mission_4b4f10`) → `Destroy`.
- **Abschluss** [B Strings `0x584fbc`, `0x584f40`]: Das Skript meldet dem Missionscontroller Erfolg oder Misserfolg. Danach Speichern von Abschussdaten und Zug (`[MISSCONT]: >Saving strike team kill data and platoon.`).
- **Rückholung** [B]: Knoten mit Notiz `RZone` (Zone), `RWall` (Mauer der Zone), `RDoor`; `missioncont_unlock_rzone_4f3180` (23 Aufrufer), `misscont_lock_rzone_4f3290`, `missioncont_count_unit_4f3470` (zählt die 21 Strike-Team-Plätze, nicht tot, in der Zone), Rückholsymbol `misscont_add_retrieval_icon_4f2360`. Rückholboot über `RetBoatManager`.
- **Ziele C1M1A (Training)** [B]: Ziel `+0x48`; `c1m1a_next_objective_4e8710` schaltet 1..8 auf +1, 12 auf 3, 13 auf 5, 14 auf 7; `c1m1a_player_failed_objective_4e8680` setzt je nach Fehlversuch-Zähler `+0x74` eine Maske (`0x800`, `0x1000`, `0x2000`) und springt bei weniger als 2 Fehlversuchen auf Ziel 11 (Wiederholen, altes Ziel nach `+0x50`), sonst auf 10. Texte der Ziele aus dem Locale (`0x261` ...). Weitere Schritte: `c1m1a_respawn_worker_bug_4e8c30`, `c1m1a_close_bug_cage_4e8a90`, Käfig `c1m1_bugcage.pow`.
- Andere Missionen haben Ziellisten in Logstrings, z.B. `C1M5: Mission Created - Objectives are LOCATE_JOE_SMITH,...`. [B]

### 3.6 Kampagnenfortschritt

- **Nächster Level** [B] `copy_next_name_d8_4b1700`: Index des aktuellen Namens in der Leveltabelle + 1, Name nach Zug `+0xd8`. Keine Grenzprüfung: nach `ENDGAME` (Index 24) läse das Original hinter der Tabelle. [V Folge]
- **Debriefing** [B] `debriefing_score_platoon_51f9b0`: neuer Zug, Punkte aus `0x4b18f0` (Verhältnis der belegten Plätze, Schwellen `0x56d3c0`) zum Stand `+0x158` addieren, nur ohne Wiederholung (`0x5cee08`); bei den Missionen `c1m2`, `c1m7`, `c2m7`, `c3m7` zusätzlich `0x4b0350(Zug, 3 oder 6)` (zufällige Einträge in freie Plätze, Deutung: Nachschub [V]).
- **Verfügbarkeit** [B]: Die Debug-Levelauswahl (`level_select_list_draw_52a280`, Text `Select level with UP/DOWN and then press LAUNCH`) färbt einen Level weiß, wenn seine Skriptklasse registriert ist, sonst rot; `next_known_key_index_52a3a0` springt zum nächsten solchen Level. Wo das normale Spiel freischaltet, ist offen.

### 3.7 Zeitverhalten

- Zeitgeber laufen in Millisekunden (`timer_ms_add_e0_537530`, `timer_add_537610`): Wanzenloch 2000 ms, Modi aus der Datei (z.B. `special = 5 5000`), Levelvorgaben 20000/10000 ms, Formation 500 ms, Hinterhalt 20 s. [B]
- Bewegung und Zustandsautomaten laufen je Bild mit dt = `g_time_scale` × Objektfaktor (`docs/objekte.md`). [B]
- Zufall: CRT-`rand` (`0x54e0bf`, LCG `seed * 0x343fd + 0x269ec3`, Bits 16..30, 634 Aufrufer), Saat `srand(time(NULL))` in `engine_init` (`src/re/game/init.cpp`). Läufe des Originals sind darum nicht wiederholbar, solange die Saat nicht festgesetzt wird. [B]
- Rechengenauigkeit: x87 unter D3D7 mit 24 Bit (`docs/architektur.md`). Vergleiche von Wegen und Zeiten sind darum nur mit Toleranz möglich. [B]

## 4. Vorschlag für die Umsetzung

### 4.1 Grundsätze

- Keine numerischen Nachrichten, keine Offsets: Einheiten, Wanzenlöcher und Skripte sind C++-Typen, Kommunikation über typisierte Ereignisse und Dienste.
- Parser sind reine Funktionen `Text → Struktur + Diagnosen`. Die Diagnosen tragen die Logtexte des Originals sinngemäß (gleiche Kennung in eckigen Klammern), damit `restta.log` gegen `btlog.log` verglichen werden kann.
- Eigenheiten des Originals (Präfixvergleich, ignorierte Schlüssel, `sscanf`-Fehlschläge) werden bewusst nachgebildet und mit `// ORIGINAL:` im Code und je einem Test markiert. Ein Schalter `strict_original` (Standard an) erlaubt später Korrekturen.
- Deterministisch: eigener Zufallsgenerator mit demselben LCG wie die CRT (Saat setzbar), eine Instanz je Spiel, KI und Skripte ziehen nur daraus.
- Kein Plattformcode: Dateien nur über `core/files.h`, Zeit nur über die Spieluhr der Engine. Kein OpenGL in diesem Subsystem; Debugzeichnen des Netzes geht über eine Linienschnittstelle der Grafik.

### 4.2 Module und Header

```
engine/mission/level_table.h       Leveleintrag, Kampagnenreihenfolge
engine/mission/mission_files.h     Parser: placement, interface, missiontext, Einheiten- und Bugdaten, bh_*.txt
engine/nav/nav_file.h              Parser bstarnetwork.txt (roh, verlustfrei, auch Schreiben für Rundlauf)
engine/nav/nav_mesh.h              Netz zur Laufzeit: Knoten, Kanten, Regionen, Kugelbäume, Abfragen
engine/nav/nav_search.h            Wegsuche wie fn_48b3c0, Route
engine/ai/bughole.h                Wanzenloch-Logik
engine/ai/unit_brain.h             Zielwahl und Zustandsautomaten je Einheitenart
engine/ai/formation.h              formations.txt und Formation anwenden
engine/mission/controller.h        MISSCONT-Dienste
engine/mission/script.h            Schnittstelle Missionsskript, Registrierung je Level
engine/mission/scripts/c1m1a.cpp   ... ein Skript je Level
engine/mission/campaign.h          Fortschritt, Debriefing-Punkte
engine/core/rng.h                  LCG wie MSVC-rand (gehört zur Grundlage, hier nur genutzt)
```

### 4.3 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/mission/mission_files.h
namespace restta::mission {

struct Diagnostic { int line; std::string text; };  // Text wie die Logzeile des Originals

struct PlacementPlayer { std::string name; int id, a, b, c; };          // C-Zeile
struct PlacementUnit {
    std::string type_name;   // ST_UNIT_TYPE_...
    int owner_mask;          // 1 Mensch, 2 Computer
    Vec3 position, facing;
    std::string data_file;   // F-Zeile, normalisierter Pfad, leer ohne
};
struct Placement { int info[3]; std::vector<PlacementPlayer> players; std::vector<PlacementUnit> units; };
Placement parse_placement(std::string_view text, std::vector<Diagnostic>& diag);

struct UnitDataCommand { enum class Key { User, Rank, AddWeapon, /* ... */ HPScale } key; std::string value; };
std::vector<UnitDataCommand> parse_unit_data(std::string_view text, std::vector<Diagnostic>& diag);

struct BugData { int state = 0, group = 0; float group_dist_sq = 0; int aggression = 0, psi_level = 0, brain_group = -1; };
BugData parse_bug_data(std::string_view text, std::vector<Diagnostic>& diag);

enum class BugKind : uint8_t { BrainLevel0, Holland, Chameleon, Chariot, Cherrybomber, Consorts, Hopper, Larval,
                               Plasma, Rhino, RoyalWarrior, Spitbug, Tanker, Warrior, PsychoWorker };
struct BugholeMode { int count = 0; int time_ms = 0; };
struct BugholeConfig {
    BugholeMode passive, alert, special;
    std::vector<std::pair<BugKind, int>> types;   // leer = Warrior 100
    bool activated = true; int id = 0; int start_mode = 0;
    bool spawning_point = false, tanker = false, dormant = false, egg_cluster = false, erupted = false, wall = false;
    enum class Cage { None, Cage, Hopper, Training, Queen } cage = Cage::None;
    std::optional<float> threshold; std::optional<int> num_workers, centre_bugs, total_bugs;
};
BugholeConfig parse_bughole(std::string_view text, std::vector<Diagnostic>& diag);

struct MissionText { std::vector<std::string> objectives, briefing, debriefing, story, time; };
MissionText parse_mission_text(std::string_view ini);

struct LoadoutRule { bool bug = false, tech = false, mandatory = false, excluded = false, visitor = false; int tech_max = 0, mandatory_count = 0; };
std::map<std::string, LoadoutRule> parse_interface(std::string_view ini, std::vector<Diagnostic>& diag);
}

// engine/nav/nav_file.h
namespace restta::nav {
struct FileNode { uint32_t id; uint32_t flags; Vec3 pos; float radius; std::vector<std::string> objects;
                  std::optional<uint32_t> binding; std::string note; };
struct FileLink { uint32_t from, to, flags; float weight; uint32_t cost_class; };
struct NavFile { std::vector<FileNode> nodes; std::vector<FileLink> links; struct { int nodes, links, fconn; } footer; };
NavFile parse_nav_file(std::string_view text, std::vector<mission::Diagnostic>& diag);
std::string write_nav_file(const NavFile&);   // Format wie 0x48c5d0, für Rundlauftests
inline uint8_t node_type(uint32_t flags) { return (flags >> 16) & 0xff; }
}

// engine/nav/nav_mesh.h, nav_search.h
namespace restta::nav {
using NodeId = uint32_t; using RegionId = uint32_t;
class NavMesh {
public:
    static std::unique_ptr<NavMesh> build(const NavFile&, const WorldObjects& objects, std::vector<mission::Diagnostic>&);
    std::optional<RegionId> region_at(Vec2 p) const;               // wie 0x488dc0
    std::optional<NodeId> find_by_note(std::string_view note) const;
    void for_each_node_of_type(uint8_t type, const std::function<void(NodeId)>&) const;
    void set_link_blocked(NodeId a, NodeId b, bool blocked);        // Kantenbit 2
    void set_node_flag31(std::string_view note, bool on);
    NodeId add_dynamic_object(Vec3 pos, float radius, std::string_view name);  // wie net_object_add_489930
    Vec3 closest_point_on_portal(RegionId from, RegionId to, Vec3 p, float shrink) const;
};
struct PathQuery { Vec3 from, to; RegionId start, goal; uint32_t max_cost_class; float min_width; };
struct Path { std::vector<RegionId> regions; };
std::optional<Path> find_path(const NavMesh&, const PathQuery&);   // Ablauf wie fn_48b3c0, Manhattan-h

class RouteFollower {   // wie 0x49d030 / 0x49d180, liefert nur Steuerziele
public:
    struct Params { float waypoint_radius, arrive_radius, brake_distance; int look_ahead; };
    struct Step { Vec3 steer_target; bool arrived; };
    Step update(const NavMesh&, const Path&, Vec3 position, const LineOfSight& los);
};
}

// engine/ai/bughole.h
namespace restta::ai {
class Bughole {
public:
    Bughole(const BugholeConfig&, const mission::LevelEntry&, nav::NodeId node, Vec3 pos);
    void on_player_near(bool near);                     // Auslöser für Moduswechsel (Regeln offen, 3.3)
    void tick(GameTime now, Rng&, SpawnSink& out);      // SpawnSink: Bug-Typ und Position an das Einheitensystem
    void destroy();
};
}

// engine/ai/unit_brain.h
namespace restta::ai {
struct Perception { std::span<const UnitRef> visible; };
class UnitBrain {          // eine Ableitung je Verhalten: Trooper, Bug, Gehirn, Hopper, ...
public:
    virtual ~UnitBrain() = default;
    virtual void think(UnitView self, const Perception&, AiContext& ctx, CommandSink& cmds) = 0;
};
UnitRef pick_target(UnitView self, const Perception&, const TargetRules&);   // wie 0x423260
}

// engine/mission/script.h, controller.h
namespace restta::mission {
enum class Outcome { Running, Success, Failure };
class MissionController {   // Dienste für Skripte, ersetzt MISSCONT
public:
    UnitRef find_unit_by_label(std::string_view label);
    std::vector<UnitRef> units_of_type(UnitTypeId type, Owner owner);
    UnitRef spawn(UnitTypeId type, Owner owner, Vec3 pos, Vec3 facing);
    void set_objective(int index); int objective() const;
    void lock_retrieval_zone(std::string_view note); void unlock_retrieval_zone(std::string_view note);
    int count_strike_team_in_zone(std::string_view note) const;
    TimerId start_timer(int ms); void cancel_timer(TimerId);
    void play_dialogue(DialogueId); void start_sequence(SequenceId); void show_event_icon(Vec3 pos, IconKind);
    nav::NavMesh& nav();
    void finish(Outcome);
};
struct MissionEvent { enum class Kind { UnitKilled, BugholeDestroyed, TimerExpired, DialogueFinished, SequenceEnded,
                                        LieutenantCallsRetrieval, TacticalTimerExpired, UnitEnteredZone, PlayerInput } kind;
                      UnitRef unit; int value; };
class MissionScript {
public:
    virtual ~MissionScript() = default;
    virtual void create(MissionController&) {}
    virtual void begin(MissionController&) {}
    virtual void on_event(MissionController&, const MissionEvent&) {}
    virtual void tick(MissionController&, GameTime dt) {}
    virtual void halt(MissionController&) {}
};
using ScriptFactory = std::unique_ptr<MissionScript> (*)();
void register_script(int level_class_id, ScriptFactory);    // Kennung = LevelEntry::class_id
}

// engine/mission/campaign.h
namespace restta::mission {
const LevelEntry* level_by_name(std::string_view name);   // ohne Groß-/Kleinschreibung, wie 0x4f0380
const LevelEntry* next_level(const LevelEntry&);          // nullptr nach ENDGAME (Original prüft nicht)
int debriefing_points(const StrikeTeamResult&);           // wie 0x4b18f0
}
```

### 4.4 Datenfluss beim Missionsstart

1. Spielstand (`.plt`, Nachbar) liefert `CurrentLevel` → `campaign::level_by_name` → `LevelEntry` (aus der Leveltabelle, siehe offene Frage 1).
2. `nav_file` liest `missions/<m>/bstarnetwork.txt` → `NavMesh::build` mit den Weltobjekten (für `F`-Zeilen braucht es die geladene Welt, Nachbar Welt).
3. `parse_placement` → Einheitensystem legt Einheiten an; Datendateien → `parse_unit_data` (Trooper) oder `parse_bug_data` (Bugs) → Einheitenwerte bzw. `UnitBrain`-Parameter.
4. Typ-9-Knoten → `Bughole` mit `parse_bughole(bh_<Notiz>.txt)`; Uber-Löcher nach Notiz `"%d %d %d"` mit dem Spiel-Rng.
5. `MissionController` legt Strike-Team aus dem Zug an, prüft RZone/RWall, registriert Features.
6. `register_script`-Tabelle → Skript der Level-Klasse → `create`, `begin`.
7. Je Spieltakt: Wahrnehmung → `UnitBrain::think` → Befehle an das Einheitensystem; `Bughole::tick`; Skript `tick` und Ereignisse; bei `finish` Übergang ins Debriefing (Oberfläche) mit `campaign`.

### 4.5 Abhängigkeiten

| Benötigt von | Was |
|---|---|
| Grundlage | `core/files.h` (Pfadnormalisierung 2.1), Log, Mathematik (`Vec2/Vec3`, Quaternion), Rng, Spieluhr |
| Locale | Sprachendung für `missiontext`, Texte der Ziele |
| Einheiten | Typtabelle `ST_UNIT_TYPE_*` (214 Typen, Index wie `0x49b890`), Einheit anlegen, Befehle, Tod, Sicht |
| Welt | Weltobjekte nach Namen (`F`-Zeilen), Geländehöhe, Strahltests (`LineOfSight`) |
| Oberfläche, Ton, Sequenzen | Dialoge, Ereignissymbole, Briefing/Debriefing-Bildschirme |

OpenGL 2.1 und XP betreffen das Subsystem nur indirekt: keine Threads nötig, kein C++-Feature, das die XP-Laufzeit nicht hat (`std::filesystem` meiden, Dateien über die Engine-Schicht), Speicherbedarf gering (größtes Netz 2509 Knoten).

## 5. Testideen

### 5.1 Ohne Spiel (Tests in `engine/tests/`, Daten aus `RESTTA_DATA`, sonst übersprungen)

- Wegnetz: alle 25 Dateien parsen; Anzahl `N`-, `L`- und `F`-Zeilen stimmt je Datei mit der Fußzeile `Nodes/Links/FConnections` überein (Summen 30 808 / 77 780 / 1 482, am 30.11. mit Textwerkzeugen geprüft); jede Kante steht unter beiden Knoten; Typverteilung wie in 2.2. Rundlauf: `write_nav_file(parse(x))` ergibt dieselben Werte (Gleitkommatext mit `%f`).
- Netzaufbau: jede Region hat höchstens 40 Ecken, keine Fehlerzeilen `N%x,L(...)`/`GEx` (oder genau die, die das Original loggt, siehe 5.3); jede Kante ist in beiden Richtungen vorhanden.
- Wegsuche: kleine Netze von Hand (Gitter, gesperrte Kante, zu schmaler Knoten, Kostenklasse) mit erwartetem Pfad; Eigenheit Manhattan-h als eigener Test (Fall, in dem der Pfad nicht kürzest ist).
- Platzierung: 23 Dateien, 977 `P`-Zeilen, 112 `F`-Zeilen, alle Typnamen in der Typtabelle; `A`-Zeile ergibt Fehler; übergangene Typen werden gemeldet.
- Datendateien: alle 69 übrigen `.txt` parsen, kein `Invalid command`; `label=` klein geschrieben wird erkannt; `AddWeapon` ohne Wirkung.
- Wanzenlöcher: alle 238 `bh_*.txt`; Tests für `startmode 2` ohne `=` (keine Wirkung), `bug_type = larva` (übergangen), Datei ohne `bug_type` (Warrior 100), `bh_sample.txt` (nur Logzeilen).
- Bugdaten: `group_dist = 10` ergibt `group = 10` (Original-Eigenheit).
- `missiontext`: 25 `.eng`, 24 `.ger`, je fünf Abschnitte; `interface.txt`: 24 Dateien, jeder Typname bekannt.
- Leveltabelle: 25 Einträge, Reihenfolge, jede Klassen-ID 5..29 genau einmal (Training 5, 8, 6, 7), `next_level` von `C1M1C` ist `C1M2`, von `ENDGAME` nullptr.
- Formationen: 9 Abschnitte, `Count` gleich Anzahl der `Offset`-Indizes, Indizes lückenlos.
- Rng: erste Werte nach `srand(1)` gleich MSVC-`rand` (41, 18467, 6334, ...).
- C1M1A-Zielfolge als reine Tabelle (`next_objective`, `failed_objective`) testen.

### 5.2 Nur im Spiel

- Training C1M1A bis C1M1C komplett, Zielwechsel und Fehlversuche.
- Wanzenloch-Modi, Spawnzeiten, Höchstzahlen; Bugs laufen um Hindernisse und durch Portale; gesperrte Brücken (C2M6, C1M7).
- Rückholung: Zone sperren/öffnen, Zählen der Trooper in der Zone, Sieg.

### 5.3 Vergleich mit dem Original

- Das Original loggt viel nach `btlog.log` (`[BUGHOLE] ...`, `MISSCONT: Creating Unit ...`, `C1M3: Plasma bug killed ID=%d (%d left)`, `Opening mission text file`). Der Neubau schreibt dieselben Ereignisse als eigene Zeilen gleicher Kennung; ein Werkzeug vergleicht beide Logs nach Ereignisart und Reihenfolge, nicht nach Zeitstempel.
- Saat festsetzen: Im Hook-Nachbau (Haupt-Checkout, `STTA_RE_*`-Schalter) `srand` auf einen festen Wert setzen, im Neubau dieselbe Saat. Ohne das sind Spawnorte und Uber-Löcher nicht vergleichbar.
- Wegsuche gegen das Original: Im Hook-Nachbau Start, Ziel und Ergebnis von `fn_48b3c0` loggen (nur dort, nicht im Neubau) und dieselben Anfragen offline gegen `find_path` laufen lassen. Unterschiede durch 24-Bit-x87 mit Toleranz bewerten.
- Grenzen: Millisekunden-Zeitgeber gegen Bildtakt (Zeitpunkte verschieben sich um bis zu ein Bild), x87-Genauigkeit, Saat.

## 6. Arbeitspakete für parallele Bau-Agents

Jedes Paket baut gegen die Header aus 4.3, liefert Tests mit und braucht keine anderen Pakete außer der Grundlage (Dateischicht, Log, Mathematik, Rng). Skripte (P10ff.) brauchen P8.

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| P1 | Wegnetz-Datei | `nav_file.h/.cpp`: Parser und Schreiber, Zeilenarten 2.2, Diagnosen | M | Alle 25 Dateien: Zähler gleich Fußzeile, Summe 30 808 Knoten, Rundlauf ohne Wertunterschied, Tests grün |
| P2 | Navigationsnetz | `nav_mesh.h/.cpp`: Regionen (Randverfolgung wie `0x48a830`), Portale (`0x48a240`), Kugelbäume, `region_at`, Notizsuche, Kanten sperren, dynamische Objekte. Vorher `0x48a240` und `0x48a830` im Nachbau lesen | L | Für alle 25 Netze: Bau ohne Absturz, Fehlerzeilen gezählt und gemeldet, jeder Typ-0-Knoten liegt in genau einer Region, Testnetze von Hand grün |
| P3 | Wegsuche und Route | `nav_search.h/.cpp`: `find_path` wie `fn_48b3c0` (Kosten, Manhattan-h, Filter, Suchzähler), `RouteFollower` wie `0x49d030`/`0x49d180` | M | Handnetze inkl. Manhattan-Eigenheit, Pfade auf allen 25 Netzen zwischen zufälligen Regionen (feste Saat) ohne Endlosschleife unter 5 ms je Suche auf dem Build-Rechner |
| P4 | Missionsdateien | `mission_files.h/.cpp`: placement, Einheitendaten (PLParser), Bugdaten, missiontext, interface; Eigenheiten aus 2.4, 2.5, 2.7, 2.8 | M | Alle Dateien der Installation ohne unerwartete Diagnose, Eigenheiten je ein Test, Zählungen aus 2.1/2.3 |
| P5 | Wanzenloch-Datei und -Logik | `parse_bughole` (2.6) und `Bughole` (3.3); vorher `entry_b5_message_439d20` und `0x43c3a0` lesen und die Modusregeln hier nachtragen | L | 238 Dateien geparst, Eigenheiten getestet; simulierte Spawnfolge mit fester Saat deterministisch; Modusregeln mit Adressen in dieser Doku ergänzt |
| P6 | Leveltabelle und Kampagne | `level_table.h`, `campaign.h`: 25 Einträge (Felder 2.9), Suche, `next_level`, Debriefing-Punkte (`0x4b18f0`, Schwellen `0x56d3c0`) | M | Tests aus 5.1; Punkteformel gegen 3 handgerechnete Fälle aus dem Nachbau |
| P7 | Formationen | Parser `formations.txt`, `formation_apply` wie `0x492390` (Sortierung, Drehung, 24 Plätze) | S | 9 Formationen geladen, Zielpunkte für 5 Trooper und eine Blickrichtung gleich handgerechnetem Ergebnis |
| P8 | Missionssteuerung | `controller.h/.cpp`, `script.h`, Registrierung je Klassen-ID, Ereignisse, Zeitgeber, Rückholzonen (RZone/RWall/RDoor, `0x4f29c0`, `0x4f3180`, `0x4f3290`, `0x4f3470`), Uber-Löcher (`0x4f1330`), Strike-Team-Plätze | L | Testskript mit Attrappen-Einheiten: Zone sperren/öffnen, Zählung, Zeitgeber, `finish(Success)`; Uber-Loch-Notizen aller Netze geparst |
| P9 | Einheiten-KI Grundgerüst | `unit_brain.h`, `pick_target` wie `0x423260`, Bug-Automat (`0x4361e0`, `0x438e40`), Wegpunkte, Patrouille, Hinterhalt; vorher die Automaten im Nachbau lesen | XL | Simulation ohne Grafik: Bug findet Trooper in Reichweite, läuft über `RouteFollower` hin, greift an; Hinterhalt startet spätestens nach 20 s |
| P10 | Skript C1M1A | Training Physical Fitness (Klasse 5): Zielfolge (3.5), Käfig, Worker-Respawn, Fehlversuche; Handler `0x4e6b20` und Hilfen `0x4e7ab0` bis `0x4e8d70` lesen | L | Mit Controller-Attrappe und vorgegebener Ereignisfolge: Zielfolge und Logzeilen gleich einem aufgezeichneten `btlog.log` des Originals (Trainingslauf). Spielbarkeit (Meilenstein 6) erst bei der Integration |
| P11 | Skript C1M1D | Formations Drill (Klasse 8, Handler `0x4eb210`, `c1m1d_*`) | L | wie P10 mit eigener Aufzeichnung |
| P12 | Skript C1M1B | Weapon Proficiency (Klasse 6, Handler `0x4e8df0`) | L | wie P10 |
| P13 | Skript C1M1C | Simulate Combat (Klasse 7, Handler `0x4e9b10`) | L | wie P10 |
| P14 bis P34 | je ein Skript: C1M2 bis C1M7, C2M1 bis C2M7, C3M1 bis C3M7, ENDGAME (21 Pakete) | je Level: naked asm im Nachbau lesen (`text_w24_*`, `text_4b` bis `text_4e`), Ablauf in `MissionScript` übertragen | L bis XL je Skript | Mit Controller-Attrappe: Sieg- und mindestens ein Niederlagepfad laufen durch, alle `C?M?:`-Logereignisse des Originals für diese Mission werden erzeugt; Spielbarkeit bei der Integration |

## 7. Offene Fragen

1. **Leveltabelle und andere Daten aus der Exe**: Die 25 Leveleinträge (Welt- und Wanzenlochparameter), die Schlüsseltabellen und die Typtabelle stehen nur in der Exe. Schlüsselwörter sind Formatsyntax und gehören in den Code. Die Zahlenwerte der Level sind Spielinhalt: von Hand in eine eigene Datei übertragen (Regel "keine Inhalte des Spiels nachbilden") oder zur Laufzeit aus der vorhandenen Exe lesen (Offsets je Stand verschieden, `nvidia`/`1.1`/`1.0`, Ordner ohne Exe möglich)? Entscheidung.
2. Bedeutung der Knotentypen 5, 6, 8, 10..14, 32 und der Schalterbits 25..27; Kantenbit 8 (Wert 256).
3. Moduswechsel der Wanzenlöcher (passiv, alarmiert, speziell) und Zählung `totalbugs`/`centrebugs`: Regeln stehen nur im naked asm von `entry_b5_message_439d20`.
4. Wie werden die Missionsklassen 9..0xc, 0xe..0x19 registriert (nicht über das geprüfte `table_entry_init`-Muster)? Wo und wann schaltet das normale Spiel Level frei (die Debug-Auswahl prüft nur die Registrierung)?
5. Bedingung `table_58cd38_entry(...)+4 == 0` vor dem Anlegen des Skripts: Spielmodus oder etwas anderes?
6. Original-Eigenheiten (`group_dist` → `group`, `larva`, `startmode` ohne `=`): im Spiel bestätigen, dann entscheiden, ob der Neubau sie dauerhaft behält.
7. `missiontext`: Bedeutung von `^n` und der Zeile `.`; Verhalten ohne `.ger` (ENDGAME im deutschen Spiel).
8. Saat für Vergleichsläufe: Darf der Hook-Nachbau im Haupt-Checkout einen Schalter für eine feste `srand`-Saat bekommen?
9. `F`-Zeilen der Platzierung nennen Dateien mit anderer Schreibung als auf der Platte; gibt es Verweise auf fehlende Dateien (dann Logzeile `Could not open placed unit`)? Prüfung gehört in P4.
10. Felder `+0x18` bis `+0xa8` der Leveltabelle gehören zur Welt; welches Subsystem besitzt den `LevelEntry` (hier oder Welt)?
