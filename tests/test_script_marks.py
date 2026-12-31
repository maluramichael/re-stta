"""Jede Skriptmarke (kSignal...) der Missionsskripte hat einen Leser oder steht auf der Liste ohne Leser.

Die Liste tests/script_marks_unread.txt ist eine Sperrklinke: Neue Marken ohne Leser fallen durch, eine Marke mit
Leser muss aus der Liste raus. Neu schreiben: uv run --no-project python -I tests/test_script_marks.py --write
"""

import re
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENGINE = ROOT / "engine"
LIST = ROOT / "tests" / "script_marks_unread.txt"
DEFINITION = re.compile(r"\b(kSignal\w+)\s*=\s*\"([^\"]+)\"")


def unread_marks():
    sources = {
        p: p.read_text(encoding="utf-8")
        for p in ENGINE.rglob("*")
        if p.suffix in (".h", ".cpp") and "tests" not in p.relative_to(ENGINE).parts
    }
    marks = {name: value for text in sources.values() for name, value in DEFINITION.findall(text)}
    code = (line.split("//")[0] for text in sources.values() for line in text.splitlines())
    lines = [line for line in code if "kSignal" in line or '"' in line]
    unread = []
    for name, value in marks.items():
        word = re.compile(rf"\b{name}\b|\"{re.escape(value)}\"")
        sent = re.compile(rf"\bsignal\(\s*(?:host,\s*)?(?:{name}\b|\"{re.escape(value)}\")")
        # Only lines that contain the name or the quoted value can match `word`: the substring test skips the regexes
        # for all others (6 s to well under 1 s per push).
        quoted = f'"{value}"'
        mentions = [line for line in lines if name in line or quoted in line]
        # Gelesen: eine Erwähnung, die weder die Definition noch das Senden ist.
        if not any(word.search(sent.sub("", line)) and not DEFINITION.search(line) for line in mentions):
            unread.append(value)
    return sorted(set(unread)), len(marks)


class ScriptMarks(unittest.TestCase):
    def test_unread_marks_match_list(self):
        unread, total = unread_marks()
        self.assertGreater(total, 100, "keine Marken gefunden: Muster oder Pfad prüfen")
        listed = {s for s in LIST.read_text(encoding="utf-8").splitlines() if s and not s.startswith("#")}
        self.assertEqual(sorted(set(unread) - listed), [], "Marke ohne Leser: Leser bauen oder in die Liste eintragen")
        self.assertEqual(sorted(listed - set(unread)), [], "Marke hat jetzt einen Leser: aus der Liste streichen")


if __name__ == "__main__":
    if "--write" in sys.argv:
        head = "# Skriptmarken ohne Leser: nur Darstellung oder noch offen (tests/test_script_marks.py).\n"
        LIST.write_text(head + "".join(f"{m}\n" for m in unread_marks()[0]), encoding="utf-8", newline="\n")
    else:
        unittest.main()
