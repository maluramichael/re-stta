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
REAR = range(91, 97)  # der Leutnant folgt dem hintersten lebenden dieser Soldaten (ein toter Befehlsempfänger tut nichts)
NEAR = 14  # m: so nah muss ein Gegner stehen, damit das Team anhält und kämpft
HOLE = 45  # m: ein Wanzenloch so nah beim Team wird zerstört (es bringt immer neue Bugs)
MARCH = 2  # Runden zu 15 Ticks Marsch am Anfang jeder Strecke
FAR_BEFORE = 60  # m: wie FAR, aber bis SS5 (Raketen für den Tanker sparen)
FLAME_SAFE = 40  # m: näher darf der Tanker dem Team nicht kommen (Flamme 25 m, Streuung 3 m), dann weicht es zurück
RETREAT = "290.5,550.5"  # Ziel des Rückzugs vor dem Tanker, zurück auf dem Weg nach SS4
ROCKETS = "unit:86,unit:87,unit:88,unit:89,unit:96"  # s2 bis s5 und s12 (kampagne-c1.txt), ohne den Leutnant
LEADER_FOLLOWS = "97,98"  # EXP
MEDIC_FOLLOWS = ""  # EXP
MARCH_EVERY = 0  # EXP
LAG = 0  # EXP
HOLE_FIRE = 60  # EXP
STAY = 1  # EXP
SAVE = 2  # EXP
BEHAVIOUR = ""  # EXP
CLEAR_ROUNDS = 60  # EXP
STAYING = []  # EXP
POINTS: list = []  # EXP
BEFORE = "unit:86"  # EXP
FORMATION = 0  # EXP
FAR = 60  # m: ab hier greifen die Sonderwaffen (Reichweite 80 bzw. 150 m) im Gehen an (bei 38 m schlechter: 0 Saaten bis zur letzten Strecke, bei 60 m sechs, bei 90 m zehn von 13; nach dem Tanker mit 120 m Seed 1 bis zum Spuckerangriff, 90 m und 150 m fielen davor aus)

# Eintrag: eine Zeile des Skripts (str) oder eine Strecke (Auswahl, Ziel, Wartezeit in Ticks der alten Route).
ROUTE = [
    '# ERZEUGT von tools/gen_c1m7_sieg.py (Weg und Kampfteil dort); nicht von Hand ändern. Abnahme C1M7: Weg der',
    '# Welle 9 durch die Tunnel, Kampf eines Spielers (Sonderwaffen auf Befehl, Halten bei Gegnern, Wanzenlöcher). Nie --dev.',
    '#   restta.exe ... --headless --background --nosound --mission C1M7 --seed 1 --script .../c1m7-sieg.txt',
    'waitfor state "einsatz: C1M7 läuft" 6000',
    'waitfor state "wurzelblende: aus" 6000',
    '# >>> Befehle im Einsatz (tools/compose_kampagne.py übernimmt diese Zeilen in kampagne-c1-sieg.txt)',
    'waitfor state "eingabe_frei: ja" 6000',
    'waitfor log "Make Strike team non-passive" 3000',
    'wait 200',
    'shot welle9-c1m7-start.png',
    '# Kamera zurück (Stufe 3) und halb herumdrehen (am Kartenrand liegt das Team sonst unter dem Bild), Rahmen.',
    'wait 60',
    'waitfor state "eingabe_frei: ja" 9000',
    'select team',
    '# Weg zum ersten Tunnel (SS1).',
    'wait 5',
    ('team', '524.0,57.0', 148),
    ('team', '516.0,77.0', 137),
    'wait 5',
    ('team', '498.0,94.0', 153),
    'wait 5',
    ('team', '484.0,120.5', 179),
    'wait 5',
    ('team', '492.0,139.0', 130),
    ('team', '497.0,155.0', 113),
    ('team', '506.5,170.0', 118),
    'wait 5',
    ('team', '503.0,201.5', 188),
    'wait 5',
    ('team', '490.0,218.0', 135),
    'wait 5',
    ('team', '470.0,229.0', 144),
    'wait 5',
    ('team', '455.5,220.5', 114),
    'wait 5',
    ('team', '425.0,217.0', 183),
    'wait 5',
    ('team', '409.0,222.0', 113),
    'wait 5',
    ('team', '385.0,218.5', 151),
    ('team', '361.0,215.0', 151),
    'wait 5',
    ('team', '334.0,200.0', 184),
    ('team', '307.0,185.0', 184),
    ('team', '286.3,172.0', 152),
    ('team', '265.7,159.0', 152),
    ('team', '245.0,146.0', 152),
    'wait 5',
    ('team', '227.5,125.5', 164),
    ('team', '210.0,105.0', 164),
    'wait 5',
    ('team', '194.0,107.5', 110),
    ('team', '178.0,110.0', 110),
    'wait 5',
    ('team', '162.5,120.0', 122),
    ('team', '147.0,130.0', 122),
    'wait 5',
    ('team', '135.0,146.5', 132),
    ('team', '123.0,163.0', 132),
    'waitfor log "C1M7: Play SS1 dialogue" 3000',
    'team',
    'shot welle9-c1m7-ss1.png',
    '# SS2: Bericht von Captain Barrie.',
    ('team', '113.5,187.0', 159),
    ('team', '104.0,211.0', 159),
    'wait 5',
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
    'wait 5',
    ('team', '223.0,428.5', 112),
    'wait 5',
    ('team', '236.0,457.0', 186),
    ('team', '244.0,479.0', 147),
    ('team', '255.0,505.0', 171),
    ('team', '263.0,520.5', 117),
    ('team', '271.0,536.0', 117),
    'wait 5',
    ('team', '290.5,550.5', 151),
    ('team', '310.0,565.0', 151),
    'wait 5',
    ('team', '331.0,564.0', 135),
    ('team', '352.0,563.0', 135),
    'wait 5',
    ('team', '375.0,549.5', 163),
    ('team', '398.0,536.0', 163),
    ('team', '414.5,526.0', 126),
    ('team', '431.0,516.0', 126),
    ('team', '452.0,506.0', 146),
    'wait 5',
    ('team', '469.0,481.0', 181),
    'wait 5',
    ('team', '490.0,492.0', 148),
    ('team', '505.5,501.0', 119),
    # Der Auslöser SS5 liegt auf dem Weg zu 505.5,501.0; die Strecke bis 521,510 führte das Team nach dem Auslöser noch
    # 20 m näher an den Tanker (er stand dann 20 bis 30 m vom Schwerpunkt, seine Flamme reicht 25 m, acht von zwölf fielen).
    'waitfor log "Tanker triggered" 3000',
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
    "      select special",
    "      order attack nearest:type:25",
    "    end",
    "  end",
    "  wait 10",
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
    ('SQUAD', '725,323', 398),
    ('SQUAD', '767,296', 243),
    ('SQUAD', '770,244', 253),
    ('SQUAD', '801,206', 240),
    ('SQUAD', '869,197', 323),
    ('SQUAD', '916,221', 256),
    ('SQUAD', '981,246', 328),
    ('SQUAD', '1038,308', 409),
    ('SQUAD', '1102,353', 365),
    ('SQUAD', '1043,403', 361),
    ('SQUAD', '1009,484', 407),
    ('SQUAD', '983,538', 287),
    ('SQUAD', '987,600', 296),
    ('SQUAD', '990,639', 197),
    ('SQUAD', '974,722', 392),
    ('SQUAD', '924,763', 308),
    ('SQUAD', '902,786', 166),
    ('SQUAD', '869,856', 361),
    ('SQUAD', '916,908', 330),
    ('SQUAD', '892,954', 252),
    ('SQUAD', '880,1000', 233),
    ('SQUAD', '875,1053', 258),
    'waitfor log "Spitters attacking Sigma5 triggered" 3000',
    'objectives',
    'team',
    'shot welle9-c1m7-ss8.png',
    '# Spucker im Umkreis von 40 m um (829, 1225) und (949, 1236) ausschalten.',
    ('SQUAD', '869,856', 874),
    ('SQUAD', '796,889', 373),
    ('SQUAD', '746,903', 252),
    ('SQUAD', '706,922', 219),
    ('SQUAD', '672,955', 233),
    ('SQUAD', '693,1007', 270),
    ('SQUAD', '681,1042', 188),
    ('SQUAD', '651,1086', 258),
    ('SQUAD', '686,1129', 267),
    ('SQUAD', '736,1171', 309),
    ('SQUAD', '794,1216', 350),
    ('SQUAD', '829,1227', 187),
    ('SQUAD', '829,1225', 600),
    ('SQUAD', '856,1220', 600),
    ('SQUAD', '806,1210', 600),
    ('SQUAD', '835,1203', 600),
    ('SQUAD', '829,1227', 600),
    ('SQUAD', '931,1242', 600),
    ('SQUAD', '948,1236', 600),
    ('SQUAD', '929,1251', 600),
    ('SQUAD', '960,1228', 600),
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
    'wait 60',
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
    out += [f"order follow unit:{u}" for u in ([int(x) for x in MEDIC_FOLLOWS.split(",")] if MEDIC_FOLLOWS else REAR)]
    out += [f"order heal unit:{u}" for u in range(LEADER, MEDICS[-1] + 1)]
    return out


def leg(sel: str, point: str, ticks: int, far: int, special: str) -> list[str]:
    """Eine Strecke. far: bis zu diesem Abstand (m) greifen die Raketen- und Granatwerfer im Gehen an. Vor dem Tanker an
    SS5 nur bis 60 m: ihre zehn Raketen je Werfer sind für den Tanker da, mit 90 m waren sie dort leer."""
    if STAY and sel == DESILVA:  # DeSilva und der Leutnant gehen nur, ohne Angriffsbefehl
        return ['waitfor state "eingabe_frei: ja" 9000', f"select {DESILVA},unit:{LEADER}", f"order move {point}",
                f"wait {ticks}"]
    # "team" und "SQUAD" sind die Soldaten ohne den Leutnant (er bekommt nie einen Angriffsbefehl, seit RST-4084 liefe
    # er dafür bis in Sichtweite des Ziels) und ohne die Sanitäter.
    choose = SQUAD if sel in ("SQUAD", "team") else "select " + sel
    follow = []
    if sel in ("SQUAD", "team"):
        if STAY and STAYING:
            pass
        elif LAG and len(POINTS) > LAG:
            follow += [f"select unit:{LEADER}", f"order move {POINTS[-1 - LAG]}"]
        else:
            for u in ([int(x) for x in LEADER_FOLLOWS.split(",")] if LEADER_FOLLOWS else REAR):
                follow += [f"select unit:{LEADER}", f"order follow unit:{u}"]
        follow += care()
    fire = [f"select {special}", "order attack nearest:fighter"]
    if HOLE_FIRE:  # the rocket carriers take out a bug hole before they shoot at single bugs
        fire = [choose, f'if cmd "nearest bughole sel {HOLE_FIRE}" "innerhalb: ja"', f"  select {special}", "  order attack nearest:bughole",
                "else", *["  " + x for x in fire], "end"]
    # Die Raketen sind gezählt (5 bis 10 je Werfer), ein Soldat mit leerem Werfer bleibt am Angriffsbefehl stehen: nach
    # dem Tanker schießen die Träger nur noch auf Spucker, sonst marschieren sie mit.
    attack = choose
    if SAVE and special == ROCKETS and sel in ("SQUAD", "team"):
        attack = "select " + ",".join(f"unit:{i}" for i in range(86, 97) if f"unit:{i}" not in ROCKETS.split(","))
        fire = [f'if cmd "nearest type:24 sel {far}" "innerhalb: ja"', f"  select {special}", "  order attack nearest:type:24", "end"]
        if SAVE == 2:  # EXP: no rocket at all until the spitter zones
            fire = ["wait 1"]
    rounds = math.ceil(ticks / 15) + 3
    out = [
        'waitfor state "eingabe_frei: ja" 9000',
        choose,
        *([f"order formation {FORMATION}"] if FORMATION else []),
        *([f"order behaviour {BEHAVIOUR}"] if BEHAVIOUR else []),
        f"order move {point}",
        *follow,
        # Jede Strecke beginnt mit zwei Runden Marsch (nur die Sonderwaffen feuern), damit ein Gegner, der nie angreift
        # und nicht zu erreichen ist, das Team nicht für immer festhält. Fünf Runden reinen Marschs waren schlechter:
        # die Träger der Sonderwaffen, die zurückbleiben und schießen, überleben, wer vorausgeht, fällt.
        f"repeat {MARCH}",
        f"  {choose}",
        f'  if cmd "nearest fighter sel {far}" "innerhalb: ja"',
    ]
    out += ["    " + x for x in fire] + ["  end", "  wait 15", "end"]
    if MARCH_EVERY:  # EXP: blocks of MARCH_EVERY combat rounds, then march on
        blocks = math.ceil(rounds / MARCH_EVERY)
        out += [f"repeat {blocks}"]
        rounds = MARCH_EVERY
        march_on = [choose, f"order move {point}", *follow, "wait 60"]
    head = len(out)
    out += [f"repeat {rounds}", f"  {choose}", f'  if cmd "nearest fighter sel {NEAR}" "innerhalb: ja"', f"    {attack}", "    order attack nearest:fighter"]
    out += ["    " + x for x in fire]
    out += [
        "    wait 20",
        "  else",
        f'    if cmd "nearest bughole sel {HOLE}" "innerhalb: ja"',
        f"      {attack}",
        "      order attack nearest:bughole",
        "      wait 20",
        "    else",
        f"      {choose}",
        f"      order move {point}",
        *["      " + x for x in care()],
        f"      {choose}",
        f'      if cmd "nearest fighter sel {far}" "innerhalb: ja"',
    ]
    out += ["        " + x for x in fire]
    out += ["      end", "      wait 15", "    end", "  end", "end"]
    if MARCH_EVERY:
        out += march_on + ["end"]
    return out


def clear(rounds: int) -> list[str]:
    """Die Spucker im Umkreis von 40 m um (829, 1225) und (949, 1236) ausschalten (Bedingung des Skripts für
    "Haul the brain away"): solange einer lebt, greift ihn das Team an."""
    out = [f"repeat {rounds}"]
    for zone in ("829,1225", "949,1236"):
        out += [f'  if cmd "nearest type:24 {zone} 40" "innerhalb: ja"', f"    {SQUAD}", "    order behaviour aggressive",
                f"    order move {zone}", "    wait 30", f"    order attack nearest:type:24", f"    select {ROCKETS}",
                "    order attack nearest:type:24", "    wait 40", *["    " + x for x in care()], "  end"]
    return out + ["  wait 10", "end"]


def build() -> str:
    out: list[str] = []
    far = FAR_BEFORE
    special = BEFORE  # EXP
    for item in ROUTE:
        if item == "CLEAR":
            out.extend(clear(CLEAR_ROUNDS))
        elif isinstance(item, str):
            out.append(item)
            if item == 'waitfor log "(pSSTask=00000002)" 3000':
                STAYING.append(1)
                if STAY:
                    out += [f"select unit:{LEADER}", "order stop"]
            if item == 'waitfor log "(pSSTask=00000001)" 3000':  # SS5 zu Ende, der Tanker ist tot
                far = FAR
                special = ROCKETS
        else:
            if item[0] in ("team", "SQUAD"):
                POINTS.append(item[1])
            out.extend(leg(*item, far, special))
    return "\n".join(out)


def main() -> int:
    text = build()
    if "--check" in sys.argv[1:]:
        return 0 if OUT.exists() and OUT.read_text(encoding="utf-8") == text else 1
    OUT.write_text(text, encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
