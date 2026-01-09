This is an example use of the [gbc graphics advanced library](https://github.com/HarrisonAllen/pebble-gbc-graphics) for Pebble smartwatches.

Spritesheet converter:
1. Create spritesheet
2. Make it into pebble palettes
3. Further reduce the palette to 15 colors max!
4. Run the spritesheet converter like so:
    * `python spritesheet_converter.py <directory> <filename> <width> <height>`
    * `directory` is the folder the sprites are in, e.g. `sprites`
    * `filename` is the name of the spritesheet, e.g. `sheet-01.png`
    * `width` is the width of the sprite in tiles, e.g. `2`
    * `height` is the height of the sprite in tiles, e.g. `3`
    * all together: `python spritesheet_converter.py sprites sheet-12.png 2 3`
  
I've chopped all of the spritesheets up for their respective characters, and I generated only the walking sprites
