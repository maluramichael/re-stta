Run `restta-setup-<version>.exe` and pick your Starship Troopers folder (1.0, 1.1 or Nvidia patch). Running it again over an existing install updates it.

Fixed in 0.3.2:

- Crash fixes for missions with very large numbers of soldiers and bugs, as they happen with mods: full neighbour lists, a path search that ran out of nodes, more polygon corners than a vertex batch had room for, a full squad that froze the game in an endless loop, and a vertex buffer that could not be locked. Most of these were already bugs of the original game.
- Fixed a memory overwrite of our own rebuild when a bug hole spawns a new bug.

The crash fixes follow findings and patches by Dottorpelli in [Federation War](https://github.com/Dottorpelli/federation-war). Thank you!

If you play Federation War: installing 0.3.2 replaces its two DLLs. Keep 0.3.1 until the mod has an update for 0.3.2.

Fixed in 0.3.1:

- The game no longer crashes when a campaign mission starts.
- Fixed further crashes during missions, including in the last campaign mission and when squads line up in formation.
- Fixed hit tests against the terrain: clicks on the ground, projectiles and line of sight could behave wrongly.
- The setup now puts the license (Apache-2.0) and notice next to the game.

Changes in 0.2.0 and 0.3.0:

- Display modes in the launcher: window, borderless window and full screen. Alt+Enter switches between window and borderless.
- The window opens at the chosen size and can be resized freely. The image scales in whole steps where it fits and keeps its aspect ratio. Borders are blurred by default (black is an option).
- UI scale (Auto, 1x, 2x, 3x): menus and HUD grow with the window instead of shrinking on large screens.
- The mouse stays inside the window during missions, and Alt+Tab releases it.
- Alt+Tab no longer hides the HUD in missions.
- Rotating the camera with the right mouse button is no longer far too fast.
- The game starts without the CD. Windows XP SP3 is supported.
- On Windows 7 and newer the setup installs dgVoodoo 2.87.6. Fixed a crash in full screen with dgVoodoo on 1.1.
- The setup refuses unknown game versions with a clear message.
- New icon for the launcher, the setup and the shortcut.

The setup is built by GitHub Actions from the tagged commit.
