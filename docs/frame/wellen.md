# Frame: die Wellen X und 23 bis 26

Teil von [docs/frame.md](../frame.md).

## Welle X: der Rest, der per Hook original blieb (30.11.2026, #3174)

Bis Welle 22 blieben 57 Funktionen bewusst Originalcode: Startcode und Programmende, SEH und Unwinding, `_chkstk`, Small-Block-Heap samt Kern von malloc/free und `realloc`, ein 3-Byte-Fragment. Seit Welle X sind auch sie eigener Code. Damit war jede Funktion ersetzt, die Ghidra kannte (3439). Die Liste war aber unvollständig, siehe unten. Dateien `src/re/game/crt_rest_0.cpp` bis `crt_rest_4.cpp`.

Warum die alten Gründe nicht mehr gelten:

- **Zeitpunkt:** `stta.exe` schreibt am Einsprungpunkt zuerst die Originalbytes zurück und lädt dann `stta-re.dll` (`src/launcher/launcher.cpp`). Alle Hooks stehen, bevor irgendein Startcode der Exe läuft: kein Heap-Block im Umlauf, keine Datei offen, kein SEH-Rahmen gesetzt. Auch `entry` (0x54eb3a) ist damit per Hook ersetzbar; vorher hat der Stub den Hook beim Zurückschreiben überschrieben.
- **1:1 naked asm:** Jede der 56 Funktionen ist Befehl für Befehl aus dem Listing übernommen und per `verify2.py`, `flow.py` und `calls.py` gegen die Exe geprüft. Kein Compiler-Prolog, kein zusätzlicher Stapelrahmen: `_chkstk` verändert ESP wie das Original, Unwinder und Handler stehen in derselben SEH-Kette, der Heap arbeitet auf denselben Datenstrukturen und Globals. Nicht auf unsere eigene Laufzeit umgeleitet, weil Heap, Dateitabelle, errno und Locale der Exe-CRT von den übrigen C++-Fassungen weiter benutzt werden.
- **SEH-Rahmen:** Handler (`_except_handler3` 0x554460) und Scope-Tabellen (z.B. 0x55ca30 in `entry`, 0x55cba8 in 0x55323b) bleiben Exe-Adressen. Filter- und `__except`-Blöcke laufen im Original und setzen hinter den Hook-Bytes im Originalcode fort; das geht, weil der C++-Ersatz denselben Rahmen aufbaut. `RtlUnwind` bekommt als Ziel weiter die Exe-Adresse 0x554380 (`__global_unwind2`), der Epilog dort ist bytegleich.
- **Sprünge in die Hook-Bytes:** Für jede Funktion ist die ganze Exe nach Sprüngen, Calls und absoluten Werten auf +1 bis +4 durchsucht. Kein echter Treffer, alle Funde lagen mitten in anderen Befehlen.
- **Fragment 0x558e5d** (`XOR EAX,EAX` / `RET`, direkt dahinter beginnt 0x558e60): Der einzige Aufrufer 0x557b5e ist umgesetzt und ruft den C++-Ersatz direkt. `RE_HOOK` mit weniger als 5 Byte prüft nur die Bytes und patcht nicht (`src/re/hook.cpp`); `check_hooks.py` erlaubt das nur, wenn die Bytes die ganze Funktion abdecken.

**Nachtrag 30.11.2026: 469 Funktionen fehlten in der Ghidra-Liste.** Die 3439 Funktionen deckten nur 818.886 von 1.420.460 Byte `.text` ab. Die Bestandsaufnahme zu #3175 (`work/x_inventory.txt`, Hülle aller Rückrufe per Ghidra-Skript) fand 469 weitere Funktionen mit rund 546 KB, die Ghidra nie angelegt hat, weil sie nur als Direktwert im Code vorkommen: Rückrufe für `table_entry_call`, `list_foreach_*`, `event_insert_*`, DLGPROCs, `ini_read_section`, dazu CRT-Teile wie `_except_handler3` (0x554460) und `__initstdio` (0x555abc). Sie liefen die ganze Zeit im Original, aufgerufen aus umgesetztem Code. Ihre Anfänge stehen in `symbols/nvidia-StarshipTroopers-entries.txt`, `ghidra/CreateFunctions.java` legt sie beim Import an. Neuer Stand laut `tools/progress.py`: 3439 von 3908 Funktionen, 60 % der Byte. Außerdem laufen weiter Originalbytes, wo Scope-Tabellen, Rücksprungziele oder Datentabellen im Codeabschnitt hinzeigen (Schritt 1 des Plans in `docs/architektur.md`).

Offen: Spieltest (Build-Rechner war gesperrt) und Gegenprobe mit `-Off` der neuen Namen. Die Exe läuft weiter im Prozess der Original-Exe; Globals, Tabellen und Ressourcen übernimmt erst #3175.

## Welle 23: die ersten 294 der fehlenden Funktionen (30.11.2026, #3170, #3174)

294 der 467 Funktionen, die in der Ghidra-Liste fehlten, sind umgesetzt: 141 kleine Rückrufe bis 100 Byte (`text_w23_1.cpp`), 132 größere Rückrufe, Nachrichtenempfänger der Missionsskripte und Zeichenrückrufe (`text_w23_2.cpp` bis `text_w23_7.cpp`, meist naked asm 1:1, Sprungtabellen als cmp/je-Ketten), 21 CRT-Funktionen (`crt_w23.cpp`: `_except_handler3` 0x554460, `__initstdio` 0x555abc, `__except`-Blöcke mit eigener Kopie des Rests ihrer Elternfunktion, x87-Hilfen mit Registerkonvention). Stand laut `tools/progress.py`: 3733 von 3906 Funktionen, 65 % der Byte.

Weggelassen, mit Grund:
- 0x4038f0: springt mit EDX als Registerargument in 0x4038fc (schon umgesetzt).
- 0x54d7bb (1 Byte, `RET`), sechs `__except`-Filter mit 4 Byte (`push 1 / pop eax / ret`: 0x55334b, 0x5533ff, 0x55364d, 0x559386, 0x5593f5, 0x55bc79): kürzer als ein JMP, direkt dahinter beginnt der nächste Block. Nur über Scope-Tabellen erreichbar; ein Fragment-Hook wie bei 0x558e5d hilft hier nicht, weil kein umgesetzter Aufrufer den C++-Ersatz direkt ruft.
- 0x551fdd: die x87-Tabelle 0x5ad790 zeigt auf +2. 0x55bc7d: `jmp 0x55bc80` aus 0x55bc3c trifft +3.
- 0x559970 und 0x5599e0 sind Daten (DirectInput-Formate), keine Funktionen; aus `symbols/nvidia-StarshipTroopers-entries.txt` entfernt.

Geprüft: Build, `re_tests`, `check_hooks.py`, `work/check_retn.py`, Missionslauf (Wegmarke bei 95 s) und Gegenprobe mit den 294 Namen aus.

Grenze der Prüfung: Der Missionslauf deckt Hauptmenü, Training und die ersten Sekunden des Einsatzes ab. Funktionen aus Kampagnenmissionen (`c1m1d_*`, `c3m5_*`), Sound-Lautstärke oder Mehrspieler laufen dabei nicht; für sie belegt nur `check_hooks.py` die Adresse und der C++-Ersatz die Bytes.

## Welle 24: die übrigen 163 großen Rückrufe (30.11.2026, #3170)

Die restlichen 163 Funktionen aus der Liste der fehlenden (806 bis 13130 Byte, zusammen rund 474 KB, meist Nachrichtenfunktionen von Tabelleneinträgen) sind als naked asm 1:1 umgesetzt, in `text_w24_1.cpp` bis `text_w24_12.cpp`. Diesmal im Stapel statt je Funktion: `work/asm24/batch.py` (Listing je Funktion, Callee-Namen aus `src/re/game`) und `work/asm24/emit.py` (Dateien schreiben, prüfen). Namen: `entry_<id>_message_<adresse>`, wenn die Fundstelle im Code die Funktion als Tabelleneintrag `<id>` registriert, sonst ein schon vorhandener Name oder `fn_<adresse>`. Der Kommentar je Funktion nennt Fundstelle, Aufgerufene, Texte und die Zahl der Sprungtabellen.

Ghidra hatte in drei Funktionen Code ausgelassen (Ziele von Sprungtabellen in 0x465cd0 und 0x454b10, Code hinter einem Call in 0x454b10, dort zusätzlich ein falsch ausgerichteter Befehl der Analyse bei 0x454c5b). `ghidra/Disassemble.java` disassembliert solche Stellen und nimmt sie in den Funktionsrumpf auf, Aufruf mit Adressen oder Bereichen (`0x454c52-0x454c6e` leert vorher).

Je Funktion geprüft: `verify3.py` (Befehl für Befehl gegen die Exe, alle Sprungtabelleneinträge), `flow2.py` (ECX/EDX/Flags nach Calls, FPU-Tiefe), `calls.py` (jeder Call auf das Symbol der richtigen Adresse), Sprünge von außen auf +1 bis +4 (keine). 163 von 163 ohne Befund. Dafür nachgezogen: `test r,r` mit vertauschten Operanden (MSVC kodiert das ModRM umgekehrt), Stringbefehle (`repne scasb`, `movsw`), Grenze einer Sprungtabelle in EBX (0x40e1c0, 0x410cf0: `MOV EBX,0x5`), float-Rückgaben aller Aufgerufenen aus den Signaturen im Repo, ST-Argumente von `__ftol`, `_CIpow`, `asin` und `acos` (alle selbst naked 1:1), `MUL` schreibt EDX, `PUSH ECX` als Platz für `FSTP double`.

Geprüft im Spiel: Missionslauf mit 3895 von 3896 ersetzten Hooks (Wegmarke bei 95 s, sauberes Ende, keine FEHLER) und Gegenprobe mit den 163 neuen Namen aus (dieselbe Szene). Stand laut `tools/progress.py`: 3896 von 3906 Funktionen, 99,99 % der Byte. Grenze wie bei Welle 23: Die meisten dieser Rückrufe gehören zu Kampagnenmissionen und laufen im Missionslauf nicht; für sie belegen nur Bytevergleich und `check_hooks.py` den C++-Ersatz.

Die zehn Stücke aus Welle 23 folgen in Welle 25.

## Welle 25: die letzten zehn Stücke, Zeiger statt JMP (30.11.2026, #3170, #3174)

Damit ist jede Funktion der Exe eigener Code: 3906 von 3906 laut `tools/progress.py`. Die zehn Stücke, die Welle 23 mit Grund ausgelassen hatte, stehen in `crt_w25.cpp`, 0x4038f0 in `text_40.cpp`. Alle Rümpfe sind per dumpbin Byte für Byte gegen die Exe verglichen. Abweichend sind nur die zwei Weitersprünge (0x4038f0 nach `path_append_4038fc`, 0x551fdd nach dem Eingang +2) und der Aufruf von `crt_abort` über den Zeiger.

Neu ist `RE_REDIRECT(zeiger, funktion, alter_wert, owner)` (`src/re/re.h`, `src/re/hook.cpp`): Ein Zeiger in einer Datentabelle wird beim Laden auf den C++-Ersatz umgebogen, aber nur, wenn er noch den Originalwert hat. Er geht per `STTA_RE_OFF` mit dem `RE_HOOK` namens owner aus. Im Log steht dann "umgeleitet Zeiger ...". Das ist für Stücke gedacht, die kein JMP ersetzen kann. Die Fundstellen hat eine Suche über die ganze Exe ergeben (alle 4-Byte-Werte und rel8/rel32-Sprünge auf +0 bis +4, `work/asm24/refs10.py`):

| Stück | Art | Verweise | Lösung |
|---|---|---|---|
| 0x4038f0 | 12 Byte, springt mit EDX in 0x4038fc | nur Direktwert | JMP-Hook, naked mit `jmp path_append_4038fc` (naked, liest EDX) |
| 0x54d7bb | `ret` (1 Byte) | `.data` 0x5ad74c, 0x5ad750 | Fragment-Hook, beide Zeiger umgebogen |
| 0x55334b, 0x5533ff, 0x55364d, 0x559386, 0x5593f5, 0x55bc79 | `__except`-Filter `push 1 / pop eax / ret` | je ein Filterfeld einer Scope-Tabelle in `.rdata` (0x55cbac, 0x55cbb8, 0x55cbc4, 0x55d03c, 0x55d048, 0x55e950) | Fragment-Hook, Filterfeld umgebogen |
| 0x551fdd | x87-Hilfe mit zwei Eingängen | `.data` +0: 0x5ad7b0, 0x5ad7b4, 0x5ad7bc; +2: 0x5ad798, 0x5ad7a8, 0x5ad7c8 | JMP-Hook auf +0, alle sechs Zeiger umgebogen (+2 auf `crt_fp_round_add_noswap_551fdf`) |
| 0x55bc7d | `__except`-Handler von `crt_terminate_55bc3c` | Scope-Tabelle 0x55e954, `jmp short` aus 0x55bc77 auf +3 | JMP-Hook. Der Sprung auf +3 kommt nur aus dem Original von `crt_terminate_55bc3c`, dessen C++-Ersatz eine eigene Kopie ab 0x55bc80 hat |

Der Scan-Treffer auf 0x559386+1 (0x5593a9) liegt mitten in einem PUSH, er ist kein Sprung. Wer `crt_terminate_55bc3c` per `STTA_RE_OFF` ausschaltet, muss `crt_terminate_handler_55bc7d` mit ausschalten.

Geprüft: Build, `re_tests`, `check_hooks.py`, `work/check_retn.py`, Missionslauf mit 3898 JMP-Hooks, acht geprüften Fragmenten und 18 umgeleiteten Zeigern (Wegmarke 95 s, keine FEHLER), Gegenprobe mit den zehn Namen aus (dieselbe Szene). Grenze: Filter und Handler laufen nur bei einer Ausnahme, die x87-Hilfe nur bei einer Gleitkomma-Ausnahme. Für sie belegen Bytevergleich und die Prüfung der Zeiger beim Laden den C++-Ersatz, nicht der Spieltest.

## Welle 26: Wo läuft noch Originalcode? (30.11.2026, #3170, #3174)

Nach Welle 25 hatte jede Funktion aus Ghidras Liste einen C++-Ersatz. Offen war, ob trotzdem noch Bytes der Exe ausgeführt werden: über Code, den Ghidra keiner Funktion zugeordnet hat, über Tabellen in `.data`/`.rdata`, die mitten in Rümpfe zeigen, oder über Direktwerte im C++-Ersatz. Vier Prüfungen:

- `work/gaps.py`, `work/gaps2.py`: Code in `.text` außerhalb jedes Ghidra-Rumpfs (rund 3,6 KB, siehe unten).
- `work/srcrefs.py`: jeder Direktwert im C++-Ersatz (`src/re`, `.cpp` und `.h`), der auf `.text` zeigt und kein RE_HOOK-Eingang ist. Übrig bleiben nur Bytetabellen der Sprungtabellen-Ersatzketten (Lesen, kein Code), zwei Zahlen (`0x402000` in einem Deskriptor, `0x420000` als Größe) und `push 0x554380` (siehe unten).
- `work/seh.py`: alle Scope-Tabellen der Exe (`push tabelle` vor `push 0x554460` = `_except_handler3`, genau fünf: 0x55ca30, 0x55cba8, 0x55cbc0, 0x55d038, 0x55e940), jeder Filter und Handler muss RE_HOOK-Eingang oder umgebogen sein. Ergebnis: 0 offen.
- Die beiden Verteiler mit `jmp dword ptr [ebx]` (`__trandisp1`, `__trandisp2`, `crt_55a.cpp`) springen über die Tabellen 0x5ad770, 0x5ad780, 0x5ad7d0: alle Einträge 0x5ad790 bis 0x5ad7cc sind Hook-Eingänge oder seit Welle 25 umgebogen. `work/reach.py` (alle 4-Byte-Werte außerhalb `.text`) taugt nur als Grobsuche: auch auf Befehlsanfänge beschränkt bleiben 373 Zufallstreffer (ASCII, runde Zahlen wie 0x430000).

Gefunden und behoben:

| Stelle | Problem | Lösung |
|---|---|---|
| `crt_54.cpp`, Kerne von acos/asin (0x54e1dd, 0x54e3ad) | `push 0x55216e; ret` in den gemeinsamen Epilog, ein Stück von 0x54e3ad ohne Hook | Epilog (5 Befehle) in beiden Kernen als Kopie |
| `crt_55a.cpp`, `crt_two_arg_error_handling_552070` | `push 0x552090; ret` mitten in den Rumpf von 0x552087 | gemeinsamer Körper 0x552090 bis 0x5520c2 als Kopie |
| Scope-Tabelle 0x55ca30, Filter 0x55ca34 | zeigte auf 0x54ec11 im Rumpf von `crt_entry_54eb3a` | `crt_entry_filter_54ec11` (`crt_w25.cpp`), Zeiger umgebogen |
| Scope-Tabelle 0x55e940, Handler 0x55e948 | zeigte auf 0x55bc8d (`jmp abort`) im Rumpf von 0x55bc7d | `crt_terminate_finally_55bc8d`, Zeiger umgebogen |

`push 0x554380` in `crt_rest_2.cpp` (globales Abwickeln) ist der TargetIp-Parameter von `RtlUnwind`. Auf x86 wird er nicht benutzt: In Wine (`dlls/ntdll/signal_i386.c`, `__regs_RtlUnwind`) kommt `targetIp` im Rumpf nicht vor, die Funktion endet mit `NtContinue` auf dem beim Aufruf eingefangenen Kontext, also hinter dem `call` im C++-Ersatz.

Die Code-Lücken außerhalb der Ghidra-Rümpfe:

- Spielcode 0x420c6e bis 0x420ce5: Ziele der Sprungtabelle 0x4212bc in `unit_anim_event_cb_420a00`. Der C++-Ersatz hat sie schon (Label `L_420c6e`, `text_42.cpp`).
- Spielcode 0x444971 bis 0x444a50: die letzten vier Einträge der dritten Liste in `fn_444590`. Ghidras Rumpf endet bei 0x444970, der C++-Ersatz (`text_44.cpp`) enthält sie.
- 0x54ec52 (`pop ecx; pop ecx; ret`) und 0x54ec78 (`ret`): Reste hinter dem nicht zurückkehrenden `_exit` in 0x54ec30 und 0x54ec55.
- 0x554458 (`VC20XC00`) und ab 0x55996c: Daten.
- Toter CRT-Code ohne jeden Verweis (rel32 aus ganz `.text` per `work/relrefs.py`, Datenzeiger per `work/reach.py`, C++-Ersatz per `work/srcrefs.py`): 0x54e1d4, 0x54e290, 0x54e3a4, 0x551f93, 0x551fab bis 0x551fdc, 0x552063, 0x5520d0, 0x552115, 0x5521a5, 0x5524b0 bis 0x552cb5 (FDIV-/FPREM-Hilfen mit Tabelle 0x5adc5e), 0x552f6e bis 0x55323a, 0x554412, 0x55bb6c. Sie sind seit Welle 26b eigene Funktionen mit C++-Ersatz (unten).

Neu ist der Prüfmodus `STTA_RE_POISON=<datei>` (`tools/run.py --poison work/bodies.txt`): Nach dem Setzen der Hooks füllt `re::poison_bodies` (`src/re/hook.cpp`) jeden Rumpf einer ersetzten Funktion mit 0xCC, außer dem JMP am Eingang. Führt das Spiel danach noch Originalcode aus, hält es an genau dieser Adresse an. Die Bytetabellen, die der C++-Ersatz liest, liegen alle außerhalb der Rümpfe (geprüft). Missionslauf damit: 3946 Bereiche, 1 341 292 Byte vergiftet, Trainingseinsatz bei 95 s erreicht wie ohne. Grenze: Das belegt nur die Wege, die der Lauf nimmt; Ausnahme- und Fehlerpfade belegen die statischen Prüfungen oben.

### Welle 26b: der tote CRT-Code als eigene Funktionen

34 neue Funktionen in `symbols/nvidia-StarshipTroopers-entries.txt` (Eingänge per `work/w26/entries.py`: Stückanfang, Aufrufziel oder Befehl nach `ret`/`jmp`/`int`, der kein Sprung- und kein Tabellenziel ist). Neu ist `symbols/nvidia-StarshipTroopers-disasm.txt`: `ghidra/import_binary.py` gibt die Adressen nach `CreateFunctions` an `ghidra/Disassemble.java`, das den Code disassembliert und dem Rumpf der Funktion davor zuschlägt. Darin stehen die 64 Ziele der Tabelle 0x5adc5e (Rumpf von 0x5525c7), die fünf Ziele der Tabelle 0x4212bc (0x420a00), 0x444971 bis 0x444a50 (0x444590, dort lag ein falsch ausgerichteter Befehl der Analyse, darum als Bereich) und die Reste 0x54ec52, 0x54ec78. Danach meldet `work/gaps.py` keine Code-Lücke mehr, nur Zeigertabellen, `VC20XC00` und den Datenblock ab 0x55996c.

Nenner neu: 3940 Funktionen, 1 364 327 Byte (vorher 3906 und 1 360 769). Die 34 stehen in `src/re/game/crt_w26.cpp`, erzeugt von `work/w26/emit.py` aus dem dumpbin-Listing der Exe: naked asm 1:1, Aufrufe auf andere C++-Fassungen über `re::orig`-Zeiger mit deren Namen, Aufrufe untereinander direkt, Ziele mitten in fremden Rümpfen als lokale Kopie alles von dort Erreichbaren (`X0_…`), Durchfall ans Rumpfende als Sprung (0x54e1d4 und 0x54e3a4 fallen in die Kerne 0x54e1dd und 0x54e3ad), die Tabelle 0x5adc5e als `cmp/je`-Kette. `fdiv st, st(0)` und `fdivr st, st(0)` übersetzt cl als `DC F8`/`DC F0` statt `D8 F0`/`D8 F8`; gleiche Wirkung, trotzdem per `_emit` mit den Originalbytes. `emit.py verify` vergleicht Befehl für Befehl mit dem Objekt: 34 von 34 ohne Befund. Die Namen beschreiben das Verhalten (z.B. `crt_fdiv_chk_5524b0`, `crt_in_local_unwind_554412`, `crt_eh_prolog_55bb6c`); Function ID hat diese Stellen nicht erkannt, CRT-Originalnamen sind darum nicht belegt. 0x553235 (`fpatan`) und 0x553238 (`fptan`) sind mit 3 Byte Fragmente.

Geprüft: Build, `re_tests`, `check_hooks.py`, `work/check_retn.py`, `work/srcrefs.py` und `work/seh.py` wie oben, Giftlauf mit den neuen Rümpfen (3979 Bereiche, 1 344 690 Byte, 3930 JMP-Hooks und 10 Fragmente, Einsatz bei 95 s), Gegenprobe mit den 34 Namen aus (dieselbe Szene). Der Spieltest kann diese Funktionen nicht belegen, weil nichts sie aufruft; das belegen Bytevergleich und die Verweissuchen.

Grenzen: `emit.py verify` vergleicht Befehle und Operanden, bei Sprüngen nur, dass beide Seiten springen. Welches Label auf welches Ziel zeigt, die Kopien `X0_…` und die Zuordnung Index zu Ziel der Kette für 0x5adc5e stimmen durch die Erzeugung aus dem Listing, nicht durch einen eigenen Vergleich. `symbols/nvidia-StarshipTroopers-disasm.txt` enthält nur die Stellen aus Welle 26; die Argumente der Welle-24-Läufe (Tabellenziele in 0x465cd0 und 0x454b10, Code hinter einem Call in 0x454b10, Bereich 0x454c52-0x454c6e) sind nicht mehr vollständig herzuleiten. Ein frischer Import ohne `--symbols-only` muss sie neu ermitteln (`work/gaps.py` zeigt sie dann als Lücken). Giftlauf mit `-Close`: alle fünf Testklicks, nach WM_CLOSE sauber beendet, kein Absturzeintrag im Anwendungsprotokoll; damit ist auch der Ausstieg (Streams leeren, atexit, `_exit`) ohne Originalcode gelaufen.
