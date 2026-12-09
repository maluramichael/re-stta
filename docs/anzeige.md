# Anzeige: Fenster, randlos, Vollbild (Nachbau mit Original-Exe)

Stand 05.12.2026, Karten 3311 (Fenstermodus), 3312 (Menü mit Balken), 3314 (Anzeigemodi). Regeln aus dem re-playbook (`HANDBUCH.md`, Abschnitte 4, 5, 7). Gilt für den Weg über `stta.exe`, `stta-re.dll` und unsere `D3D.dll`; die eigene Engine (`engine/`) hat ihren eigenen Anzeigeteil (`docs/engine.md`).

## Wie das Spiel die Größe wechselt (belegt)

- Jeder Moduswechsel läuft über `SPPD_Modify` (`modify_100033f0`, D3D `0x100033f0`): Modus an den Display-Kontext (`display_apply_mode_100033b0`), der speichert ihn per `prefs_save_100059d0` in die Registry, dann `SPPD_Destroy` und `SPPD_Create`. `driver_create_10007020` liest den Modus per `prefs_load_10005cc0` zurück. Die Einstellungen sind also auch der Übergabeweg. Mit Flag `0x80` stellt `SPPD_Modify` danach den vorher gelesenen Standardmodus wieder her (das Front End ruft `reinit(640, 480, 0x83)` in `game_init` `0x401e70`, die Launcher-Auflösung bleibt so in der Registry).
- Das Front End läuft fest mit 640x480, der Einsatz mit der Launcher-Auflösung (`Width`/`Height` unter `BTS\SPPD\v1.00.000\Display\{GUID}\Preferences`, beim Spiel ohne Manifest im VirtualStore).
- Original im Fenstermodus: `driver_create` setzte bei jedem Anlegen die Fenstergröße auf Modus plus `SM_CXFRAME * 2` und `SM_CYFRAME * 2 + SM_CYMENU + SM_CYCAPTION`, auch für das randlose `WS_POPUP`-Fenster aus `create_main_window` (`0x401fe0`). Bei 2560x1440 und 150 % Windows-Skalierung (das Spiel war nicht DPI-bewusst und sah einen Bildschirm von 2560x1440) ragte das Fenster 59 Pixel aus dem Bildschirm, das HUD war unten abgeschnitten (05.12.2026).

## Nachbau (Abweichungen)

| Was | Wo | Wie |
|---|---|---|
| DPI | `game_winmain` (`src/re/game/winmain.cpp`) | `SetProcessDPIAware` per `GetProcAddress` vor dem ersten Fenster |
| Fenster anlegen | `window_first_setup` in `src/d3d/game/d3d_04.cpp`, aus `driver_create` | Nur beim ersten Anlegen im Fenstermodus (`+0x1a0 == 0`): `WS_OVERLAPPEDWINDOW`, Client exakt die Launcher-Auflösung (`AdjustWindowRect`), mittig in der Arbeitsfläche des Monitors; zu groß: mit gleichem Seitenverhältnis kleiner. `DisplayMode = 1` (HKCU `Software\re-stta`): `WS_POPUP` über `rcMonitor`. Spätere Moduswechsel fassen das Fenster nicht an, es ist frei skalierbar. |
| Einpassen | `present_10004110` (`d3d_04.cpp`), Rechnung `d3d::fit` in `src/d3d/letterbox.h` | Rückpuffer per `Blt` in das Rechteck aus `fit` (ein Faktor, ganzzahlig ab 1 mit 10-%-Regel und 25-%-Grenze, darunter gebrochen), die Ränder per `DDBLT_COLORFILL` schwarz. Menü 640x480 in 2560x1440: Faktor 3, 1920x1440 mittig. Tests in `tests/tests.cpp`. |
| Maus | `restta_view` (Export der D3D.dll), `view_rect` und `input_poll` in `src/re/game/input.cpp` | Windows-Cursor relativ zum Bildrechteck, dann `cursor_to_game`. dgVoodoo rechnet `GetCursorPos`/`GetClientRect` bei Rändern nicht um (Messung der Community-Patch-Session, Karte 3322). |
| Zentrieren | `main_window_center` (`src/re/game/window.cpp`) | Fenster mit Titelleiste mittig in der Arbeitsfläche, randlos in Bildschirmgröße bleibt stehen |
| Alt+Enter | `main_wndproc` (`window.cpp`) | `WM_SYSKEYDOWN` mit `VK_RETURN`, Bit 29, ohne Bit 30: Fenster und randlos tauschen (Lage per `Get/SetWindowPlacement`), speichert `DisplayMode`. Nur solange `restta_view` gilt (Fenstermodus der D3D.dll); im echten Vollbild bleibt es bei dgVoodoo. `WM_SYSCHAR` mit `VK_RETURN` wird verschluckt. Das Enter erreicht das Spiel nicht: `re::keys::sanitize` (`src/re/game/keys.h`) löscht Tab und Enter, solange Alt gedrückt ist. |
| Launcher | `src/setup/setup.c`, `setup.rc` | Auswahl "Mode": Window, Borderless window, Full screen. Speichert `Full Screen` (nur bei Full screen 1) und `DisplayMode` (0, 1, 2) unter HKCU `Software\re-stta`. |
| UI-Skalierung (#3313) | `ui_scale_pick` in `src/setup/patchcore.h` (Test in `test_patchcore.c`), Launcher `setup.c`, `window_first_setup` | Entscheidung 05.12.2026: intern kleiner rendern. Der Launcher speichert die gewählte Größe als `WindowWidth`/`WindowHeight` (HKCU `Software\re-stta`) und als Spielauflösung (`Width`/`Height` in BTS) Größe / Faktor. Faktor `UiScale`: Auto (Höhe / 720 gerundet) oder 1x bis 3x, jeweils der größte bis dahin, der glatt aufgeht und in der Modusliste steht (das Original legt sonst auch im Fenster kein Gerät an, `display_mode_select_10004b30`). Das Fenster bekommt die gewählte Größe, `fit` skaliert ganzzahlig hoch; HUD und Welt wachsen mit, auch beim Ändern der Fenstergröße. 2560x1440 Auto: Spiel 1280x720, Faktor 2 (`3313-uiscale-140s.png`). 1920x1080 Auto: 960x540 ist meist nicht gelistet, dann Faktor 1. Seit #3787 (Meldung 21:9, 3440x1440, 2x und 3x ohne Wirkung): Geht Größe / Faktor nicht auf oder steht sie nicht in der Liste (1720x720), nimmt `ui_game_mode` (`patchcore.h`) den größten gelisteten Modus, der in Größe / Faktor passt und mindestens 90 % der Zielhöhe hat, hier 1280x720; `fit` setzt ihn ganzzahlig mal 2 ein (2560x1440 mit seitlichen Rändern), das HUD wächst. Tests in `test_patchcore.c`. Nicht auf einem 21:9-Monitor geprüft. |
| Unscharfe Ränder (#3321) | `blur_update` und `present_10004110` (`d3d_04.cpp`), Pixelrechnung `src/d3d/border_blur.h` (Test in `tests/tests.cpp`) | Vorgabe laut (05.12.2026), Launcher "Borders": Blurred oder Black (`Borders` = 1). Rückpuffer per `Blt` auf 160x120 (Systemspeicher), auf der CPU auf 32x24 gemittelt, bilinear auf ein Achtel der Client-Größe gerechnet und auf die Hälfte abgedunkelt, die Randflächen per `Blt` daraus gestreckt (DirectDraw filtert beim Strecken nicht; die Stufen von 8 Pixeln fallen auf dem weichen Bild nicht auf). Nur RGB mit 16 oder 32 Bit, sonst und bei Fehlern schwarz. Gemessen (QPC, Mittel über 300 Bilder, Log "Ränder: unscharf"): rund 3 ms je Neuberechnung bei 2560x1440 unter dgVoodoo, darum nur jedes vierte Bild neu gerechnet, dazwischen die vorige Fläche gestreckt. Beleg `3321-raender-20s.png`. |
| Maus einfangen (#3321) | `update_mouse_capture`, `mouse_capture_arm` (`src/re/game/input.cpp`), `main_wndproc` | `ClipCursor` auf das Bildrechteck, nur im Fenstermodus der D3D.dll, nur im Einsatz (Cursorbereich nicht 640x480), erst nach einem Klick in den Client (Titelleiste bleibt nutzbar), frei bei `WM_ACTIVATE` inaktiv, `WM_KILLFOCUS`, `WM_ENTERSIZEMOVE`; je Frame mit `GetClipCursor` geprüft; nie im Hintergrund-Modus; `MouseCapture` = 0 schaltet es ab. dgVoodoos `CaptureMouse` fängt im Fenster nichts ein (Messung der Community-Patch-Session). Offen: Das Spielmenü im Einsatz (Esc) gibt die Maus nicht frei. |
| dgVoodoo | `src/setup/dgVoodoo.conf` | `KeepWindowAspectRatio = false`, sonst hält dgVoodoo beim Ziehen des Fensters das Seitenverhältnis fest. Alt+Enter gehört im Fenster und randlos uns; dgVoodoos eigenes Alt+Enter ist in 2.87.6 ab Werk aus (`DisableAltEnterToToggleScreenMode = true` in der mitgelieferten Conf), im echten Vollbild wirkt Alt+Enter darum nicht. Im echten Vollbild nimmt der Launcher den UI-Faktor 1, sonst schaltete der Monitor auf die kleinere Spielauflösung um. |
| Vollbild | unverändert | Exklusiv über dgVoodoo (`FullScreenMode = true`, `ScalingMode = stretched_ar` in `src/setup/dgVoodoo.conf`) bzw. ohne Wrapper das Menü mit Rand (#3248, `letterbox_screen`). |

## Automatische Tests (#3361, re-playbook HANDBUCH.md Abschnitt 22)

`display_tests()` in `tests/tests.cpp` (Lauf `build/Release/re_tests.exe`, ohne Spieldaten, unsichtbar): Fenster ohne `WS_VISIBLE`, Eingaben per `SendMessage` an genau dieses Fenster, nie `SendInput`, `keybd_event`, `SetCursorPos` oder `ClipCursor`. Die Fälle prüfen denselben Code wie das Spiel, weil Fensteraufbau, Alt+Enter, Mausfang und Anzeigen im Hintergrund in `src/re/game/display_window.h` liegen (genutzt von `window_first_setup`, `main_wndproc`, `update_mouse_capture`, `game_init`) und Einpassen und Ränder in `src/d3d/letterbox.h` (`fit`, `bars`, genutzt von `present_10004110`).

| Fall | Prüft |
|---|---|
| `display_scale_table` | Faktortabelle aus Abschnitt 22 für 640x480 und 1024x768 (10-%-Regel, 25-%-Grenze, gebrochen, unter 1) |
| `display_mouse_roundtrip` | Punkt im eingepassten Bild landet an derselben Spielstelle |
| `display_window_modes` | Fenster: `WS_CAPTION`, Client 640x480; randlos: `WS_POPUP`, Fenster gleich `rcMonitor`; zurück mit alter Zeichenfläche; zu groß: 16:9 in der Arbeitsfläche; bleibt unsichtbar |
| `display_alt_enter` | einmal umschalten, gehalten nicht, `WM_SYSCHAR` verschluckt, Enter allein schaltet nicht; Enter mit Alt erreicht das Spiel nicht, Enter allein schon |
| `display_mouse_capture` | scharf nach Klick, frei bei `WA_INACTIVE`, `WM_KILLFOCUS`, `WM_ENTERSIZEMOVE`, Minimieren; Rechteck im Client an der Bildkante; nie im Menü, im Hintergrundmodus, vor dem Klick, nicht vorn, abgeschaltet, im echten Vollbild |
| `display_borders` | 640x480 auf 1280x720: Bildkante bei x = 160, Inhalt unverändert, unscharfer Rand getönt und dunkler, schwarzer Rand 0 |
| `display_input_edges` | nach Fokusverlust keine Kanten aus außerhalb gedrückten Tasten (auch Alt), Tab allein bleibt Kante |
| `display_camera_speed` | 400 Zählimpulse ergeben bei 25 % 100 Einheiten (1 rad), kleine Bewegungen gehen nicht verloren |
| `display_device_lost` | übersprungen: DirectDraw 7 unter dgVoodoo, im Test kein Gerät |
| `display_background` | Anzeigen im Hintergrund ändert den Vordergrund nicht |

Mutationsprobe (05.12.2026): 10-%-Regel vorübergehend auf 20 % gesetzt, `display_scale_table` schlägt zweimal an. Nicht automatisch prüfbar: echtes Vollbild am Monitor (stellt den Monitor um) und XP. Ein zweiter, versteckter Desktop (`CreateDesktop`) taugt für Spielläufe nicht: dgVoodoo zeichnet dort kein Bild, und die Eingabeschleife des Spiels läuft nicht (eigene Messung und Messung der Community-Patch-Session).

Funktionen mit ihren Testfällen: `progress/features.txt`.

## Testläufe

- `tools/run.ps1` ist DPI-bewusst (sonst misst es bei 150 % nur zwei Drittel des Fensters) und kann das Fenster per `-Resize 'Sekunde=BxH'` von außen ohne Aktivierung verkleinern.
- Hintergrund-Modus (`STTA_RE_BACKGROUND=1`): nie randlos oder Vollbild, Alt+Enter wirkungslos, Einstellungen im Speicher statt in der Registry (`prefs_save_100059d0`/`prefs_load_10005cc0`), damit Testläufe die Einstellungen des Spielers nicht ändern.
- Geprüft am 05.12.2026 im Hintergrund: Fenster mit Client 2560x1440, Menü dreifach mit schwarzen Balken (`3311-fenster-20s.png`), Einsatz im ganzen Client (`3311-fenster-hud-125s.png`), nach Verkleinern auf 1594x883 Menü doppelt, oben und unten je 38 Pixel beschnitten (`3311-resize-20s.png`).
- Nicht im Hintergrund prüfbar, offen für den Auftraggeber: randloses Fenster, Alt+Enter, die neue Auswahl im Launcher.
