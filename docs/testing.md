# Help us test

You need your own copy of the game and an evening. No code, no tools. The best testers are people who remember how Starship Troopers: Terran Ascendancy played.

The automated tests know that a mission script can reach victory. They do not know whether a squad moves, shoots and dies the way it did. That is what we ask you for.

## What the current release can play

Release 0.4.1 loads all 25 missions. That does not mean you can finish all of them:

- Automated runs with a player's clicks and keys win six campaign missions: C1M2, C1M3, C1M4, C1M6, C1M7 and C2M1. The `master` branch adds C1M5 and C2M2, which no release has yet.
- Nobody has played the other missions through. If one of them gets stuck or cannot be won, that is the report we want most.
- The intro films are not shown.

Newer on `master` and missing in 0.4.1, so no need to report them: the shields, the micro rockets, the psychic powers, the scout's spy camera, waypoints and patrol, the royal warrior's leap, the brain bug's escorts and mind control, flames, smoke and debris, the strike team leaving the dropship one by one, the count on the air strike and medevac buttons, and a compass that points the right way (in 0.4.1 it is off by 180 degrees).

## How it works

1. Install the [latest release](https://github.com/maluramichael/re-stta/releases/latest) into your game folder ([manual](manual.md)).
2. Pick a mission from the tables. To jump to it, open a command prompt in the game folder and run `restta.exe --mission C1M5`, with the code of your mission. You land in the mission without briefing and equipment screens, with a template platoon and the items the mission requires. For the briefing, the equipment screen and your own soldiers, play the campaign from the main menu.
   In a build from `master` (not in 0.4.1) there is also a teleporter: tick "Cheats" on the Game page of the launcher, start the game and press the menu key (F10 unless you changed it). The tab Teleporter has every mission the game folder holds and lets you choose the equipment: as carried (your saved campaign platoon), as in a new game, or everything (top rank, all upgrades, the best suits). It works from the main menu and from inside a mission. A teleported mission does not write your saved games by itself, and winning it leads back to the main menu.
3. Play it next to the original: the real game if you can run it, otherwise the video.
4. [Open an issue](https://github.com/maluramichael/re-stta/issues/new) and tell us what differs. "Everything felt right" is a useful report too.

You do not have to finish a mission. Ten minutes in one, looked at closely, help more than a quick run through all of them.

## Missions

The videos show the original game. "Won by the autopilot" means an automated run with a player's inputs has won the mission in release 0.4.1.

### Training

Video by Saohin.

| Mission | Name | Video |
|---|---|---|
| `C1M1A` | Physical Fitness | [0:00](https://www.youtube.com/watch?v=5YZCFLFycWg&t=0s) |
| `C1M1B` | Weapons Proficiency | [8:15](https://www.youtube.com/watch?v=5YZCFLFycWg&t=495s) |
| `C1M1C` | Simulated Combat Exercise | [16:30](https://www.youtube.com/watch?v=5YZCFLFycWg&t=990s) |
| `C1M1D` | Formations Drill | [4:32](https://www.youtube.com/watch?v=5YZCFLFycWg&t=272s) |

### Campaign

Video by Izarion. Some links start with the debriefing of the mission before.

| Mission | Name | Video | Won by the autopilot |
|---|---|---|---|
| `C1M2` | Bughouse | [0:00](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=0s) | yes |
| `C1M3` | Bughouse II | [10:20](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=620s) | yes |
| `C1M4` | Paradise Lost | [24:00](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=1440s) | yes |
| `C1M5` | Restore Hope | [41:30](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=2490s) | no |
| `C1M6` | Royalty I | [1:04:03](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=3843s) | yes |
| `C1M7` | Royalty II | [1:25:01](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=5101s) | yes |
| `C2M1` | Black Ice | [1:44:47](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=6287s) | yes |
| `C2M2` | Desert Swarm | [2:10:18](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=7818s) | no (on `master` only) |
| `C2M3` | Hydra | [2:31:07](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=9067s) | no |
| `C2M4` | Young Pioneers | [3:11:08](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=11468s) | no |
| `C2M5` | Hell's Razor | [3:56:08](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=14168s) | no |
| `C2M6` | Invisible Fist | [4:32:11](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=16331s) | no |
| `C2M7` | Classified | [5:08:51](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=18531s) | no |
| `C3M1` | Recovery | [5:47:40](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=20860s) | no |
| `C3M2` | Heaven's Gate | [6:30:22](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=23422s) | no |
| `C3M3` | Mindsnare | [6:51:12](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=24672s) | no |
| `C3M4` | Xenocide I | [7:28:02](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=26882s) | no |
| `C3M5` | Xenocide II | [7:59:15](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=28755s) | no |
| `C3M6` | Xenocide III | [8:17:08](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=29828s) | no |
| `C3M7` | Xenocide IV | [8:31:41](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=30701s) | no |
| `ENDGAME` | the end sequence and the credits | [0:00](https://www.youtube.com/watch?v=xLk_QiuGUxY&t=0s) (SharkBaek) | no |

## What to look at

**Feel.** Do the soldiers start, stop, turn and keep formation the way you remember? Do they get stuck on each other or on the ground? Does the camera scroll, turn and zoom like the original? Do selecting and ordering react the same way?

**Speed.** How long does the squad take from one landmark to the next? How fast do the bugs close in? How quickly does a weapon fire and reload?

**Health and damage.** How many shots does a bug take, with which weapon? How many hits does a soldier survive? From how far does a weapon hit? What do medics, ammunition and engineers give back?

**Mechanics.** Behaviour and formation keys, squads, equipment, special commands, air strikes, medevac, bug holes, specimen capture, promotions and upgrades between missions, saving and loading. Does anything work that should not, or the other way round?

**Enemies.** Are they in the same places, in the same number? When do they notice you, and what do they do then?

**The mission.** Objectives, radio messages, talking heads, camera scenes, music and sounds: at the right moment, in the right order? Do winning and losing work?

**Languages.** The engine reads the interface texts of your copy in English, German, French or Spanish (setting "Language" on the Game page of the launcher). We develop with the English CD. Play in yours: are menus, briefings, mission texts and speech in the right language? Is anything cut off, missing, left in English, or are letters with accents broken?

## What a good report has

- the mission and roughly where on the map you were
- what happens here, and what the original does
- how you know: the real game (which version), a video with the time, or your memory. Memory is fine, just say so
- a screenshot or a short clip if something can be seen
- the version of the engine (shown in the launcher), your system, and whether your game is the 1.0 CD, patch 1.1 or the Nvidia patch
- the language of your game
- `restta.log` from the game folder (or from `%APPDATA%\restta\`) if the game crashed or stopped

Numbers beat adjectives, but a feeling is a start. "The bugs take too many hits" is enough for us to go and measure it. If you can measure it yourself: "a warrior bug dies after 6 rifle bursts in the original, 10 here".

Please do not attach files of the game. Screenshots and clips are fine.

Whoever sends a report that helps gets a place with their avatar in the [README](../README.md#contributors), if they like. Just say so in the issue.

If you want to fix it yourself, read [CONTRIBUTING.md](../CONTRIBUTING.md).

## Also wanted

- Does it run with a German, French or Spanish copy of the game?
- Does it run on a real Windows XP, 7 or 8.1 machine?
- Does the build from source run on real Linux or Mac hardware, with sound? There is no package yet: [platforms](platforms.md), [macOS](macos.md).
