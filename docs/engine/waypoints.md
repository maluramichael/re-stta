# Wegpunkte (RST-6150)

COM7 (Wegpunkte setzen), COM8 (abgehen) und COM9 (Patrouille) der HUD-Leiste, in der Welt und auf der großen Karte.

## Original (Nvidia-Stand)

- Knöpfe: `command_buttons_update_4a98f0` (0x4a98f0), Fälle 0x1f bis 0x21. COM7 beginnt das Setzen, erneut gedrückt bricht es ab. COM8 und COM9 schicken die gesetzten Punkte an die Auswahl (Nachricht 0x21f) und starten sie mit 0x26a (1: einmal, 0: Patrouille).
- Klicks: Welt `rect_click_apply_47f4d0` (0x47f4d0), große Karte `big_tactmap_message_4f5a10` (0x4f5a10). Höchstens 8 Punkte; der neunte Klick speichert sie, ohne zu starten.
- Einheit: 0x21f legt bis zu 8 Punkte ab (+0xec, +0xf8), 0x26a setzt Auftrag 5. `unit_command_update_424f70` (0x424f70), Fall 5: Ankunft bei 5 m, unterwegs Angriff auf das nächste Ziel unter 20 m (0x55c3b8 = 400), nicht auf Wanzenlöcher (Typ 0x22). `index_pingpong_424d30` (0x424d30): die Route läuft hin und zurück, nicht im Kreis; "einmal" endet am letzten Punkt und vergisst die Route. Patrouille braucht 2 Punkte, "einmal" genügt 1.
- Zeiger beim Setzen: `assignwaypoint.ppm`, ohne Boden darunter `assignwaypoint_cant.ppm` (`mode_select_47e220`, Fall 0x18).
- Marken: auf der großen Karte Symbol 10, in der Welt das Modell des Objekts Welt +0x248.

## Engine

- Route an der Einheit (`game::units::Route`), Etappen sind Move-Aufträge mit `UnitOrder::route`; `game/route.h` schaltet je Tick vor der Bewegung weiter. Jeder andere Befehl beendet den Gang, die Punkte bleiben (COM8, COM9 nehmen sie wieder auf). Guard vergisst sie (0x26c).
- Befehle: `SetRoute`, `GotoRoute`, `Patrol` (`mission/commands.h`), nur für Soldaten.
- Feuern: `game/weapons.cpp`, auf der Route Ziel und Halt unter 20 m in jedem Modus.
- HUD: `PendingCommand::Waypoints`; Linksklick (auch auf eine Einheit) und Klick auf die große Karte setzen, Rechtsklick oder Abbruch-Taste brechen ab. Die Punkte stehen nur beim Setzen auf beiden Karten und in der Welt (`Export/Pows/DNYFormationGO.pow`).

## Abweichungen und Annahmen

- Neue Punkte beginnen beim ersten; das Original behält Index und Richtung der alten Route (0x21f setzt +0xf0 nicht zurück).
- Annahme: Welt +0x248 ist `DNYFormationGO.POW` (geladen in 0x497f50 an diesen Versatz).
- Annahme: Die kleine Karte zeigt die Punkte auch; belegt ist nur die große.
- Ein unerreichbarer Punkt wird übersprungen.

## Tests

`restta_tests "waypoints"`, `restta_tests "COM7"`.
