# Renderer: SPPD-Schnittstelle der D3D.dll und Abbildung auf OpenGL 2.1

Spezifikation für den Neubau (Branch `engine`, Plan in `docs/engine.md`). Stand 30.11.2026. Quellen: der 1:1-Nachbau der Renderer-DLL in `src/d3d/game/*.cpp` (Marker `// FUNCTION: D3D 0x...`), die Exe-Seite in `src/re/game/*.cpp` (Marker `// FUNCTION: STTA 0x...`), `docs/renderer.md`, `docs/frame.md`, `docs/objekte.md`, die Nvidia-Binärdateien (`stta-community-patch/work/nvidia/StarshipTroopers.exe`, `D3D.dll`, je nur gelesen) und die Installation `<game folder>`.

Kennzeichnung: **Belegt** heißt, die Aussage steht so im Nachbau oder in den Bytes der Datei (Adresse angegeben). **Vermutet** heißt, sie folgt aus Namen, Gebrauch oder Rechnung, ist aber nicht direkt gezeigt. D3D-Konstanten (Render-States, Texturstufen, Blendfaktoren, FVF) sind gegen `d3dtypes.h` aus dem Windows SDK 10.0.26100 geprüft, nicht geraten.

## Teile

- [Kurzfassung, Zweck, Formate (0 bis 2)](renderer/zweck-und-dateien.md): 0. Kurzfassung; 1. Zweck und Grenzen im Original; 2. Dateien der Installation und Formate
- [Verhalten des Originals (3)](renderer/verhalten.md): 3. Verhalten des Originals
- [Texturen, Anzeige, Terrain, Video, Stubs (3.9 bis 3.13)](renderer/texturen-anzeige.md)
- [Umsetzung auf OpenGL 2.1 (4)](renderer/umsetzung.md): 4. Vorschlag für die saubere Umsetzung
- [Tests, Arbeitspakete, offene Fragen (5 bis 7)](renderer/tests-und-pakete.md): 5. Testideen; 6. Arbeitspakete; 7. Offene Fragen
