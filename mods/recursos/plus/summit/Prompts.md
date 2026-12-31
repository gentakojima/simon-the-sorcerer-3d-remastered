# Temple Grounds artwork

Mod 095 uses 21 new paintings plus material shared with the Tree of Life, the opening flyby and [Tomb Trader](../trader/Prompts.md). [pack-summit.sh](../pack-summit.sh) builds the new textures, including the bell ringer’s expressions. [summit.py](../../../summit.py) matches the surfaces in the installed game.

The saved PNGs are the inputs for the build. The prompts below are a record of the artwork made with the built-in image generator. Reference filenames describe local crops, screenshots and style samples. The original game files stay on the player's machine. Image numbers count `NiRawImageData` records from zero in the named model.

## Arcades and pyramid

### [ArcadeColumns.png](art/ArcadeColumns.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `221`, `108`

References in order · `refs/Columns.png` · `refs/FlybyPillars.png` · `pics/orig16.jpg`

> Use case: faithful UV texture repaint, stylised game restoration. Output one perfectly SQUARE 1:1 flat diffuse atlas, as in the FIRST image. Two equal VERTICAL PANELS side by side exactly separated on the center line. Match reference ONE precisely. Second image shows the remastered stone style and the interpretation of the RIGHT-hand motif. Third image shows the location in game for context only. Each panel completely filled to all its edges by warm earthy ochre sandstone with restrained tonal variation, sparse fine hairline cracks and tiny natural pits. On the LEFT half copy the tall narrow inset rectangular frame in the exact position (centered at 25% of canvas width, from x=9% to x=41%, height 78%). Trace the ancient geometrical engraving EXACTLY. A symmetrical continuous deeply incised double zig-zag with two large diamonds (one over the other) and a small triangle at each end. No curves, no other symbols or embellishment. On RIGHT half, at x=75%, match the original carving of one central angular diamond motif with little squared spiral hooks and two short horizontal rectangular slots, one above and one below. See second reference left panel for this one. Overall panel proportions as image one. Crisp shadowed grooves, gentle subtle warm stone highlights. Softly worn bevels. Both panels different, same base color as first reference. No blue, no new ornament, no borders at canvas edges, no text, no ground or plants. Face-on flat and unlit, without perspective, continuous edge to edge, no margin or extra space.

### [ArcadeBeams.png](art/ArcadeBeams.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `192`, `122`

References in order · `refs/Beams.png` · `refs/FlybyPillars.png` · `pics/orig16.jpg`

> Use case: restore the FIRST pixelated UV reference as an exact high-resolution landscape 2:1 atlas of two stone architraves, one above the other. The picture fills the entire canvas. Two HORIZONTAL 4:1 panels stacked, exactly 50% image height each with no gap. Second reference is only for the precise style of the hand-carved motifs, warm honeyed ochre sandstone and classic 3D fantasy adventure paint. Third reference shows the in-game setting, context only. Top panel matches the placement of the first image, one long inset around x=13% to x=87%, containing TWO evenly spaced identical diamond motifs centered around 36% and 64%, with pairs of rectangular spirals and a small vertical slot to each far end of that inset. The lower panel has its own long inset, with THREE equally spaced identical square-staircase diamond motifs and little vertical recessed rectangles at the far ends of the inset. Reconstruct the original hairline fractures and sparse pits. Follow the block junctions in the reference, especially the four narrow shadowed straight stone joints at x=18%, 38%, 58% and 78% in the lower panel. Straight, perfectly aligned, rich recessed angular lines and rounded worn edge highlights. All one solid warm ochre sandstone material, lightly weathered, no metal, no borders at image edges. Orthogonal straight-on flat texture suitable for a mesh. No cast shadows, perspective, figures, lettering, floor or scene.

### [ArcadeDoor.png](art/ArcadeDoor.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `178`, `22`

References in order · `refs/Frames.png` · `refs/TreePanel.png` · `refs/FlybyPillars.png` · `pics/orig16.jpg`

> Use case: exact flat UV texture remaster of the FIRST image. Output a square atlas, two equally wide 1:2 vertical panels side by side, no extra strip or margin. LEFT panel solid warm darker brown ochre unornamented sandstone, fill its half, age marks, subtle chipping and two small cracks near bottom just like in reference ONE. Has no carving whatsoever. RIGHT panel is lighter golden champagne sandstone with one tall rectangular inset occupying the middle two thirds of its width and 73% height, surrounded by a thin highlight lip. Recreate that intricate deep angular Mesoamerican raised carved diamond and stepped spiral frets as in the original, centered and symmetrical with strong dark recessed grooves. A couple thin hairline cracks and little worn chips. Image TWO and THREE show the desired hand-painted fantasy adventure game stone style and carving definition, FOUR shows the setting and is only context. Keep exact placement and warm palette from ONE; the plain left panel must be visibly darker and more muted than the right. Clean, face-on, no perspective, no lighting gradient, no text, scenery, additions or surrounding frame.

### [ArcadeFrieze.png](art/ArcadeFrieze.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `272`, `37`

References in order · `refs/Sides.png` · `refs/FlybyPillars.png` · `pics/orig16.jpg`

> Use case: faithful high-resolution repaint of one SQUARE atlas. Two wide flat 2:1 golden brown sandstone panels stacked vertically, perfectly equal heights, edge to edge without gaps like the FIRST reference. Top half one centered rectangular inset at x=18% to 82% with one symmetrical Mesoamerican raised step-fret geometric carving, a stepped diamond flanked by squared angular spirals, like the motif in the second image rotated sideways. A narrow vertical dividing seam near each end of the stone and a fine diagonal fracture from the lower left of that inset just like the original. LOWER panel is one continuous symmetrical raised pattern with TWO geometrical diamond medallions at x=25 and 75%, decorated by squared angular spiral glyphs, in the same frame stretching the entire width like reference ONE. The two panels have identical color and stone grain. Crisp dark shadow in warm brown recesses and honey highlights on gently worn edges. Slight wear, hairline cracks and sparse pores for material detail. Match the first layout like tracing, the second is only a close style reference, the third only shows use on the 3D model. Classic hand painted comedy adventure art. Flat and orthographic with no perspective, margins, cast shadows, figures, color variation across the canvas or letters.

### [PyramidLedges.png](art/PyramidLedges.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `4`, `159`

References in order · `refs/Ledges.png` · `refs/GateStone.png` · `pics/orig15.jpg`

> Repaint reference ONE exactly as a crisp game texture. Square 1:1 atlas with TWO separate stone block textures arranged one above the other exactly like the first image; each takes half the height and all the width. Full-bleed, top down orthographic. Keep the specific geometry, thin cracks and positions of reference ONE. Top half is a two-course section of staggered sandstone blocks with mismatched joints, one at x=32%, the short top-right row ending at y=17% and the large block beneath ending at y=50%, shorter stone at top left ending at y=32%. The bottom half has an upper and lower thin segmented golden rail each just 9% image height and a single centered vertical seam between TWO wider golden square-like stones in the middle of that half; include the characteristic dark diagonal hairline fracture near the middle. Both halves in warm gold sandstone slightly worn on corners and edges, same tone and detail as the first image. No new lines, details or decoration. SECOND image is only for material style (do not copy the carving). Third picture is context to convey the temple location. Soft hand-painted style of a classic comedy adventure game, honey glints on delicate bevels, subtle salmon flecks, restrained believable porous grain, thin dark sepia joins. Tileable side to side, fill the canvas exactly. No frame, perspective, vignette, text, decoration, shadows from anything else, people or landscape.

### [PyramidFace.png](art/PyramidFace.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `134`

References in order · `refs/b134.png` · `refs/GateStone.png` · `pics/orig16.jpg`

> Use case: faithful texture restoration. Restored high resolution hand-painted game texture map matching image ONE EXACTLY, SQUARE 1:1, fills canvas. A large ancient ochre sandstone pyramid wall in a stylised fantasy adventure game. Reference TWO only for stone material quality, THIRD is in-game context. Straight on, repeating in both directions. Reproduce the precise rows and existing pale decorative upper course of the FIRST source like tracing paper. Top a cropped line of stones taking 7.5% height. Then one ornamental band at 7.5–20% height with exactly two IDENTICAL small square carved golden stone faces on that same row centered at x=25% and x=75%, aligned level and inset, each 12.5% image width. Preserve those little fierce but funny Mesoamerican geometrical mask faces with wide eyes and bared teeth. The rest of the band matches the reference pale yellow ashlar blocks with hairline cracks. Then FOUR full rows of chunky golden square blocks and a partial row at bottom, exactly like original. Mortar lines Y=20,37.5,56,74,89%. Follow the exact positions of vertical joints and distinctive cracks. Warm muted honey and ochre tones, gentle sunlit bevel on the upper edge of each stone, slightly chipped corners with subtle mineral texture and sparse light pitting like the remastered sample. Narrow dark umber joints. Match both side edges and top and bottom as a tiling diffuse material. No shadows from other objects, ground, columns, plants, people, words, border, vignette or camera perspective. Keep the two masks to their exact small size in the single narrow existing band.

## The roof and the chamber below

### [SummitPaving.png](art/SummitPaving.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `356`

References in order · `refs/b356.png` · `pics/orig15.jpg` · `refs/TreeStair.png` · `refs/GateStone.png`

> Use case: faithful restoration of the FIRST image, a seamless repeating SQUARE 1:1 top-down UV texture of an ancient temple roof made from honey-gold sandstone pavers. The second image shows the original in-game and must not be reproduced. Third and fourth show the game's other remastered surfaces for style. Output just the unrolled top surface, no perspective, no lighting gradient, no frame or margins. Reproduce the FIRST reference precisely including exact stone counts, irregularities and positions. Exactly THREE vertical lanes of paving slabs. Left and right each take 30% of total width, with FOUR squareish stones stacked in each, joints at 25%, 50%, 75%. Two slender vertical trim strips, each only 6% of width, centered at x=33% and 67%, separate these side lanes from the middle one; copy the little interrupted joints in these skinny golden rails. The center lane takes 28% wide with THREE slabs stacked: short one, taller one, short one like reference. Preserve the slightly irregular edges, distinctive diagonal cracks of the reference (especially one across center slab and one at lower right), softly rounded bevels, amber shading, subtle chipped corners, occasional small freckles and fine porous stone grain. Luminous ochre stone with subtle natural changes, no dirty vegetation or ornament. The mortar is narrow dark warm sepia, not thick black outlines. Match the top and bottom and the two side edges for repetition, filling the canvas completely. Hand-painted clean stylised late 1990s 3D fantasy adventure material in HD. No text, object, hole or figure.

### [SummitLanding.png](art/SummitLanding.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `358`

References in order · `refs/b358.png` · `pics/orig15.jpg` · `refs/TreeStair.png` · `refs/GateStone.png`

> Use case: faithful remaster of the FIRST image. Output ONE perfectly SQUARE UV texture for a flat golden sandstone landing, top down, 1:1. Copy the pattern EXACTLY in place. A three-by-three grid, NINE golden sandstone square pavers inside a very thin interrupted stone border made from the same material. Match the reference joint positions precisely (at x and y 7%, 36%, 64%, 93%). Four narrow strips along all four edges are only 6–7% of the width each, made from little thin bordering stones with the same divisions and the same small chips as the original. The tile must repeat cleanly in all four directions. Repaint the very same small hairline cracks from the first source, one at the lower right of upper left stone and one cutting diagonally through the joint at upper right. Gently aged and softly rounded corners and bevels, occasional tiny burnt-orange flecks, fine porous texture, slightly varied warm honey-ochre. Slim dark brown mortar, avoid heavy black outlines. Understated hand-painted classic comedy adventure game detail. The second image just shows the original in-game, third and fourth are only for style, tone and material. Flat orthogonal texture only. No perspective, shift of scale, extra slabs, engraving, text, frame outside the design, or scenery.

### [SummitTimber.png](art/SummitTimber.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `106`, `191`

References in order · `refs/Wood.png` · `pics/orig15.jpg`

> Use case: high resolution, faithful restoration of the FIRST image. It is a SQUARE UV texture atlas with TWO separate tall panels, each precisely half of the width edge to edge, no margins. Second image shows the original in-game just for context. Left-hand half covering exactly x=0 to 50% is a dark red-brown masonry lining in a deep ancient temple roof aperture. Recreate the same neatly fitted row of FOUR dark warm terracotta stone blocks stacked vertically, straight horizontal joints at 25,50,75%, like the given source, with thin soft bevels and narrow darker edges on both sides, a few very subtle chips and dark grainy pores, matching the original lines perfectly. The two vertical joints framing that column of blocks at 25% and 75% of the left panel have two quarter-width uninterrupted darker brown side strips. RIGHT half x=50 to 100%: one even rich mahogany wood surface, with fine long, dark vertical hardwood grain, flowing lines and very slight wear as in the old telescope tripod. One seamless strip with no rings, cut edges, breaks, carving, bands or other material. Reproduce the deep warm dark palette of the FIRST picture exactly. Both textures clean and tileable on both axes with fine hand-painted details like a high-quality classic adventure. Orthographic and unlit, scale and orientation as given, no border between the two panels, no perspective, people, letters, grass, landscape or props.

### [SummitBell.png](art/SummitBell.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `185`

References in order · `refs/Bell.png`

> Use case: faithful high-resolution game texture restoration. Output one seamless SQUARE 1:1, unrolled flat diffuse texture, not an actual bell object. Reproduce the FIRST source very precisely. A silver pewter bell metal sheet with subtle vertical streaky variations, pale blue-silver brushed metal, soft light on the upper part, a darker middle. Slightly worn with fine etched marks and smudges. Copy the decorative horizontal band at exactly the same height as the reference. Thin dark line at y=66%, silver groove, then a linked row of exactly SIX small dark engraved circular rings horizontally from edge to edge centered at y=76%, each with a little raised silver center. The rings link by short metal horizontal connectors in bas relief. Continue a simple softly highlighted silver rim at the bottom, retaining the proportions. Seamless horizontal repetition. Keep all other areas undecorated. Match the color and brightness from the reference. Hand-painted game detail without grunge. No scene, no text, no curvature, no figures, no outer border.

### [BellCarving.png](art/BellCarving.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `321`, `355`

References in order · `refs/Mask.png` · `refs/FlybyPillars.png`

> Use case: texture restoration of the FIRST source for an old hand-painted adventure game. One horizontal 2:1 atlas, TWO square flat textures, side by side in equal widths, without gaps. First reference is the exact layout. The LEFT square is a worn, very dark ochre bronze sculpture material with subtle vertical streaked tarnish and muted golden ochre highlights, a dark shallow diagonal patina line near the upper third, following shapes, palette and contrast from the left half of source ONE. Abstract unrolled diffuse material edge to edge without any ornament or object outline. RIGHT square: the center of the starburst sits AT THE BOTTOM EDGE of the image at 75% of total canvas width. EXACTLY copy the half-starburst seen in that panel of reference ONE. A single angular engraved zigzag groove on warm earthy ochre sandstone, sharply incised into the stone, forming the five long points visible above the bottom edge (the longest middle point almost reaches top at y=8%). Trace all of the original lines in place, including the two cut-off side points. Do NOT complete the rest of the star, or add anything inside it. Subtle dark weathering, tiny mineral speckles. Reference TWO only for the material of carved stone on right and groove lighting. Straight-on flat UV art. No characters, text, decorations, outer frame, gradient or perspective.

### [ScopeLens.png](art/ScopeLens.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `84`

References in order · `refs/b84.png` · `pics/orig15.jpg`

> Use case: faithful game texture restoration. Repaint the FIRST image in high resolution as the flat square 1:1 surface texture of a glass telescope lens. Exact same large soft luminous circle, same scale, occupying 94% of the square and centered in it. Bright silvery ivory-white center, softly dimming to pale gray outer edge. One small delicate reflected highlight near the lower left of the circle, a subtle trace of light at upper right, in a classic hand-painted 3D adventure style. Just a little glassy reflection where it meets the soft dark gray rim. All four corners filled in medium neutral gray as in source. Opaque texture, no transparency. The second reference only shows the lens on the toy-like instrument in the game as context. Do not depict the instrument, its band, stand, brass, characters, or scene. No text. No harsh sparkles or extra frame. Keep the same grayscale brightness and no additional imagery. Pure orthographic UV material.

### [ScopeMetal.png](art/ScopeMetal.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `337`, `99`

References in order · `refs/Metal.png` · `pics/orig15.jpg`

> Use case: game texture restoration. FIRST image is the target to reproduce, a horizontal 2:1 atlas with two SQUARE flat material textures side by side, no margins. Second reference shows materials on an in-game telescope, context only. Each texture exactly half the canvas, seamless at all its edges. On left, a flat slightly mottled glossy golden brass plate, warm amber, with subtle hammered grain and delicate scratches. A golden edge highlight right at top, and very thin horizontal brown lines below around y=18–20%, one more subtle shadowed groove near bottom at y=85%. Otherwise plain. On right a dark charcoal iron metal sheet with rusty copper flecks, one subtle highlighted horizontal seam in the upper quarter of the square and one darker one towards the lower quarter. Some wear and russet corrosion scattered on the dark steel exactly like in FIRST reference. No screws, rivets, panels, letters or ornaments. Preserve the same ratio, relative brightness and color contrasts. Flat, seamless, unlit diffuse materials hand-painted for the restored edition of a fantasy 3D adventure. No objects, frames, shadows, text, gradients across the image or perspective.

### [ShaftGrille.png](art/ShaftGrille.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `74`

References in order · `refs/RebirthGate.png`

> Use case: restore the FIRST game UV texture as a detailed transparent 1:2 portrait PNG with the exact same iron grille filling the same rectangle edge-to-edge. Transparent gaps. The layout is critical. FIVE straight full-height vertical dark iron bars at 4%, 27%, 50%, 73% and 96% of the canvas width. NINE horizontal slim rails behind the vertical bars at heights 2.5%, 13.5%, 24.5%, 35.5%, 46.5%, 57.5%, 68.5%, 79.5% and 90.5%. There are four columns of open gaps. Each intersection locked with a small bright iron square stud, exactly as the reference. The vertical bar thickness is 7% of the image width, horizontal rails a little thinner. The five bars continue below the bottom rail, short rectangular slightly beveled ends. Preserve the angle, spacing and almost black charcoal dark gray metals, with slight cool steel glints, subtle hand-painted wear on edges and a few fine scuffs. Orthographic and perfectly straight, no perspective. Sprite only, no extra outline or shadow, no wall, frame, background, text, props or floor. Everything else fully transparent.

### [ShaftLever.png](art/ShaftLever.png)

`Z2SUB2TEMPLEGROUNDS.nif` · `42`, `133`

References in order · `refs/Lever.png` · `refs/AltarMask.png`

> Use case: faithful HD repaint of the FIRST image, a SQUARE 1:1 flat UV texture atlas. Exactly two horizontal strips with equal height, each 2:1, edge-to-edge without gaps. Copy the original layout exactly. UPPER HALF: warm sunlit pale golden sandstone with two vertical bands of darker antique bronze and gold geometric diamond pattern. The two vertical bands at x=16 to 41% and x=53 to 78%, each side by side with a narrow gap of plain sandstone between them, small repeating angular carved gold studs and diamond design just as in reference. LOWER HALF: a single rectangular brass lever plate inset in golden stone, with an empty almost black dark-brown rectangular aperture centered in that half, between x=28 and 72%, y=66 to 88%. Gently bevelled edge and rounded brass fasteners at four corners of the plate. Keep a little stone at both edges. A few chips, understated wear and fine grit, bright gold highlights on worn relief. Second image shows the hand-painted style and tone, do not reproduce the face or its designs. Face-on flat homogeneous illumination. No lever handle, illustration, architecture, text or framing.

## Bell ringer

### [RingerFace.png](art/RingerFace.png)

`Z2SUB2BELLPRIEST.nif` · `13`

References in order · `refs/Priest.png` · `refs/Vendor.png` · `refs/bellMan.png`

> Restore the FIRST picture as one continuous high definition 2:1 colour atlas for a specific old hand-painted comedy game character. Precise UV layout match. This is a face unfolded flat: reproduce the exact boundaries and placement in image 1, all the way to all 4 edges. Keep this very tired bell priest's heavy hooded eyes open, small dark brown pupils at x=.41 and .59, white slits, dark brown-violet triangular sockets, very heavy shadow/bags, raised inner brows and creased cheeks, tan skin and a thin downturned closed frown. Absolutely no visible projecting nose - that's a separate mesh, only smooth skin between the eyes and mouth. Leave the sides of his big chin, skin along bottom, and white-lavender cloth headdress with dark squared edging exactly the same shape. Keep paired dark periwinkle horizontal bars and white middle stripe at both sides, three little square eyelets and the centre notch. The second image is ONLY a rendering style sample for quality of brushwork, colours and edge definition, don't give him its smile or younger eyes. Third image is ONLY a reference for the character in game. Smooth single confident inked lines and delicate painterly fabric brushwork, ca 2000 European illustrated point-and-click fantasy. No pixelation, no additional parts, background, outer frame, margins, text or lighting effects, no full figure. Full bleed flat 2:1 texture.

### [RingerBlink.png](art/RingerBlink.png)

`Z2SUB2BELLPRIEST.nif` · `36`, `6`

References in order · `refs/RingerMain.png` · `refs/Expressions.png`

> Use the first image as the precise source, edit ONLY his eyelids and mouth. Produce a single 2:1 full bleed head texture identical to the first except CLOSE his eyes fully in a resigned weary blink, lids pressed together, no pupils and no white, and OPEN his mouth in a dark downturned rectangular speaking shape like the lower right cell in the pixel reference (image 2). The area of the mouth opening is from 42% to 58% of canvas width and 70 to 82% of height. Dark maroon inside with no teeth or tongue. Use the same shadows, mouth corners, eyebrows, folds and face shape. Do not shift the headgear, cream textile structure, dark outlines or change position or colour of any detail elsewhere. No new nose. Second picture is for the expression only, do NOT output a sheet. One single face exactly as in the first image, same size and alignment with eyes closed and mouth open.

### [RingerDetails.png](art/RingerDetails.png)

`Z2SUB2BELLPRIEST.nif` · `7`, `12`, `28`, `38`

References in order · `refs/Details2.png` · `refs/RingerMain.png`

> Restore the FIRST 2:1 image as a high resolution flat hand-painted UV atlas for a humorous 3D fantasy point-and-click game character. Preserve the exact layout, all four equal wide rectangular panels. Seamless edges, no margins or divider lines. It is the fronts (top left), sides (top right), backs (bottom left) of the soles of sandals and the side profile of a character's nose (bottom right) on fair tanned copper skin. Replicate positions exactly: straight-on toe FRONT cropped square in the top left, with four vertical toe divisions across just from x=14-62% of that quadrant, and unbroken dark umber flat band across bottom third. Two thin brown vertical straps and little shadows vertically on tan skin, then the short rising brown block on the far right on same sole, upper right. Bottom left a straight warm tan strip only at top third then brown flat bottom two thirds for the heel. Bottom right is a close-up orange-tan skin fragment with a small curved sketched dark brown nostril shadow exactly as in the reference, soft glints above it. Use the other picture for brushwork feel and palette only. No whole foot, no characters or eyes, no extra detail, subtle painterly shading edges and clear lines. Flat game texture to the edges.

### [RingerRobe.png](art/RingerRobe.png)

`Z2SUB2BELLPRIEST.nif` · `4`, `14`, `19`

References in order · `refs/BellRobe.png` · `refs/Robe.png` · `refs/bellMan.png`

> Restore the FIRST picture as a high resolution game texture entirely filling a 3:2 canvas. Exact same 3 equal-width vertical UV strips, no padding, first image is binding for all boundaries, proportions and placement. Hand paint the priest robe front, side and back laid flat for a 2000-era whimsical European point-and-click game in the high resolution finish of reference 2. Crucially, copy the three bright GOLDEN BELLS from image 1, not the glyphs from image 2. Each gold bell on its black rectangular inset trimmed with pale knotwork must be exactly the same little silhouette with striped flared base, highlights. Positions centered at 16.67% width and 37% height, 50% width and 64% height, 83.3% width and 31% height. Preserve precise flanking triple short gold horizontal bars on the left, single small bell on middle lower fabric, four dark blue bars and vertical pole on right. Indigo upper panels, angular cream and black trims, ivory white cloth with faint periwinkle folds, single horizontal stripe along bottom at y=.96. Ref 2 is a relative's different robe for brushwork only, 3 is the in-game bell ringer for context only. No person, no face, no labels. Smooth clean squared outlines and subtle hand painted highlights. Edge-to-edge three equal tall texture panels with patterns running seamlessly into each other with no dividing line.

### [RingerTrim.png](art/RingerTrim.png)

`Z2SUB2BELLPRIEST.nif` · `20`, `35`, `39`, `25`

References in order · `refs/Slippers.png` · `refs/bellMan.png` · `refs/Robe.png`

> Restore the first image as four hand-painted HD texture maps for an old whimsical fantasy 3D adventure game. Exact square atlas, perfect 2x2 grid, no gap, no visible panel frames, no extra markings. Replicate the first image precisely, locked to the original colour, geometry, feature placement and proportions. Preserve each texture running to the edges of its quadrant. Top left is the flat top of one tan bare foot facing down in sandals, with two straight horizontal thin brown straps running the entire width at y=34 and 62 percent of that tile. Five toes point down and touch the bottom, BIG toe on the RIGHT. Top right dark brown flat leather sole with one slim horizontal dark line across the centre and three dark inset rectangular notches at the bottom, exactly like original. Bottom left flat warm skin colour with two thin brown horizontal leather straps running full width at y=.53 and .97, two crossed leather lace X shapes below first strap as shown. Bottom right deep periwinkle cloth priest hat top with a single pale lavender white central square patch with dark blue angular frame. Image 2 in-game reference for context only, image 3 is brushwork sample for colours and detailing only. Early 2000s painted cartoon textures, clean and clear at a distance, shaded just enough to retain forms like the original. No realism, no models, no letters, no cast shadows.

### [RingerMallet.png](art/RingerMallet.png)

`Z2SUB2BELLPRIEST.nif` · `37`, `8`, `9`

References in order · `refs/RingerMallet.png` · `pics/bell15.jpg`

> Restore picture one as an HD 1:1 square flat, edge-to-edge hand-painted game texture atlas for a big ceremonial hammer, same positioning. Three tightly joined maps with no gaps, retain the exact layout and number of elements. The upper left QUARTER of the canvas is a square dull brass and cream sheet with two horizontal rows of dark steel ring rivets connected in the middle by one vertical row of rings in the shape of an H on its side. Upper right QUARTER is a square of small tightly packed stamped uneven cuboid stones in antique golden bronze with aged bright edges, about 5 rows in a regular staggered pattern. The ENTIRE lower HALF of the canvas is a single 2:1 same material rectangle with (from left to right) ONE vertical band of dark ring studs, one pale yellow cream gold strip, one plain dull steel strip, FOUR vertical lines of ring studs, one plain dull steel strip, pale gold again then one line of dark ring studs vertically, matching reference. Painted outlines and shallow highlights with a restrained brushed finish in a 2001 classic humorous European adventure game. Second image shows assembled hammer in game for surface style and colour only. Do not draw the full object, no perspective, no shadows over the edges, no text. Confident clean near-black edges, tile cleanly.
