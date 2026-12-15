Run `restta-setup-<version>.exe` and pick your Starship Troopers folder (the game with the Nvidia patch installed). Running it again over an existing install updates it. Uninstalling restores your original files.

## What's new in 0.3.3

- **The setup needs the Nvidia patch.** The setup no longer contains any game data. It works on a game folder where you have installed the official Nvidia patch (29 Oct 2001) and refuses the original 1.0 and patch 1.1 files with a message, without changing anything. Install the Nvidia patch first, then run the setup. Updating an existing re-stta install works as before. The menu texts that were missing in the Nvidia version are now our own wording, so a few option labels read differently from the original.
- **First start from the launcher works.** On a fresh install the original video configurator could pop up and the game then refused to start. The launcher now stores all video settings itself before the first start, so the game goes straight to the main menu. You never need the original configurator.
- **UI scale can be changed while you play.** The Esc menu has a new "UI Scale" line under the frame. Click it to cycle through the sizes that fit your window (Window, 2x, 3x). The mission keeps running, and clicks hit the right spot at every size. The same setting is in the options list, and the launcher keeps the size you pick in the game.
- **Sharp at 2x and 3x.** The 3D view and the HUD are drawn at the window size and scaled together, so a large screen no longer gets a tiny low-resolution picture. At 3x the picture fills the screen.
- **Smoother and more even movement after long uptime.** The original game measured frame time from the seconds since Windows booted. After a day or two of uptime that value gets too coarse (about 8 ms after 18 hours, 16 ms after 36 hours, a quarter second after four weeks), so units and camera could move in uneven steps. The frame time now comes from an exact millisecond clock.

About the camera and the squad keys (1, 2, 3): two players reported that the camera trails behind marching squads and that the troops reshuffle when a squad key is pressed repeatedly. We compared the game with the original in the same mission, measuring every frame. The camera follows the squad exactly in both, marching speed matches (5.9 against 5.9 world units per second), and re-forming when a squad is selected is how the original behaves. If you still see a lag, the frame time fix above may help. Please tell us your frame rate and how long Windows has been running.

If you play Federation War: installing 0.3.3 replaces its two DLLs, as 0.3.2 did. Keep the previous version until the mod has been tested with 0.3.3.

## Earlier versions

Stability:

- No crash when a campaign mission starts, in the last campaign mission, or when squads line up in formation (0.3.1).
- Crash fixes for missions with very large numbers of soldiers and bugs, as they happen with mods: full neighbour lists, a path search that ran out of nodes, too many polygon corners for a vertex batch, a full squad that froze the game in an endless loop, a vertex buffer that could not be locked, and a memory overwrite when a new enemy spawns (0.3.2). Most of these were bugs of the original game. They follow findings and patches by Dottorpelli in [Federation War](https://github.com/Dottorpelli/federation-war). Thank you!
- Hit tests against the terrain are fixed: clicks on the ground, projectiles and line of sight could misbehave (0.3.1).

Display and input (0.2.0, 0.3.0):

- Launcher with window, borderless window and full screen. Alt+Enter switches between window and borderless.
- The window opens at the chosen size and can be resized freely. The image scales in whole steps where it fits and keeps its aspect ratio. Borders are blurred by default (black is an option).
- UI scale (Auto, 1x, 2x, 3x) so menus and HUD grow with the window.
- The mouse stays inside the window during missions, and Alt+Tab releases it. Alt+Tab no longer hides the HUD.
- Rotating the camera with the right mouse button is no longer far too fast.

Setup:

- The game starts without the CD. Windows XP SP3 is supported.
- On Windows 7 and newer the setup installs dgVoodoo 2.87.6. A crash in full screen with dgVoodoo on 1.1 is fixed.
- Unknown game versions are refused with a clear message. The license (Apache-2.0) and notice are installed next to the game.
- New icon for the launcher, the setup and the shortcut.

The setup is built by GitHub Actions from the tagged commit.
