LDtk setup

In Defs → Tilesets, add a tileset PNG with a 16 px tile grid. Keep the image inside the folder tree of your .ldtk file (for example assets/tiles.png). Paths are stored relative to the project file, and the CMake copy step preserves that structure.
Add a Tiles layer such as Background. Optionally add auto-layer rules to your Collision layer so the art appears as you paint collision.
For foreground art, add a Tiles layer such as Foreground and drag it above the Entities layer in the layer list. That position is what marks it as foreground.
Re-run CMake configure so LevelRenderer.cpp is picked up.

Limits and what I'd do later

Per-tile alpha, parallax, and animated tiles aren't supported. Parallax factors are in LDtk's layer definitions, so adding them later is straightforward. Layer opacity is supported.
Culling scans every tile in each selected layer. Per frame that is a cheap comparison. If rooms grow large, the usual upgrade is baking each layer into a render-target texture once and drawing one sub-rect per frame. I'd hold off until profiling shows a need, since SDL render targets need care after a device reset.
Embedded LDtk tilesets (no image path) are skipped. Use real PNGs.
Each tileset is its own texture. That's fine at this scale. Merging them into atlases only matters if you hit many texture swaps per frame.