"""Erzeugt tools/restta-scripts/c1m7-sieg.txt (Abnahmeskript C1M7).

Der Weg (Stationen und Wartezeiten) ist die aufgezeichnete Route aus Welle 9, jede Strecke (Leg) bekommt hier den
Kampfteil eines Spielers: Steht ein Gegner (Bug) höchstens 60 m vom Schwerpunkt des Teams, greifen die Sonderwaffen
(Raketen- und Granatwerfer) ihn an (ein Befehl ist ein Schuss, unit_command_update_424f70); steht er höchstens 28 m
entfernt, hält das Team dazu an und kämpft; ein Wanzenloch bis 45 m wird angegriffen; sonst geht der Marsch weiter. Nur Befehle eines Spielers (select, order, Lesen von nearest). Aufruf:
  uv run --no-project python -I tools/gen_c1m7_sieg.py [--check]
"""
import math
import pathlib
import sys

OUT = pathlib.Path(__file__).resolve().parent / "restta-scripts" / "c1m7-sieg.txt"
GRENADIER = "unit:85"  # der Granatwerfer (Platz 36, derselbe wie der Leutnant)
LEADER = 85  # der Leutnant (Platz 36): sein Tod verliert den Einsatz, er geht hinter dem Team
SQUAD = "select " + ",".join(f"unit:{i}" for i in range(86, 97))  # die Soldaten ohne den Leutnant
MEDICS = (97, 98)  # zwei Sanitäter auf s19 und s20 (kampagne-c1.txt)
DESILVA = "unit:99"
REAR = range(91, 97)  # die Sanitäter folgen dem hintersten lebenden dieser Soldaten (ein toter Befehlsempfänger tut nichts)
NEAR = 30  # m: so nah muss ein Gegner stehen, damit das Team anhält und kämpft
HOLE = 45  # m: ein Wanzenloch so nah beim Team wird zerstört (es bringt immer neue Bugs)
MARCH = 2  # Runden zu 15 Ticks Marsch am Anfang jeder Strecke
FAR = 60  # m: ab hier greifen die Sonderwaffen (Reichweite 80 bzw. 150 m) im Gehen an
HOLE_FIRE = 60  # m: ein Wanzenloch so nah zerstören die Raketen vor den einzelnen Bugs
FLAME_SAFE = 40  # m: näher darf der Tanker dem Team nicht kommen (Flamme 25 m, Streuung 3 m), dann weicht es zurück
RETREAT = "290.5,550.5"  # Ziel des Rückzugs vor dem Tanker, zurück auf dem Weg nach SS4
# Acht Raketenwerfer auf s2 bis s9 (kampagne-c1.txt). Die Reserve (s2 bis s4) schießt erst an den Spuckerzonen, die
# anderen Werfer ab dem Tanker im Gehen.
TANK = "unit:86,unit:87,unit:88,unit:89,unit:96"  # schießen an SS5 auf den Tanker
ROCKETS = "unit:89,unit:90,unit:91,unit:92,unit:93"
RESERVE = "unit:86,unit:87,unit:88"
MARCHERS = "select " + ",".join(f"unit:{i}" for i in range(89, 97))  # die Soldaten ohne die Reserve
CLEAR_ROUNDS = 60
ZONES = ("829,1225", "949,1236")  # 0x574c68 und 0x574c78, je 40 m

# Eintrag: eine Zeile des Skripts (str) oder eine Strecke (Auswahl, Ziel, Wartezeit in Ticks der alten Route).
ROUTE = [
    '# entwurf: direct start never won (seeds 1-24, RST-6082); C1M7 is covered by kampagne-c1-sieg and tests/playthrough/07_c1m7.route',
    '# ERZEUGT von tools/gen_c1m7_sieg.py (Weg und Kampfteil dort); nicht von Hand ändern. Abnahme C1M7: Weg der',
    '# Welle 9 durch die Tunnel, Kampf eines Spielers (Sonderwaffen auf Befehl, Halten bei Gegnern, Wanzenlöcher). Nie --dev.',
    '#   restta.exe ... --headless --background --nosound --mission C1M7 --seed 1 --script .../c1m7-sieg.txt',
    'waitfor state "einsatz: C1M7 läuft" 6000',
    'waitfor state "wurzelblende: aus" 6000',
    '# >>> Befehle im Einsatz (tools/compose_kampagne.py übernimmt diese Zeilen in kampagne-c1-sieg.txt)',
    'waitfor state "eingabe_frei: ja" 6000',
    'waitfor log "Make Strike team non-passive" 3000',
    'waitticks 200',
    'shot welle9-c1m7-start.png',
    '# Kamera zurück (Stufe 3) und halb herumdrehen (am Kartenrand liegt das Team sonst unter dem Bild), Rahmen.',
    'waitticks 60',
    'waitfor state "eingabe_frei: ja" 9000',
    'select team',
    '# Weg zum ersten Tunnel (SS1).',
    'waitticks 5',
    ('team', '524.0,57.0', 148),
    ('team', '516.0,77.0', 137),
    'waitticks 5',
    ('team', '498.0,94.0', 153),
    'waitticks 5',
    ('team', '484.0,120.5', 179),
    'waitticks 5',
    ('team', '492.0,139.0', 130),
    ('team', '497.0,155.0', 113),
    ('team', '506.5,170.0', 118),
    'waitticks 5',
    ('team', '503.0,201.5', 188),
    'waitticks 5',
    ('team', '490.0,218.0', 135),
    'waitticks 5',
    ('team', '470.0,229.0', 144),
    'waitticks 5',
    ('team', '455.5,220.5', 114),
    'waitticks 5',
    ('team', '425.0,217.0', 183),
    'waitticks 5',
    ('team', '409.0,222.0', 113),
    'waitticks 5',
    ('team', '385.0,218.5', 151),
    ('team', '361.0,215.0', 151),
    'waitticks 5',
    ('team', '334.0,200.0', 184),
    ('team', '307.0,185.0', 184),
    ('team', '286.3,172.0', 152),
    ('team', '265.7,159.0', 152),
    ('team', '245.0,146.0', 152),
    'waitticks 5',
    ('team', '227.5,125.5', 164),
    ('team', '210.0,105.0', 164),
    'waitticks 5',
    ('team', '194.0,107.5', 110),
    ('team', '178.0,110.0', 110),
    'waitticks 5',
    ('team', '162.5,120.0', 122),
    ('team', '147.0,130.0', 122),
    'waitticks 5',
    ('team', '135.0,146.5', 132),
    ('team', '123.0,163.0', 132),
    'waitfor log "C1M7: Play SS1 dialogue" 3000',
    'team',
    'shot welle9-c1m7-ss1.png',
    '# SS2: Bericht von Captain Barrie.',
    ('team', '113.5,187.0', 159),
    ('team', '104.0,211.0', 159),
    'waitticks 5',
    ('team', '118.0,231.0', 152),
    ('team', '132.0,251.0', 152),
    ('team', '145.0,269.0', 141),
    ('team', '158.0,287.0', 141),
    ('team', '168.0,311.5', 162),
    ('team', '178.0,336.0', 162),
    ('team', '190.0,354.0', 138),
    ('team', '202.0,372.0', 138),
    ('team', '212.5,392.0', 142),
    ('team', '223.0,412.0', 142),
    'waitfor log "End dialog C1M7_Dialogue_SS2" 3000',
    'objectives',
    'shot welle9-c1m7-ss2.png',
    '# 20 s Absturz, 15 s Notruf von Ensign DeSilva.',
    'waitfor log "End dialog C1M7_Dialogue_SS4" 3000',
    '# SS5 mit dem Tanker: Felswand, Kanten "Wall" offen.',
    'waitticks 5',
    ('team', '223.0,428.5', 112),
    'waitticks 5',
    ('team', '236.0,457.0', 186),
    ('team', '244.0,479.0', 147),
    ('team', '255.0,505.0', 171),
    ('team', '263.0,520.5', 117),
    ('team', '271.0,536.0', 117),
    'waitticks 5',
    ('team', '290.5,550.5', 151),
    ('team', '310.0,565.0', 151),
    'waitticks 5',
    ('team', '331.0,564.0', 135),
    ('team', '352.0,563.0', 135),
    'waitticks 5',
    ('team', '375.0,549.5', 163),
    ('team', '398.0,536.0', 163),
    ('team', '414.5,526.0', 126),
    ('team', '431.0,516.0', 126),
    ('team', '452.0,506.0', 146),
    'waitticks 5',
    ('team', '469.0,481.0', 181),
    'waitticks 5',
    # Den Auslöser SS5 (auf dem Weg zu 505.5,501.0) betreten nur zwei Späher. Der Tanker kommt von Osten (540,484), sieht
    # 151 m und seine Flamme (25 m) löschte das ganze Team binnen 2 s aus, wenn es selbst am Auslöser stand. So wartet es
    # 90 m zurück, und die Raketen (30 bis 150 m) treffen den Tanker auf dem Weg dorthin.
    'waitfor state "eingabe_frei: ja" 9000',
    'select team',
    'order stop',
    'select unit:93,unit:94',
    'order move 505.5,501.0',
    'waitfor log "Tanker triggered" 3000',
    'order move 452.0,506.0',
    'team',
    'shot welle9-c1m7-ss5.png',
    "# Der Tanker (Typ 25, Panzerung 200) fällt nur durch die Raketenwerfer und den Granatwerfer (Sonderwaffen): sie",
    "# feuern bei Soldaten nur auf Befehl und nur einen Schuss je Befehl (unit_command_update_424f70), der Spieler klickt",
    "# den Tanker also immer wieder an, bis er fällt.",
    "# Das Team hält an und überlässt dem Tanker die Sonderwaffen (die Gewehre richten gegen Panzerung 200 nichts aus).",
    'waitfor state "eingabe_frei: ja" 9000',
    "select team",
    "order stop",
    "repeat 100",
    '  if cmd "nearest type:25 %d" "innerhalb: ja"' % FLAME_SAFE,
    "    select team",
    f"    order move {RETREAT}",
    "  else",
    '    if cmd "nearest type:25 150" "innerhalb: ja"',
    "      # Nie select special: das wählt den Leutnant mit (Granatwerfer), und mit Angriffsbefehl läuft er in die Flamme.",
    f"      select {TANK}",
    "      order attack nearest:type:25",
    "    end",
    "  end",
    "  waitticks 10",
    "end",
    '',
    'waitfor log "(pSSTask=00000001)" 3000',
    '# SS6: Ensign DeSilva befreien.',
    ('team', '565,542', 263),
    ('team', '592,473', 347),
    ('team', '656,433', 354),
    ('team', '727,392', 383),
    'waitfor log "Rescue DeSilva triggered" 3000',
    'waitfor log "(pSSTask=00000002)" 3000',
    'team',
    'shot welle9-c1m7-desilva.png',
    '# DeSilva (Einheit 97) bleibt bei SS6 zurück: ihr Tod verliert den Einsatz. Die zwölf Soldaten (85 bis 96)',
    '# gehen weiter; SS7 und SS7B kommen nach 40 s und 17 s von selbst, danach SS8.',
    # Nach SS6 zählt der Weg der Wegsuche (Ziel weit voraus), nicht eine Kette naher Punkte: die aufgezeichnete Route
    # der Welle 9 war mit 22 Strecken doppelt so lang, und auf ihr starb das Team an nachkommenden Bugs.
    ('SQUAD', '929,258', 500),
    ('SQUAD', '1029,375', 400),
    ('SQUAD', '1014,521', 400),
    ('SQUAD', '987,680', 400),
    ('SQUAD', '887,800', 500),
    ('SQUAD', '883,958', 400),
    # Den Auslöser des Spuckerangriffs betreten nur zwei Späher: die linke Gruppe läuft dann am Weg vorbei zu Sigma 5
    # und löschte das Team aus, wenn es dort stand.
    'waitfor state "eingabe_frei: ja" 9000',
    'select team',
    'order stop',
    "repeat 15",
    '  if cmd "nearest type:24 875,1053 45" "innerhalb: ja"',
    f"    {SQUAD}",
    "    order attack nearest:type:24",
    "  end",
    "  waitticks 90",
    "end",
    # Die Spucker greifen von den Zonen aus Sigma 5 an. Alle gehen zum nächsten Auslöser, einzelne Späher starben
    # unterwegs in jeder zweiten Saat.
    SQUAD,
    'order move 875,1053',
    'waitfor log "Spitters attacking Sigma5 triggered" 3000',
    'order move 883,958',
    'objectives',
    'team',
    'shot welle9-c1m7-ss8.png',
    'waitticks 600',
    '# Die Spucker weichen nach dem Angriff aus den Zonen (0x4d2040, 0x4d20e0), nur die äußeren bleiben: erschießen.',
    'CLEAR',
    'team',
    'objectives',
    'nearest bug 829,1224',
    'nearest bug 948,1236',
    'shot welle9-c1m7-spucker.png',
    '# Sigma 5 bergen das Gehirn (Kamerahalte), 17 s später "Cleared for retrieval".',
    'waitfor log "Haul the brain away" 6000',
    'shot welle9-c1m7-bergen.png',
    'waitfor log "End dialog C1M7_Dialogue_SS8" 3000',
    'retrieval',
    '# Zurück zur Rückholzone; die Zone (Schalter 0x3) holt ohne Ruf an Bord.',
    ('SQUAD', '996,1218', 326),
    ('SQUAD', '1050,1199', 275),
    ('SQUAD', '1059,1155', 222),
    ('SQUAD', '1067,1095', 289),
    ('SQUAD', '1060,1053', 212),
    ('SQUAD', '1045,983', 336),
    ('SQUAD', '1001,936', 305),
    ('SQUAD', '1033,899', 239),
    ('SQUAD', '1076,863', 270),
    ('SQUAD', '1149,808', 421),
    ('SQUAD', '1210,827', 303),
    ('SQUAD', '1271,849', 308),
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:85',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:86',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:87',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:88',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:89',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:90',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:91',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:92',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:93',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:94',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:95',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:96',
    'order move 1271,849',
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:97,unit:98',
    'order move 1271,849',
    '# DeSilva nachholen (von SS6 über den Osten).',
    (DESILVA, '801,206', 947),
    (DESILVA, '916,221', 587),
    (DESILVA, '1038,308', 732),
    (DESILVA, '1102,353', 425),
    (DESILVA, '1023,457', 649),
    (DESILVA, '990,639', 882),
    (DESILVA, '948,747', 586),
    (DESILVA, '1033,899', 836),
    (DESILVA, '1149,808', 721),
    (DESILVA, '1271,849', 641),
    # Allein nachsetzen: in der Gruppe mit dem abgeholten Leutnant bleibt ihr Platz neben der Zone.
    'waitfor state "eingabe_frei: ja" 9000',
    'select unit:99',
    'order move 1271,849',
    'team',
    'retrieval',
    'objectives',
    'waitfor log "Player troopers retrieved" 3000',
    'shot welle9-c1m7-eskorte.png',
    '# Die vier Begleiter gehen in die Zone, 4 s später "C1M7: Mission completed".',
    'waitfor log "Missionssteuerung: Ausgang gewonnen" 6000',
    'shot welle9-c1m7-sieg.png',
    '# Ende von Kapitel 1: Nachbesprechung C1M7, Übersicht (Bericht zu Kapitel 2), Besprechung C2M1.',
    '# <<< Befehle im Einsatz',
    'waitfor state "einsatz: nein" 3000',
    'waitfor state "bildschirmblende: aus" 600',
    'waitticks 60',
    'state',
    'texts',
    'campaign',
    'result',
    'shot ~/.claude/screenshots/re-stta/3251/welle9-c1m7-nachbesprechung.png',
    'quit 0',
    '',
]


def care() -> list[str]:
    """Die Sanitäter folgen dem hintersten Soldaten und heilen jeden Verwundeten (die Befehle reihen sich ein, gesunde
    Ziele überspringt die Engine)."""
    out = ["select " + ",".join(f"unit:{m}" for m in MEDICS)]
    out += [f"order follow unit:{u}" for u in REAR]
    out += [f"order heal unit:{u}" for u in range(LEADER, MEDICS[-1] + 1)]
    return out


def leg(sel: str, point: str, ticks: int, rescued: bool, special: str) -> list[str]:
    """Eine Strecke. special: die Werfer, die im Gehen angreifen. rescued: DeSilva ist befreit, der Leutnant bleibt
    bei ihr."""
    if sel == DESILVA:  # DeSilva und der Leutnant gehen nur, ohne Angriffsbefehl
        return ['waitfor state "eingabe_frei: ja" 9000', f"select {DESILVA},unit:{LEADER}", f"order move {point}",
                f"waitticks {ticks}"]
    # "team" und "SQUAD" sind die Soldaten ohne den Leutnant (er bekommt nie einen Angriffsbefehl, seit RST-4084 liefe
    # er dafür bis in Sichtweite des Ziels) und ohne die Sanitäter.
    choose = SQUAD if sel in ("SQUAD", "team") else "select " + sel
    follow = []
    if not rescued:
        for u in MEDICS:  # der Leutnant folgt den Sanitätern, die dem Team folgen
            follow += [f"select unit:{LEADER}", f"order follow unit:{u}"]
    follow += care()
    # zuerst ein nahes Wanzenloch, sonst der nächste Gegner
    fire = [choose, f'if cmd "nearest bughole sel {HOLE_FIRE}" "innerhalb: ja"', f"  select {special}",
            "  order attack nearest:bughole", "else", f"  select {special}", "  order attack nearest:fighter", "end"]
    rounds = math.ceil(ticks / 15) + 3
    out = [
        'waitfor state "eingabe_frei: ja" 9000',
        choose,
        f"order move {point}",
        *follow,
        # Jede Strecke beginnt mit zwei Runden Marsch (nur die Sonderwaffen feuern), damit ein Gegner, der nie angreift
        # und nicht zu erreichen ist, das Team nicht für immer festhält. Fünf Runden reinen Marschs waren schlechter:
        # die Träger der Sonderwaffen, die zurückbleiben und schießen, überleben, wer vorausgeht, fällt.
        f"repeat {MARCH}",
        f"  {choose}",
        f'  if cmd "nearest fighter sel {FAR}" "innerhalb: ja"',
    ]
    out += ["    " + x for x in fire] + ["  end", "  waitticks 15", "end"]
    out += [f"repeat {rounds}", f"  {choose}", f'  if cmd "nearest fighter sel {NEAR}" "innerhalb: ja"', f"    {MARCHERS}", "    order attack nearest:fighter"]
    out += ["    " + x for x in fire]
    out += [
        "    waitticks 20",
        "  else",
        f'    if cmd "nearest bughole sel {HOLE}" "innerhalb: ja"',
        f"      {MARCHERS}",
        "      order attack nearest:bughole",
        "      waitticks 20",
        "    else",
        # Erst feuern, dann weitergehen: ein Soldat mit leerem Werfer bleibt sonst am Angriffsbefehl stehen, der als
        # letzter kommt, und erreicht den Auslöser nie.
        f"      {choose}",
        f'      if cmd "nearest fighter sel {FAR}" "innerhalb: ja"',
    ]
    out += ["        " + x for x in fire]
    out += [
        "        waitticks 10",
        "      end",
        f"      {choose}",
        f"      order move {point}",
        *["      " + x for x in care()],
        "      waitticks 15",
        "    end",
        "  end",
        "end",
    ]
    return out


def clear() -> list[str]:
    """Die Spucker im Umkreis von 40 m um die zwei Zonenpunkte ausschalten (Bedingung des Skripts für "Haul the brain
    away"): erst die Raketen, dann die Gewehre (der Angriffsbefehl führt sie auf 30 m heran). Ziel ist der Spucker am
    Zonenpunkt, nicht der nächste beim Team: die ausgewichenen stehen außerhalb und teils neben dem Wegnetz."""
    throwers = f"select {ROCKETS},{RESERVE}"
    out = [throwers]
    for rounds, group, ticks in ((20, throwers, 40), (CLEAR_ROUNDS, SQUAD, 90)):
        out += [f"repeat {rounds}"]
        for zone in ZONES:
            out += [f'  if cmd "nearest type:24 {zone} 40" "innerhalb: ja"', f"    {group}",
                    f"    order attack nearest:type:24@{zone}", f"    waitticks {ticks}", *["    " + x for x in care()], "  end"]
        out += ["end"] if rounds != CLEAR_ROUNDS else ["  waitticks 10", "end"]
    return out


def build() -> str:
    out: list[str] = []
    special = "unit:86"  # bis zum Tanker nur ein Werfer, die Raketen sind für ihn da
    rescued = False
    for item in ROUTE:
        if item == "CLEAR":
            out.extend(clear())
        elif isinstance(item, str):
            out.append(item)
            if item == 'waitfor log "(pSSTask=00000001)" 3000':  # SS5 zu Ende, der Tanker ist tot
                special = ROCKETS
            if item == 'waitfor log "(pSSTask=00000002)" 3000':  # DeSilva ist befreit
                rescued = True
                out += [f"select unit:{LEADER}", "order stop"]
        else:
            out.extend(leg(*item, rescued, special))
    return "\n".join(out)


def main() -> int:
    text = build()
    if "--check" in sys.argv[1:]:
        return 0 if OUT.exists() and OUT.read_text(encoding="utf-8") == text else 1
    OUT.write_text(text, encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
