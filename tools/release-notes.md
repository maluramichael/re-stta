Run `restta-setup-<version>.exe` and pick your Starship Troopers folder (the game with the Nvidia patch installed). Running it again over an existing install updates it. Uninstalling restores your original files.

## What's new in 0.3.4

- **The game no longer crashes on start when the Nvidia patch was applied by copying only the exe and `D3D.dll`.** The patch readme names just these two files, but the patched game also looks for font files from the `FONTS` folder, and without them it closed right after clicking Play. re-stta now uses the fonts from your CD install in that case. If 0.3.3 closed on you like this, run the 0.3.4 setup over your install.
- **Full screen on wide monitors:** the mouse is no longer limited to a small part of the menu when the picture is scaled.
- **Mouse and timers after long uptime:** input time stamps now count from the start of the game instead of from the start of Windows, so they stay precise when the computer has been running for days.

If you play Federation War: installing 0.3.4 replaces its two DLLs, as 0.3.2 and 0.3.3 did. Keep the previous version until the mod has been tested with 0.3.4.

## Earlier versions

The setup needs the Nvidia patch (0.3.3): it contains no game data and works on a game folder with the official Nvidia patch (29 Oct 2001). The menu texts missing in that version are our own wording. In 0.3.3 also: the first start from the launcher no longer opens the original video configurator, the UI scale can be changed from the Esc menu while you play, 2x and 3x are sharp, and movement stays even after long uptime.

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
