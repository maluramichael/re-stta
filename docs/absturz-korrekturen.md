# Absturz-Korrekturen für große Horden

Stand 13.12.2026 (#3989). Quelle der Funde: Federation War v0.1.11 von Dottorpelli (Apache-2.0, `NOTICE`). Jeder Punkt ist am Code und, wo er vom Original kommt, an der Disassembly belegt. Die Fehler des Originals sind im Code mit `ABWEICHUNG (#3989)` markiert (unser eigener Fehler nicht), das Verhalten ohne volle Listen ist unverändert.

Seit RST-4031 (24.12.2026) liegen keine Assembler-Abschriften mehr im Repo. Damit sind zwei Korrekturen dieser Liste entfallen, die in solchen Abschriften standen: die Grenzprüfung in `grid_collect_in_range_497ac0` (0x497ac0) und die in `0x1000c410`; dort läuft wieder der Code des Originals. Die Releases 0.3.3 und 0.3.4 enthalten sie noch.

| Stelle | Fehler | Woher | Lösung |
|---|---|---|---|
| `spawn_pos_random_439940` (`text_43_w152.cpp`) | 12 Byte auf das letzte Feldelement kopiert, 8 Byte hinter das Feld | eigener (Original kopiert bei 0x439a54/69 ein Wort) | ein Wort kopieren |
| `fn_48b3c0` (`text_48_w161.cpp`) | leerer Knotenvorrat der Wegsuche: Schreiben durch 0 | Original (0x48b3dd, 0x48b61d ohne Prüfung) | "kein Weg" liefern, wie bei leerer offener Liste aufräumen |
| `batch_with_room` (`src/d3d/game`) | ein Fächer aus n Ecken braucht 3*(n-2) Indizes, geprüft wurde n | Original (D3D.dll 0x1000c410, dort seit RST-4031 nicht mehr behoben) | 3*(n-2) prüfen |
| `targets_notify_43f190` (`text_43.cpp`), `follow_node_437790` (`text_43_w151.cpp`) | volle Zielgruppe (20 Plätze, `array_add_unique_43edf0`) lehnt 0x337 ab: Endlosschleife | Original (0x43f212) | ohne Fortschritt abbrechen, der Befehl bleibt und kommt im nächsten Takt wieder |
| `node_acquire_vertex_batch_10009950` (`d3d_08.cpp`) | nicht sperrbarer frischer Puffer wird beschrieben | Original (0x10009995, 0x100099e3) | Batch freigeben, 0 liefern (`batch_with_room` leert und versucht es erneut) |

Tests: `tests/crowd/` schneidet die echten Funktionen aus dem Quelltext (`extract.cmake`) und führt sie mit Attrappen aus, ohne Spieldaten, je Punkt ein ctest (`crowd_*`), der ohne die Korrektur scheitert.

Muster von Punkt 1 (Mehrwort-Kopie auf ein Feldelement mit Index > 0): alle `.cpp` unter `src/re/game`, `src/d3d/game` und `engine` abgesucht, keine weitere Stelle.

Engine (`engine/`): keine dieser Schwächen. Listen sind `std::vector` (Wegsuche, Nachbarn, Zeichenlisten), die Zielübergabe `0x43f190` gibt es dort nicht.
