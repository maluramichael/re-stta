re-stta for Linux (x86_64)

A new engine for Starship Troopers: Terran Ascendancy (2000). It brings no game
files: you need the folder of your own installation (with Locale, units and
missions).

1. Unpack the archive to a folder you may write to, for example ~/Games:
   tar xzf re-stta-linux-x86_64.tar.gz -C ~/Games
2. Copy the folder of your installed game to this computer, or use the one that
   Wine or Lutris made.
3. Start ~/Games/re-stta/restta-launcher, choose that folder (Browse, or type the
   path) and press Play.

Without the launcher:  ./restta --data <game folder>
Or copy restta and restta-launcher into the game folder and start them there.

Settings and save games go into the game folder, or into ~/.config/restta/ if
the game folder is not writable. Upper and lower case of the game's files does
not matter.

Needed: a 64-bit system with glibc 2.28 or newer (Debian 10, Ubuntu 20.04,
Fedora 29, SteamOS 3 or later), X11 or Wayland and a graphics driver with
OpenGL 2.1 or newer. SDL2 is built into the programs. The button that opens a
folder dialog uses zenity or kdialog; without them type or paste the path.

An update: unpack the new archive over the old folder.

This download is new and has not been played on a Linux desktop, and sound has
not been tried there. Please tell us what happens:
https://github.com/maluramichael/re-stta

Licences: LICENSE, NOTICE, SDL2-LICENSE.txt and Archivo-OFL.txt (the font of the
launcher)
