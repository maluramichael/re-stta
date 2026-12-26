# Ausstieg aus dem Landungsschiff

Umsetzung: `engine/mission/sequence_disembark.cpp` (RST-6183), Test `mission: the strike team leaves the landed dropship one by one while the sequence waits`.

## Original

Die Tür der Landesequenz (`DropShipDoorOpen`, `DoorOpen` beim DS10) schickt die Nachricht 0x92c mit den Kindknoten `DL` und `DR` des Schiffsmodells an die Mission (`event_cb_dl_dr_msg92c_514010` 0x514010, `..._516e40` 0x516e40). Das Missionsskript legt darauf `SSDropShipLeave` an (Klasse 0xf4, `ssdropship_leave_message_50f730` 0x50f730):

- Beim Anlegen: Trupp aus den 21 Zugplätzen (`table70_collect_50fc80` 0x50fc80), Rate der Sequenz auf 0.
- Alle 0,8 s (0x55c330) geht ein Soldat raus, abwechselnd linke und rechte Tür: Nachricht 0x24b (dort hinstellen, Blick aus der Tür), dann 0x266 (hinlaufen).
- Ziel: Formation `launch_v`, Versätze mal 1,2, um den Punkt 32 m (Vorgabe von Feld +0x60) vor der Türmitte.
- Blickrichtung: bei beiden Türen die der linken (`DL`).
- 2 s (0x55c358) nach dem letzten: Rate zurück, Kamera und Eingabe frei.

C1M2 (0x4b2ad9) legt das Objekt mit den Schaltern 0x11 an: Zugplätze und Kamerawechsel.

## Engine

- Die Starttabelle markiert Level mit Landungsschiff als `StartKind::Dropship`. Das Team wird beim Laden an den Punkt des Schiffs gesetzt und bleibt dort verborgen (`UnitHidden | UnitAsleep`), bis die Tür aufgeht.
- Die Türpunkte sind die Ruhelagen aus `ds10.pdo` und `dropship.pdo`, als Zahlen in `sequence_disembark.cpp`.
- Endet oder stoppt die Sequenz vorher, stehen alle sofort an ihrem Platz. Läuft gar keine Sequenz, ist niemand verborgen.
- Ohne Team im Schiff (zweites Schiff mitten im Einsatz) hält nur die Kamera so lange wie bisher (RST-5916).

Abweichungen: Die Missionsskripte reagieren wie bisher auf 0x92c im selben Tick wie das Öffnen der Tür, das Fertig-Zeichen 0xc1c schickt die Engine nicht.
