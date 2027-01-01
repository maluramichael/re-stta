# Methodik: vom Reverse Engineering über den Referenz-Build zur eigenen Engine

Erste Fassung vom 2.12.2026, geschrieben während Welle 4 der Engine (Meilenstein 9 in `docs/engine.md`). Das Dokument beschreibt, wie Starship Troopers: Terran Ascendancy in diesem Repo umgesetzt wurde, und leitet daraus eine Anleitung für andere Spiele ab. Es wird bei der Integration von Welle 4 und bis zum Merge des Branches `engine` fortgeschrieben.

Lesart: Jede Zahl steht mit Quelle da, als Pfad relativ zum Repo (mit Abschnitt, wo nötig) oder als Commit-Kennung. Was nicht belegt ist, heißt "vermutet". Die Arbeit selbst haben KI-Agenten unter Anleitung des Projektinhabers erledigt; die Arbeitsanweisung für die Agenten ist `AGENTS.md` im Wurzelordner des Repos.

## Teile

- [Ziel, Werkzeuge, Reverse, Referenz-Build (1 bis 4)](methodik/reverse-und-nachbau.md): 1. Ziel und Ausgangslage; 2. Werkzeuge und Ablage; 3. Phase 1: Reverse Engineering; 4. Phase 2: Referenz-Build in einer DLL mit Hooks
- [Eigene Engine, Lehren, Anleitung (5 bis 9)](methodik/engine-und-lehren.md): 5. Phase 3: eigene Engine; 6. Was sich bewährt hat und was nicht; 7. Anleitung für ein anderes Spiel; 8. Offene Punkte bis zum Merge; 9. Quellen
