# The title picture of the launcher's box: a portrait crop of a screenshot of the engine (Handbook 11), the strike team
# on the snow without any HUD. Take the shot with the game data, in an empty folder with an empty restta.ini:
#   restta --data <game> --settings <folder>/restta.ini --background nomovies --mission C3M2 --res 1920x1080 --shot-tick 900 --ticks 901
#   uv run --no-project --with pillow engine/launcher/art/make_art.py restta_shot_t900.png
# The icon: pwsh -File tools/make-icon.ps1 -Out <any.ico> -Png engine/launcher/art/icon.png
import sys
from pathlib import Path

from PIL import Image

LEFT, TOP, WIDTH, HEIGHT = 630, 212, 640, 800

Image.open(sys.argv[1]).convert("RGB").crop((LEFT, TOP, LEFT + WIDTH, TOP + HEIGHT)).save(
    Path(__file__).resolve().parent / "title.png", optimize=True)
