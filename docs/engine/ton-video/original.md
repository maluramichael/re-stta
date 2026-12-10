# Subsystem Ton, Musik, Sprache und Videos (Spezifikation für den Neubau): Zweck, Formate, Verhalten (1 bis 3)

Teil von [docs/engine/ton-video.md](../ton-video.md).

## 1. Zweck und Grenzen

Im Original:

- **Ton** läuft vollständig über FMOD 3.20 (`fmod.dll`, 72,5 KiB). Die Exe importiert 39 Funktionen aus `fmod.dll` (IAT `0x55c238` bis `0x55c2d0`, Liste in Abschnitt 3.1), prüft beim Start die Version gegen 3.2 (`0x55c924`) und mischt alles in Software oder über DirectSound-Hardwarekanäle. Eigener Code der Exe liegt fast ganz im Block `0x4f3ab0` bis `0x4f5880` (Präfixe `sound_`, `sample_`, `music_`, `voice_`).
- **Musik** sind WAV-Ströme (`FSOUND_Stream_OpenWav`), höchstens 30 Stromplätze, praktisch spielt einer.
- **Sprache** gibt es in drei Arten: Briefings und Funksprüche als "Dialog" (eigene Lautstärke, Absenken der übrigen Lautstärken), Einheitenrufe als "SAY" (positioniert, Lautstärke der Effekte), Missionsdialoge als normale Effekte.
- **Videos** (drei AVI-Dateien, Indeo 5) spielt nicht die Exe, sondern der Renderer `D3D.dll` über DirectShow (`AMMultiMediaStream`, `0x10015250`) auf eine DirectDraw-Oberfläche; der Ton der Videos geht über den Standard-Audio-Renderer von DirectShow, nicht über FMOD.

Grenze des Subsystems im Neubau (Vorschlag): alles von der Datei bis zum Lautsprecher bzw. bis zum fertigen Videobild in einer Textur. Nicht dazu gehören:

| Nachbar | Was er liefert oder braucht | Beleg |
|---|---|---|
| Plattform (`engine/platform`) | `AudioDevice` (Ausgabe int16, Rückruf im Ton-Thread), Zeit, später Mutex/Thread | `engine/platform/platform.h` |
| Dateischicht (`core/files.h`, geplant) | Öffnen ohne Groß-/Kleinschreibung, CD-Präfix | nur 96 von 943 Pfaden der Exe-Tabellen treffen die Schreibweise auf der Platte (Messung 30.11.) |
| Lokalisierung | Endung der aktiven Sprache (`eng`, `ger`, `spa`, `fre`) | `docs/locale.md`, `localized_sound_path` in `text_4f_w151.cpp` |
| Optionen | Lautstärken, Qualität, Hardware-Schalter | `options_defaults` `0x402f10`, `options_apply` `0x402fe0` |
| Start und Schleife | Startschalter `sound`, `sounddevice`, `soundsoftwareonly`, `soundsetlatency`, `nomovies`, Init-Reihenfolge | `docs/start-und-schleife.md` |
| Oberfläche (Front End) | Knopfklicks, Bildschirmmusik, Filmbildschirm `0x32`, Blende mit Ton | `entry_32_message_52d1a0`, `0x403b00`, `0x52abf0` |
| Welt, Einheiten, Missionen | Wer welchen Effekt wann spielt (395 Aufrufer von `0x4f4870`), Rufe der Einheiten, Ende-Nachricht `0x1413`, Musik je Einsatz | `progress/nvidia-StarshipTroopers-functions.csv` |
| Renderer (OpenGL) | Kameramatrix für den Hörer, Textur für das Videobild | `sound_listener_update_4f4f60`, `entry_32_message_52d1a0` |
| Profile (Einheiten) | Sprachgruppe je Porträt | Tabelle `0x592488` (Abschnitt 2.6) |

## 2. Dateien und Formate

### 2.1 Bestand der Installation (gemessen 30.11. in `D:/Games/stta/restta`)

| Pfad | Dateien | Byte | Inhalt |
|---|---|---|---|
| `sound/sounddef.txt` | 1 | 40 967 | Parameter der 812 Effekte (2.3) |
| `sound/effects/` | 572 | 40 254 761 | bugs 217, environments 14, frontend 68 (darin die Briefings), ss sounds 13, structures 46, troopers 113, vehicles 21, weapons 80 |
| `sound/missions/c1m1` bis `c3m7` | 244 | 31 999 560 | Missionsdialoge und Ereignisse, 21 Ordner |
| `sound/music/` | 18 | 87 827 537 | Musik, alle Stereo 44,1 kHz |
| `sound/profiles/` | 216 | 3 451 771 | Stimmen der Soldaten (generic toughguy 57, generic hardgal 61, generic 22, generic characters 25, generic male 8, generic female 8, ensigns 34) und eine Datei `" fem tacfighter.wav"` mit führendem Leerzeichen direkt im Ordner |
| `fmv/hasbro logo.avi` | 1 | 2 486 800 | Video 0 |
| `fmv/bluetongue logo.avi` | 1 | 4 085 778 | Video 1 |
| `fmv/starship troopers.avi` | 1 | 25 206 814 | Video 2 (Intro) |
| `fmod.dll` | 1 | 74 240 (72,5 KiB) | FMOD 3.20, 175 Exporte (`objdump -p`); wird im Neubau nicht benutzt |

Statisch verweisen die Tabellen der Exe auf 940 verschiedene Tondateien (Effekte, Musik, Sprachgruppen), alle vorhanden. 110 WAV-Dateien auf der Platte stehen in keiner statischen Tabelle (bugs 23, troopers 21, weapons 16, generic hardgal 13, ...); ob die zur Laufzeit gefüllte Sprachgruppe 2 (2.6) welche davon nutzt, ist offen.

### 2.2 WAV (alle 1050 Tondateien)

Gemessen mit eigenem Parser über alle Dateien (`wavscan`, Werkzeug nicht im Repo):

- **Alle 1050 Dateien sind Microsoft ADPCM** (`wFormatTag` 2, 4 Bit), keine einzige PCM-Datei. `fmt `-Block immer 50 Byte (18 + 32: 2 Byte `cbSize`, `wSamplesPerBlock`, `wNumCoef` = 7, sieben Koeffizientenpaare). Die Koeffizienten sind in allen Dateien die Standardwerte `(256,0) (512,-256) (0,0) (192,64) (240,0) (460,-208) (392,-232)`.
- Formate: mono 11 025 Hz (515 Dateien, `nBlockAlign` 256, 500 Samples je Block), mono 22 050 Hz (471, 512, 1012), mono 44 100 Hz (40, 1024, 2036), stereo 44 100 Hz (22, 2048, 2036; darunter alle 18 Musikstücke), stereo 22 050 Hz (2, 1024, 1012).
- Blockfolge immer `fmt `, `fact` (4 Byte, Zahl der Samples je Kanal), `data`; danach bei 397 Dateien weitere Blöcke (`LIST`/`INFO`, `cue `, `smpl`).
- **Falle:** Bei 187 Dateien hat `data` eine ungerade Länge ohne das von RIFF verlangte Füllbyte; der folgende Block beginnt direkt dahinter. Ein RIFF-Leser, der nach `data` weiterliest, verrutscht dort um ein Byte (Beispiel `effects/frontend/c1m1abriefing.wav`, `data` 422 501 Byte). Der Neubau liest nur bis einschließlich `data` und ignoriert den Rest.
- 14 Dateien haben einen `smpl`-Block mit einer Schleife (Beispiel `effects/environments/moanwind.wav`). Die Endwerte passen nicht zur Samplezahl aus `fact` (124 096 gegen 61 848, zweimal `0xffffffff`), sie stammen vermutlich aus der Bearbeitung vor der Kompression. Ob FMOD 3 sie auswertet, ist nicht geprüft; geschleift wird im Spiel über das Modus-Bit 2 der Tabellen (2.4), immer das ganze Sample.
- Gesamtdauer laut `fact`: 8 704 s (2,4 h). Längste Dateien: `music/c1 pm.wav` 233,9 s, `music/c3 pm.wav` 168,0 s, Briefing `effects/frontend/c3m4 briefing.wav` 129,4 s. Kürzeste: 0,045 s.

Feldtabelle `fmt ` (Microsoft ADPCM, alle Werte little endian):

| Offset im Block | Typ | Bedeutung | Werte in der Installation |
|---|---|---|---|
| 0 | u16 | `wFormatTag` | immer 2 |
| 2 | u16 | Kanäle | 1 oder 2 |
| 4 | u32 | Abtastrate | 11025, 22050, 44100 |
| 8 | u32 | Byte je Sekunde | (nicht ausgewertet) |
| 12 | u16 | `nBlockAlign` | 256 * Kanäle * (Rate / 11025) |
| 14 | u16 | Bit je Sample | 4 |
| 16 | u16 | `cbSize` | 32 |
| 18 | u16 | Samples je Block | 500, 1012, 2036 |
| 20 | u16 | Zahl der Koeffizientenpaare | 7 |
| 22 | 7 x (i16, i16) | Koeffizienten | Standardsatz |

Dekodierregel MS ADPCM (öffentliche Microsoft-Spezifikation, kein Spielinhalt): Blockkopf je Kanal Prädiktorindex (u8), Delta (i16), Sample 1 (i16), Sample 2 (i16), bei Stereo verschränkt; danach Nibbles, oberes Nibble zuerst, bei Stereo abwechselnd links/rechts. Letzter Block kürzer, Samplezahl aus `fact` begrenzt.

### 2.3 `sound/sounddef.txt`

Text, CRLF, 820 Zeilen. Kopf aus Kommentarzeilen (`;`), dann ein INI-Abschnitt `[SoundEffectRunTimeBindingData]` mit 812 Zeilen `File<n>=<prio>,<vol>,<min>,<max>,<anzahl>   ;<NAME>`. Der Kopf nennt nur vier Spalten ("Priority,Volume,Min Distance,Max Distance"), die fünfte ist die Höchstzahl gleichzeitiger Instanzen (Beleg unten).

Lesen im Original (`sound_init_4f3ab0` `0x4f3ab0`, belegt): Pfad `sound/sounddef.txt` (`0x586038`) über `working_dir_copy_533c60` vor das Arbeitsverzeichnis, für `n = 0, 1, ...` `GetPrivateProfileStringA("SoundEffectRunTimeBindingData", "File%d", "", puffer, 0x400, pfad)` und `sscanf(puffer, "%d,%d,%f,%f,%d")` (`0x585fc0`). Der Kommentar `;NAME` bleibt im Wert stehen und stört `sscanf` nicht. Fehlt ein Schlüssel oder liefert `sscanf` nicht 5 Werte: `bt_fatal` ("missing entry" `0x585ea8` bzw. "Parameters ... are broken" `0x585ef8`) und Ton-Init scheitert. Ende nach dem Eintrag, dessen Ziel an `0x59e210` stößt, also nach genau 812 Einträgen ("Sounds successfully bound!" `0x585f9c`).

| Spalte | Typ | Ziel im Tabelleneintrag (2.4) | Verwendung | Werte (Messung) |
|---|---|---|---|---|
| 1 | int | `+0x0c` Priorität | FMOD-Sample-Vorgabe, wenn das Sample Modus `0x1000` hat und nicht schleift (`sound_effect_load_4f42d0`); bei Schleife fest 230 (`0xe6`) | 50 (76x), 150 (121x), 180 (83x), 190 (71x), 200 (460x), 255 (1x) |
| 2 | int | `+0x10` Lautstärke 0..255 | Startlautstärke = Wert * Gruppenlautstärke (`sound_sample_play_4f4910`) | 80 bis 255 |
| 3 | float | `+0x14` Mindestabstand | `FSOUND_Sample_SetMinMaxDistance(s, min, 1e9)` bei Modus `0x1000` | 1 bei 2D, sonst 10 bis 100 |
| 4 | float | `+0x18` Reichweite | Ausschluss beim Start (Abstand zum Hörer > Reichweite: nicht spielen) und Merker "3D-Pflege nötig" (`sound_3d_update_4f4df0` überspringt Kanäle mit 0) | 0 bei 2D, sonst bis 2000; 21 verschiedene Werte |
| 5 | int | `+0x1c` Höchstzahl | Zähler `0x5b92b0[id]` muss darunter liegen (`sound_play_slot` in `text_4f.cpp`, Aufrufer `0x4f4870`/`0x4f4b70`) | 1 (29x), 2 (302x), 3 (59x), 4 (21x), 5 (6x), 6 (5x), 10000 (390x, praktisch unbegrenzt) |
| Kommentar | Text | keiner | Symbolname, z.B. `BUTTON_CLICK1` (File52), `COMMON_EXPLOSION_3` (File791) | 812 Namen |

Der Neubau übernimmt die Spalten wie oben und liest den Kommentar als Symbolnamen mit (nützlich für Log und Tests). Fehlende oder kaputte Zeilen: Warnung und Vorgabewerte statt Abbruch (Abweichung, siehe 3.9).

### 2.4 Tabellen in der Exe (keine Datei der Installation)

Die Pfade, Modi und Ladegruppen der Töne stehen nicht in einer Spieldatei, sondern im Datenabschnitt der Exe (belegt durch Auslesen von `StarshipTroopers.exe`, Werkzeug `tv.py`, nicht im Repo). Der Neubau braucht diese Daten; wie sie in die Engine kommen, ist offene Frage 1 (Abschnitt 7).

**Effekttabelle** `0x597c78`, 812 Einträge zu `0x20` Byte (Index = Effekt-ID = `File<n>` der `sounddef.txt`):

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | `char*` | relativer Pfad, z.B. `SOUND/Effects/FrontEnd/C1M1abriefing.wav` (ID 0) | `sound_effect_path_4f4170` |
| `+0x04` | u32 | FMOD-Modus: `0x2000` (331x), `0x1000` (433x), `0x1002` (44x), `0x2002` (4x) | an `FSOUND_Sample_LoadWav` (`0x4f42d0`) |
| `+0x08` | u32 | Ladegruppen-Maske (Bits 2 bis 29 belegt, Bit 2 bei 331 Einträgen, Briefings 0) | `sound_table_597c80_by_mask_4f4550`, `sample_free_by_mask_4f4590` |
| `+0x0c` bis `+0x1c` | | Spalten 1 bis 5 aus `sounddef.txt` (2.3), zur Laufzeit gefüllt | `0x4f3ab0` |

Modus-Bits: `0x1000` heißt "positionierter 3D-Ton" (nur dann setzt `0x4f42d0` Abstände und Priorität), `0x2000` "2D", `2` "Schleife" (bei gesetztem Bit Priorität 230). Belegt ist das Verhalten im Code; die Namen `FSOUND_HW3D`, `FSOUND_2D`, `FSOUND_LOOP_NORMAL` sind Annahme nach FMOD-3-Header. 759 der 812 Pfade sind verschieden (Einträge teilen sich Dateien, z.B. `Vehicles/tacloop.wav` dreimal, IDs 778 bis 780).

**Musiktabelle** `0x59e218`, 31 Einträge zu `0x20` Byte, Eintrag 30 leer:

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | `char*` | Pfad unter `Sound/Music/` | `music_path_4f4260` |
| `+0x04` | u32 | Modus: `0x2002` (Schleife) außer Index 0 `DropshipSequence` und 9 `endgame` (`0x2000`, einmal) | `sound_stream_open_4f50f0` |
| `+0x08` | u32 | Bits 0..1: 1 = WAV-Strom, 2 = MPEG-Strom; überall 1 | `0x4f50f0` |
| `+0x0c` | int | Priorität, bei Init 255 | `0x4f3ab0` |
| `+0x10` | int | Grundlautstärke, bei Init 255 | `0x4f3ab0`, `sound_stream_play_4f5260` |

Belegte Indizes: 0 DropshipSequence, 1 Ambient track1, 2 GameOver, 3 C1 PM, 4 C2 PM, 5 C3 PM, 6 Genric theme, 7 TroopersChase, 8 Victory, 9 endgame, 10 bis 29 je ein Kampf- oder Ambient-Stück (vermutet: einer je Einsatz, Wahl über Missionsdaten, siehe 3.5).

**Sprachgruppen** `0x5a3398`: zehn Zeiger auf Tabellen zu je 68 (`0x44`) Einträgen à `0x20` Byte, Aufbau wie die Effekttabelle (`+0x00` Pfad, `+0x04` Modus, `+0x0c` Priorität, `+0x10` Lautstärke, `+0x14`, `+0x18` Reichweite, `+0x1c`). Bei Init setzt `0x4f3ab0` für alle Einträge Priorität 240, Lautstärke 220, `+0x14` = `+0x18` = 0, `+0x1c` = 3 (die Werte stehen nicht in `sounddef.txt`).

| Gruppe | Tabelle | Einträge mit Pfad | Inhalt |
|---|---|---|---|
| 0 | `0x59e5f8` | 58 | `generic toughguy/event01.wav` ... und `generic/Mscream1..10.wav` |
| 1 | `0x59ee98` | 58 | `generic hardgal/...`, `generic/Fscream...` |
| 2 | `0x5bb818` (BSS) | zur Laufzeit | Füller unbekannt (offene Frage) |
| 3 bis 5 | `0x59f738`, `0x59ffd8`, `0x5a0878` | je 6 | `generic characters/MB`, `CC`, `MM` |
| 6 | `0x5a1118` | 15 | `generic characters/ED ...`, `ensigns/D ...` |
| 7 bis 9 | `0x5a19b8`, `0x5a2258`, `0x5a2af8` | 9, 10, 10 | `ensigns/K`, `B`, `I` |

**Videotabelle** `0x58cf04`: drei Zeiger `FMV/Hasbro Logo.avi`, `FMV/Bluetongue Logo.avi`, `FMV/Starship Troopers.avi`, danach 0 (`video_path_52d0d0`).

### 2.5 Pfadbildung

- Effekt: CD-Präfix `g_sound_cd_path` `0x5baf3c` + Tabellenpfad (`sound_effect_path_4f4170`, Puffer `0x5b86e0`); Sprache: `sound_path_from_table_4f41e0`; Musik: `g_music_cd_path` `0x5bb040` + Pfad (`0x4f4260`); Video: `g_video_cd_path` `0x5bb3b0` + Pfad (`0x52d0d0`). Die Präfixe setzt nur die CD-Installation (`CDSound`, `CDMusic`, `CDVideo`, `docs/start-und-schleife.md`), sonst leer, also relativ zum Spielordner.
- Sprachfassung (belegt in `0x4f42d0`, `0x4f45d0` und im Filmbildschirm `0x52d1a0`): Ist `locale_find_by_ext(aktuelle Endung)` ungleich 0, zuerst `<name>_<endung>.<ext>` versuchen (`_splitpath`, `"_"` `0x561040`, `_makepath`), bei Fehlschlag den normalen Pfad. Weil `locale_find_by_ext` den Index liefert und Englisch Index 0 hat, versucht die englische Fassung nie einen Sprachpfad.

### 2.6 Sprachgruppe je Porträt (Nachbar Profile)

Tabelle `0x592488`, 117 Einträge zu `0x14` Byte: `+0x00` Index, `+0x04` 0/1 (vermutet Geschlecht), `+0x08` und `+0x0c` Porträt-Bilder (`Common/ProfileIcons/...ppm`), `+0x10` Sprachgruppe (0: 85x, 1: 28x, 3 bis 6 je 1x). `sound_say_for_unit_4f53c0` holt über den Platz der Einheit den Profileintrag und spielt aus dessen Gruppe. `sound_table_592498_each_4f4810` lädt die Gruppen aller Einträge.

### 2.7 AVI (drei Videos)

Gemessen mit `ffprobe` und eigenem RIFF-Durchlauf:

| Datei | Video | Bilder | Bildrate | Ton | Dauer |
|---|---|---|---|---|---|
| `hasbro logo.avi` | Indeo 5 (`IV50`), 640x480, YUV 4:1:0 | 223 | 30 | PCM 16 Bit stereo 22 050 Hz | 7,4 s |
| `bluetongue logo.avi` | Indeo 5, 640x344 | 379 | 29,97 | MS ADPCM stereo 44 100 Hz | 12,6 s |
| `starship troopers.avi` | Indeo 5, 640x256 | 1973 | 25 | MS ADPCM stereo 44 100 Hz | 78,9 s |

Aufbau: `RIFF AVI ` mit `LIST hdrl`, `JUNK`, `LIST movi`, `idx1` (Index vorhanden, `avih`-Flag `0x10`), dazu `LIST PRMI` (alle) und `LIST INFO` (Hasbro). Der Ton der Videos nutzt dasselbe MS ADPCM wie die WAV-Dateien.

Indeo Video 5 ist ein proprietärer Codec von Intel. Windows ab Vista liefert ihn nicht mehr mit; ob das Original auf dem Build-Rechner (Windows 11) die Videos überhaupt zeigt, ist nicht geprüft (offene Frage 3).

## 3. Verhalten des Originals

### 3.1 FMOD-Importe (belegt, `objdump -p StarshipTroopers.exe`)

`FSOUND_Init`, `Close`, `GetVersion`, `GetError`, `SetOutput`, `GetOutput`, `SetDriver`, `GetDriver`, `GetDriverName`, `GetDriverCaps`, `SetMixer`, `SetHWND`, `SetBufferSize`, `SetMinHardwareChannels`, `SetMaxHardwareChannels`, `GetNumHardwareChannels`, `Memory_GetStats`, `Sample_LoadWav`, `Sample_Free`, `Sample_GetDefaults`, `Sample_SetDefaults`, `Sample_SetMinMaxDistance`, `PlaySoundAttrib`, `PlaySound3DAttrib`, `StopSound`, `IsPlaying`, `SetVolume`, `GetVolume`, `GetPriority`, `SetSFXMasterVolume`, `3D_SetAttributes`, `3D_Update`, `3D_Listener_SetAttributes`, `3D_Listener_SetRolloffFactor`, `Stream_OpenWav`, `Stream_OpenMpeg`, `Stream_PlayAttrib`, `Stream_Stop`, `Stream_Close` (39 Stück). Daraus folgt der Funktionsumfang, den der eigene Ersatz braucht: Samples laden und freigeben, 2D und 3D abspielen, Kanäle stoppen, Lautstärke je Kanal und gesamt, Hörer und Quellen im Raum, Ströme. Keine Effekte (EAX wird nur geloggt), kein CD-Audio, kein MOD/MIDI.

### 3.2 Initialisierung (`sound_init_4f3ab0`, aus `game_init` `0x401e70`)

Belegt:

1. Ton aus (`g_sound_enabled` `0x5baf34` = 0, Startschalter `sound 0`): sofort Erfolg, alle übrigen Funktionen prüfen den Schalter und tun nichts.
2. Mischrate aus Option `+0x20`: 0 → 22 000 Hz und Mixer 4, 2 → 48 000 Hz und Mixer 8, sonst (Standard 1) 44 100 Hz und Mixer 8. (22 000, nicht 22 050, steht so im Code.)
3. Ausgabeart nach `GetVersionExA`: Win9x und Windows 2000+ DirectSound (`SetOutput(2)`), NT 4 WaveOut (1), sonst Abbruch "Unknown OS".
4. `FSOUND_GetVersion` muss genau 3.2 sein, sonst `bt_fatal` "wrong DLL version".
5. `SetOutput`, `SetDriver(g_sound_device)` (`sounddevice %d`), `SetMixer`; Treiberfähigkeiten nur geloggt (EAX-Merker `0x5cee00`).
6. `SetMinHardwareChannels(soundsoftwareonly ? 1000 : 0)`, `SetMaxHardwareChannels(24)`, optional `SetBufferSize(soundsetlatency)`, `FSOUND_Init(rate, 32, 0)`. Bei Fehler Messagebox "Error Initialising FMOD Sound System!".
7. Mindestens 24 Hardwarekanäle verfügbar: Merker `0x5cee04` = 1, sonst Log "dropping back to software".
8. `3D_Listener_SetRolloffFactor(4.0)`.
9. Tabellen leeren: Zähler `0x5b92b0[812]`, Samples `0x5ba074[812]`, Ströme `0x5bae2c[30]` = -1 und `0x5baeb0[30]` = 0, Musik- und Sprachtabellen vorbelegen (2.4).
10. `sounddef.txt` lesen (2.3), Puffer `0x5ba06c` (16 Byte, Inhalt `{1,0,0,0}` über `sound_init_block_4f4f40`; vermutet der Hörerzustand `zustand` aus 3.6, dessen erstes Wort 1 "erstes Update" heißt) anlegen, Lautstärken aus den Optionen übernehmen.

`sound_close` `0x4f4010`: Puffer freigeben, `FSOUND_Close`. `sound_set_window` `0x4f57f0`: `FSOUND_SetHWND(hauptfenster)` (nach dem Anlegen des ersten Bildschirms, `0x4025f0`).

### 3.3 Laden und Freigeben

- `sound_effect_load_4f42d0(id)`: nur wenn `id < 812` und noch nicht geladen. Sprachfassung, sonst normaler Pfad; `FSOUND_Sample_LoadWav(-1, pfad, modus)`. Fehlschlag: `bt_fatal` "Unable to load sound effect". Mit Modus `0x1000`: `SetMinMaxDistance(min, 1e9)` und Priorität (Schleife 230, sonst Spalte 1). Die Höchstdistanz an FMOD ist immer 1e9, die Spalte 4 wirkt nur über den eigenen Ausschluss beim Start.
- `sound_table_597c80_by_mask_4f4550(maske)`: lädt alle Effekte, deren `+0x08` die Maske schneidet (27 Aufrufer: Bildschirme und Missionen laden ihre Gruppe). `sample_free_by_mask_4f4590(maske)`: Gegenstück. `sample_free_5ba074_4f4520(id)`: einzeln.
- `voice_samples_load_4f45d0(gruppe)`: alle Einträge mit Pfad der Gruppe, Modus `0x1000` mit Abstand 10 bis 1e9 (alle Sprachdateien haben `0x2000`, die Abstandszeile greift also nicht). `sample_free_ranges_0_to_9_4f47f0`: alle Gruppen frei.
- Alle Samples liegen dekodiert im Speicher (FMOD-Samples), auch die bis zu 129 s langen Briefings.

Wichtig für den Neubau: `bt_fatal` bricht nur mit aktivem Log (`debuglog`) ab, sonst kehrt es zurück und das Spiel läuft weiter (`docs/grundbibliothek.md`, `0x531f30`). Eine fehlende Tondatei führt im normalen Spiel also nur dazu, dass der Ton fehlt.

### 3.4 Abspielen von Effekten, Dialog und Rufen

Kanalverwaltung (belegt): `sound_sample_play_4f4910(sample, pos, reichweite, eintrag, ausschluss, faktor)` ist der gemeinsame Kern.

1. `Sample_GetDefaults` holen. Lautstärke = `(int)(eintrag+0x10 * faktor)` (Faktor ist die Gruppenlautstärke 0..1).
2. Reichweite ungleich 0: Wenn die Welt nicht läuft (`0x4effe0` ≠ 1), `bt_fatal` "trying to play a 3D sound outside of the game". Sonst, wenn `ausschluss == 1`, `pos` gesetzt und Hörer vorhanden: Abstand Hörer (`0x4f0090`+0x18) zu `pos` größer als Reichweite: **nicht spielen**, Rückgabe -1.
3. Mit `pos`: `PlaySound3DAttrib(FREE, sample, freq, vol, pan, (-x, y, z), (0,0,0))`. Das x wird negiert (Händigkeit der Spielwelt gegen FMOD). Ohne `pos`: bei Reichweite 0 `PlaySoundAttrib` (2D), sonst 3D am Ursprung (Eigenheit des Originals).
4. Kanal = FMOD-Handle; Index = `handle & 0xfff`, muss unter 56 liegen. Der vorherige Eintrag auf demselben Index wird beendet (`sample_stop_4f4c70`), dann neu belegt.

Kanaltabelle `0x5cdd60`, 56 Einträge zu `0x4c` Byte (56 = 24 Hardware- + 32 Softwarekanäle, vermutet):

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | int | FMOD-Handle | `0x4f4910` |
| `+0x04` | u32 | Bit 0 belegt, Bit 2 (`0x4`) Dialog, Bit 3 (`0x8`) SAY (Setzer von Bit 3 nicht gefunden) | `sound_play_dialogue_4f4c30`, `sample_stop_4f4c70` |
| `+0x08` | int | Quelle: Effekt-ID bzw. Sprachgruppe, -1 frei | `sound_play_slot`, `sound_say_channel_4f5350` |
| `+0x0c` | vec3 | aktuelle Position (vom Spiel nachgeführt) | `sound_set_entry_vec3_4f55d0` |
| `+0x18` | vec3 | Position beim letzten Update | `sound_3d_update_4f4df0` |
| `+0x24` | ptr | Tabelleneintrag | `0x4f4910` |
| `+0x28` | 32 Byte | Kopie des Tabelleneintrags; darin `+0x38` Lautstärke, `+0x40` Reichweite | `0x4f4910`, `sound.cpp` |
| `+0x48` | int | Objekt, das beim Ende Nachricht `0x1413(kanal, quelle)` bekommt | `sound_set_entry_value_4f5410`, `0x4f4c70` |

Varianten (belegt):

| Funktion | Aufrufer | Lautstärke | Ausschluss | Besonderheit |
|---|---|---|---|---|
| `sound_play_slot_plain_4f4870(id, pos)` | 395 | SFX | ja | Zähler `0x5b92b0[id]` < Spalte 5, sonst -1; fehlt das Sample: `bt_fatal` "Attempt to play an unopened sound" |
| `sound_play_plain_volume_4f4c10(id, pos)` | 75 | SFX | nein | über `0x4f4b70` |
| `sound_play_slot_4f4b70(id, pos, faktor)` | 2 | frei | nein | |
| `sound_play_dialogue_4f4c30(id)` | 8 | Dialog | nein | ohne Position, setzt Bit `0x4`, Log "Allocated DIALOGUE Channel" |
| `sound_say_channel_4f5350(gruppe, eintrag, pos)` | 8 | SFX | ja (Reichweite der Sprachtabelle = 0, also praktisch nie) | Quelle = Gruppe, Log "Allocated a SAY Channel"; über `sound_say_for_unit_4f53c0` aus `unit_voice_event_42c190` |

Stoppen: `sample_stop_4f4c70(index)` löscht Bit 0, `FSOUND_StopSound`, prüft `index == handle & 0xfff`, schickt `0x1413` an `+0x48`, setzt Quelle -1 und zählt `0x5b92b0[quelle]` herunter (nicht unter 0). `sample_stop_all_4f4d60`: alle 56.

Regel "Höchstzahl" (belegt): Der Zähler je Effekt steigt beim Start und sinkt nur in `sample_stop_4f4c70`. Natürlich ausgelaufene Kanäle bemerkt nur `sound_3d_update_4f4df0` (3.6). Es hat zwei Aufrufer: `sound_listener_update_4f4f60` (Weltbild) und den Kamera-Bildschirm `entry_21_message_52d700` (Tabelleneintrag `0x21`, "Camera"). Im Front End sinken die Zähler also nur durch explizites Stoppen oder Überschreiben des Kanalindex; die 2D-Töne dort haben aber meist Höchstzahl 10000.

Priorität und Kanalraub: FMOD wählt mit `FSOUND_FREE` (-1) einen freien Kanal, sonst einen mit niedrigerer Priorität (Annahme nach FMOD-3-Doku, Verhalten bei Gleichstand nicht geprüft). Schleifen haben 230, die meisten Effekte 200, Hintergrund 50.

### 3.5 Musik

Belegt:

- `sound_stream_play_4f5260(i)`: Strom `i` schließen, öffnen (`Stream_OpenWav(pfad, modus)`, Handle in `0x5baeb0[i]`), `Stream_PlayAttrib(FREE, strom, -1, (int)(255 * musik), -1, 0, 0)`, Kanal in `0x5bae2c[i]`, danach `SetVolume(kanal, musik * 255)`. Fehler: `bt_fatal`.
- `sound_stream_close_4f51e0(i)`: `Stream_Stop`, Kanal -1, `Stream_Close`. `sound_stream_close_all_4f5230`: alle 30 (43 Aufrufer).
- Übliche Folge "alles aus, dann eins an": `0x4f2350` spielt 8 (Victory), `0x4f2330` spielt den Index aus Feld `+0x74` der Missionsdaten (`global_5b7f28`), `0x4f2300` den aus `+0x70` (nur wenn `global_5b7e90+0x410` == 1).
- Weitere feste Indizes: 7 (TroopersChase) aus `0x4b4e90`, `0x4d9d30` und weiteren Missionsschritten; 6 (Genric theme) aus der Nachbesprechung `entry_2a_message_51e550` und der Demo `0x531420`.
- Schleife über das Modus-Bit 2 des Eintrags: alle außer DropshipSequence und endgame laufen endlos. Kein Überblenden zwischen Stücken: der alte Strom wird hart gestoppt.

Vermutet: `+0x70`/`+0x74` sind Ambient- und Kampfmusik des Einsatzes; welcher Bildschirm die Hauptmenümusik startet, ist nicht belegt.

### 3.6 3D-Ton und Takt

Belegt:

- `sound_listener_update_4f4f60(zustand, kameramatrix, setzen)` aus dem Rückruf `0x4edb00` des Weltbilds (einziger Aufrufer; vermutet einmal je gezeichnetem Bild, nicht gemessen): Blickrichtung `(0,0,-1)` und Oben `(0,1,0)` durch die Matrix, x negiert, Position aus Matrix `+0x30` (x negiert). Ruft `sound_3d_update_4f4df0`, dann bei `setzen == 1` `3D_Listener_SetAttributes(pos, (0,0,0), vorn, oben)` und `3D_Update`. Hörergeschwindigkeit immer 0 (die berechnete wird verworfen).
- `sound_3d_update_4f4df0`: für jeden belegten Kanal: läuft er nicht mehr (`IsPlaying`), `sample_stop` (Ende-Nachricht, Zähler). Sonst bei Reichweite ungleich 0: Position `(-x, y, z)`, Geschwindigkeit = (Position - letzte Position) / Bilddauer (`frame_seconds_get` `0x533f00`), `3D_SetAttributes`, letzte Position merken. Die Quellgeschwindigkeit erzeugt also Doppler, sofern FMOD ihn mit Standardfaktor anwendet (Annahme).
- Rolloff-Faktor 4,0; Mindestabstand je Effekt aus Spalte 3, Höchstabstand an FMOD 1e9.

Annahme (nicht gemessen): FMOD 3 dämpft in Software wie DirectSound3D, Verstärkung = `min / (min + rolloff * (abstand - min))` ab `abstand > min`, darunter 1; Panorama aus dem Winkel zur Rechts-Achse des Hörers. Muss gegen das Original gemessen werden (5.3).

Weitere belegte Nutzer: `sound_distance_factor_4fcb10` (Hörbarkeit von Emittern je Abstand zur Kamera und Sichtebenen, Spielseite), `sound_play_random_near_camera_4fe810` (Zufallsgeräusch IDs `0x2c5`, `0x2c3`, `0x2c4`, `0x2b7`, `0x2c6` in 35 bis 64 Einheiten, `0x315` bis `0x319` in 85 bis 114), `sound_random_near_player_4fea60`, Effektgruppen `sound_effect_groups_fill_4bd840` mit `sound_effect_slots_init_4fa6d0`/`sound_effect_slot_add_4fa750` (Effekt `0xc3`).

### 3.7 Lautstärken

| Gruppe | Global | Option | Standard | wirkt auf | Setzer |
|---|---|---|---|---|---|
| Master | `0x5b92ac` | `+0x28` | 1,0 | `FSOUND_SetSFXMasterVolume(v * master * 255)`, nur über die Blende | `sound_set_sfx_master_volume_4f5720` |
| SFX | `0x5b86d8` | `+0x2c` | 1,0 | alle belegten Kanäle ohne Dialog-Bit (auch SAY): `SetVolume(kanal, grundlautstärke * v)` | `sound_set_volume_plain` `0x4f5620` |
| Musik | `0x5b9f64` | `+0x30` | 0,3 | alle 30 Stromkanäle: `SetVolume(kanal, v * 255)` | `sound_set_volume_channels` `0x4f56a0` |
| Dialog | `0x5b86dc` | `+0x34` | 0,8 | Kanäle mit Dialog-Bit | `sound_set_volume_flag4` `0x4f5770` |

Alle Setzer begrenzen auf 0..1 (NaN wird 0) und geben den alten Wert zurück. Die Debuganzeige `sound_debug_draw_4f5440` beschriftet sie "MASTER", "SFX", "MUSIC", "DIALOGUE" (`0x586e4c` bis `0x586e20`) und zeigt je Kanal ab der Zahl der Hardwarekanäle Zustand (P/S), Lautstärke und Priorität.

Absenken bei Sprache (belegt): `sound_volumes_reapply_4f5810` merkt SFX und Musik (`0x5ba070`, `0x5baeac`) und setzt beide auf 10 % (`0x55c33c` = 0,1); `sound_apply_volumes_4f5860` stellt sie wieder her. Benutzt vom Sprechkopf-Feld `0x530700` ("Common/TalkingHead.b2d") und von Briefing und Nachbesprechung (`0x51cc70`, `0x51e550`), jeweils direkt nach `sound_play_dialogue_4f4c30`.

Blende (belegt, `0x403b00`, Bildschirm `0x3a` "fadeblank"): Bei Nachricht 8 (Takt) läuft der Wert `+0x28` linear mit `frame_seconds / dauer(+0x30)` auf das Ziel `+0x2c`; ist `+0x24` == 1, folgt die Master-Lautstärke dem Wert. Bildschirmwechsel mit Blende nutzen Dauer 0,4 (`0x3ecccccd`, vermutet Sekunden).

### 3.8 Videos

Belegt:

- Start: `0x4025f0` legt den Wurzelbildschirm `0x22` an, mit Startzustand 4 und Log "[ROOT]: Play movies!" (`0x560824`) oder, mit Startschalter `nomovies` (`0x5b1b28`), mit Startzustand 0 (Vergleich gegen `edi`, vermutet 1). Der Wurzelbildschirm `0x52abf0` legt den Filmbildschirm `0x32` an. Vermutet: Reihenfolge Hasbro, Blue Tongue, Intro (Tabellenreihenfolge), nicht im Code verfolgt.
- Filmbildschirm `entry_32_message_52d1a0` ("movieplayer" in `Interface/Interface.b2d`): Nachricht 1 sucht das Element "movieplayer" (`0x58cf58`), baut den Pfad (Sprachfassung zuerst, 2.5) und ruft über die Renderer-Tabelle `SPPD_CreateVideoFrame(display, element, pfad, 8)`; misslingt es, ohne Sprachfassung noch einmal. Danach `SPPD_StreamSurfaceRestore` und `SPPD_StreamSurfacePlay(film, 0)` (keine Schleife). Gibt es keinen Pfad oder kein Video, sofort Nachricht 2 (weiter).
- Takt (Nachricht 8): Zeit aufaddieren; Flag `8` (kein eigener Thread) gesetzt: `SPPD_UpdateVideoFrame` je Bild. Ist das Laufbit `2` gelöscht (Film zu Ende), Übergang zum nächsten Bildschirm (`input_dispatch_1014_p4(..., 1, 0, 0, 0.4)`).
- Eingabe (Nachricht 7): Escape (`1`) oder Leertaste (`0x39`) überspringen mit demselben Übergang.
- Renderer (`D3D.dll`): `video_stream_open_10015250` legt `AMMultiMediaStream` an, Video als DirectDraw-Strom im ersten Texturformat, Ton über `AMMSF_ADDDEFAULTRENDERER`, öffnet die Datei, holt `IBasicAudio`. `0x10015580` holt je Aufruf ein Bild (`Update`), am Strom-Ende (`MS_S_ENDOFSTREAM`) Stopp bzw. bei Schleife Rücksprung, und kopiert das Bild auf alle Texturen, die das Element nutzt (`0x10014cb0`). Flags in `s+0xc`: 1 Schleife, 2 läuft, 8 kein Thread.

Folgerung: Das Videobild landet in einer Textur eines Oberflächen-Elements, nicht direkt im Bildpuffer. Der Ton des Videos ist unabhängig von den Lautstärken des Spiels.

### 3.9 Abweichungen, die der Neubau bewusst macht

1. Keine Abbrüche bei fehlenden oder kaputten Dateien, nur Log (entspricht dem Original ohne `debuglog`).
2. Kein Hardware-Mischen, kein EAX, keine Treiberwahl: Ein Software-Mischer für alles. Die Startschalter `sounddevice`, `soundsoftwareonly`, `soundsetlatency` werden gelesen und geloggt, `soundsetlatency` darf die Puffergröße steuern.
3. Mischrate 22 000 aus Qualität 0 wird 22 050 (übliche Geräterate).
4. Der Videoton läuft durch den eigenen Mischer (eigene Gruppe "Video", Standard 1,0).
