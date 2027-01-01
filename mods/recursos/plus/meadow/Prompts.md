# Acre Gap ground

Mod 101 uses two paintings made with OpenAI ImageGen. [The packer](../pack-meadow.sh)
turns these into a repeating meadow and a continuous rectangle of mown turf.
The old terrain supplies the placement of worn areas and the outline of the range.
See [the build instructions](../../../README.md#rebuilding-the-acre-gap-ground).

## Grass and worn earth

[Meadow.png](Meadow.png) uses the original grass tile and a view of the contest
entrance as colour and style references.

> A wide, precisely two-to-one landscape RGB TEXTURE ATLAS for a remastered hand-painted classic 3D adventure game. It MUST consist of exactly TWO equal, completely filled square swatches side by side, hard vertical split at 50 percent, absolutely no margin, text or dividing line. Orthographic plan view straight down. The attached old game screenshots are solely a reference for art direction and palette. Do not reproduce any of the characters, props, interface or scenery. The goal is to create beautiful, subtle, higher resolution forest floor textures that can be layered to form those small bare worn areas among deep grass.
> LEFT HALF ONLY: continuous lush short, springy meadow grass, deep rich leaf-green with yellow-green, muted olive and cool moss accents. Painted small, slightly curved strokes grouped into tufts, randomly pointing in all directions with varied empty spots of softer moss, a few very small flat round-leaved plants tucked in, delicate tips catching the light. Quiet mid and dark greens, legible from a distance. Not a lawn pattern. No bare patches of earth, no flowers, no large leaves.
> RIGHT HALF ONLY: a continuous swatch of worn softly compacted warm golden tan and earthy ochre dirt with subtle scuffs and tiny flat embedded pebbles, a few flecks of straw. Fine illustrated brushwork. Dry and smooth with muted colour variation. No cracks, big rocks, greenery, footprints or objects.
> The ground in each square represents roughly four meters across. A finely detailed matte gouache painting, like a Disney-era graphic adventure background artist would paint, neither photorealistic nor flat vector art. Very even diffuse ambient illumination from directly above. No dark edges, hotspots, tilting, directional shadows, no cartoon outlines or hard patterns or distracting landmarks. The two are independent seamless swatches, evenly textured edge-to-edge without perspective. Make the square on the left visibly darker than the earth on the right. No scenery, no horizon, no labels.

## Short grass

[Turf.png](Turf.png) supplies the fine grass strokes. The [texture baker](bake.c)
adds the mowing stripes and fades them into the surrounding meadow.

> A completely flat, square, seamless and continuous hand-painted tileable grass ground texture for an early-2000s fantasy 3D adventure game, looking perfectly vertically down. This is the diffuse colour swatch for a meadow of very short well-trodden grass at a country fair, for a patch of ground around EIGHT METRES BY EIGHT METRES across. A dense but quiet mass of very small mossy leaf-green tufts, mixed subtle shades of grass, a few restrained small straw-coloured broken grass flecks. Each tiny cluster of green short strokes occupies less than 2% of the square. Very small scale detail, a lot of fine short blades gently scuffed and trampled in different directions. Painterly gouache texture with the charm and richness of a hand painted adventure game background. Deep rich greens (midpoint #245513), sage green in the light, subtle green teals in the hollows. Soft transitions. Subtle dappled colour shifts. Diffuse uniform light, no perspective bulge, no shadows. Completely filled edge to edge, seamless when repeated, modest contrast. Avoid big standout features, no large plant shapes, no clear waves or swirls, no clover, no rocks, no flowers, no trees, no bushes, no bare patches, no paths, no grid, absolutely no other objects. Do not frame, do not add margins, no text, no characters.
