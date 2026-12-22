# Game art

Pre-rendered images for **Black Knight**, **Road Trip Rally**, **Nova Strike**, **Mud Stompers** and **Hungry Games**. The games draw
these instead of building every character and building out of circles and lines.

```
art/blackknight/*.png   fighters, the shipwreck and the city street
art/roadtrip/*.png      sky panoramas, roadside scenery and cars
art/nova/*.png          ships, missiles, power-ups, explosions and planets
art/trucks/*.png        monster trucks in 32 headings and the three dirt tracks
art/hungry/*.png        tributes, mutts, killer squirrels, arena tiles, trees, the cornucopia and supplies (torch and bandages too)
art/manifest.json       each image's C name and anchor point
tools/art/              the scripts that draw and convert the art
include/art/*.h         generated C headers the games include (don't edit)
```

## Changing the art

1. Edit or replace a PNG in `art/` with any paint program. [Aseprite](https://www.aseprite.org/)
   and [Piskel](https://www.piskelapp.com/) are good for pixel art.
2. Convert the PNGs to headers, then build and upload as usual:

   ```sh
   python3 -m pip install -r tools/art/requirements.txt   # once
   python3 tools/art/png2header.py
   ```

Keep the same file name and roughly the same size. If you change where a
character's feet are, update that image's `anchor` in `art/manifest.json`
(the pixel that sits on the ground, counted from the top-left corner).

`python3 tools/art/generate.py` redraws all of the original art from code. It
**overwrites** the PNGs, so don't run it after hand-editing images you want to keep.

Every image is painted with the same few tools in `tools/art/draw.py`, so the
games look alike: `shade()` rounds a shape and lights it from the top left,
`relief()` does the same to a pattern that's already painted, `foliage()` grows
leaves, `fbm()` makes the noise behind clouds, grime and rock, and `ramp()`
colors it. `tools/art/rgb332.py` picks the display colors and dithers. After
changing any of these, look over the art of all five games.

## Mud Stompers tracks

The track images and the game's map of where the dirt, walls, bumps, ramps and
mud are both come from `TRACKS` in `tools/art/trucks.py`, which also writes
`include/art/TruckTracks.h`. To change a track's shape or features, edit
`TRACKS` and run `generate.py`; hand-editing a track PNG changes only how it
looks, not how it drives. The grass isn't in the images: the game paints it.

## Hungry Games arena

The arena map (grass, lakes, sand, rocks, trees and bushes) comes from
`make_map()` in `tools/art/hungry.py`, which writes `include/art/HungryMap.h`.
Sand and water tiles have 16 versions each, one for every combination of
neighbors, so lake shores curve. Tributes' skin is painted in two exact colors,
`(255,218,172)` and `(222,145,90)`, which the game swaps for each tribute's skin
tone; shirts use the body marker colors and hair the light marker colors.

## Rules for images

- **Colors:** the screen shows 256 fixed colors (3 bits red, 3 green, 2 blue).
  Other colors are snapped to the nearest one, so soft gradients band. Flat
  colors and dithering look best. Scatter dither dots unevenly: a regular
  checkerboard shimmers when the 4" screen stretches the picture 1.5 times.
- **Transparency:** pixels less than half opaque are transparent.
- **Facing:** characters face right. The game mirrors them to face left.
- **Recolorable parts:** car bodies and neon sign tubes are painted in four
  marker colors that the game replaces with each car's color. Use exactly these
  RGB values, darkest to lightest: `(109,0,85)`, `(182,0,170)`, `(255,0,255)`,
  `(255,73,255)`. Car tail lights use `(0,146,0)` (dim) and `(0,255,0)` (bright)
  so they can glow when braking. Avoid these colors anywhere else on those images.
- **Wide strips** (skies, deck, street, railing) repeat sideways as the screen
  scrolls, so their left and right edges should line up. They can be at most 512
  pixels wide.

## Flash space

All the art takes about 1 MB of the ESP32's flash. The whole program,
art included, is about 2.5 MB of the 3 MB available.
