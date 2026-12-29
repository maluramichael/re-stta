"""A platoon with a full mod strike team for --platoon, made from one of your own (platoons/inplay.plt):
every empty strike team slot gets a copy of the first trooper, the four specialist slots become medics.

    uv run --no-project python -I tools/fill_platoon.py <game folder>/platoons/inplay.plt out.plt
"""
import re
import sys

# Save slots of the lines Unit<n> (engine/game_data/platoon_layout.h): 24 troopers, 4 specialists.
TROOPERS = [*range(36, 54), *range(58, 64)]
SPECIALISTS = [54, 55, 56, 57]


def fill(data: bytes) -> bytes:
    text = data[:-4].decode("latin-1")
    units = dict(re.findall(r"^Unit(\d+)=([^\r\n]*)", text, re.M))
    lieutenant = units[str(TROOPERS[0])]
    if not lieutenant:
        raise SystemExit(f"Unit{TROOPERS[0]} is empty, there is nobody to copy")
    for slot in TROOPERS + SPECIALISTS:
        line = units.get(str(slot)) or lieutenant
        if slot in SPECIALISTS:
            line = re.sub(r"ST_UNIT_TYPE_TERRAN_\w+", "ST_UNIT_TYPE_TERRAN_MEDIC", line, count=1)
        units[str(slot)] = line
    lines = "".join(f"Unit{n}={units[n]}\r\n" for n in sorted(units, key=int))
    text, found = re.subn(r"(?:^Unit\d+=[^\r\n]*\r\n)+", lambda _: lines, text, count=1, flags=re.M)
    if found != 1:
        raise SystemExit("no Unit lines in the file")
    body = text.encode("latin-1")
    return body + (sum(body) & 0xFFFFFFFF).to_bytes(4, "little")


if __name__ == "__main__":
    with open(sys.argv[1], "rb") as src:
        data = src.read()
    with open(sys.argv[2], "wb") as out:
        out.write(fill(data))
