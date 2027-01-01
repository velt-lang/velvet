# E34: looks, a valley that can stand beside a modern game

**Goal:** someone with a good card sees the valley (E28) and doesn't think of its age. Five steps, the one that shows most for least first.

**Status:** a plan; nothing is built, and no figure here was measured for it. **Folders:** `packages/plants`, `velvet/3d`, `water`, `materials`, `gpu`; the
valley is the first user. **Beside it:** E29 (graphics settings) decides how much of this a card is given; its pieces 8 to 10 are smoothing over time.

## What was looked at, and what wasn't

Stills at 1600 by 900 in the last light (27 December, before there were two looks: about what `fine` is now, the third of four levels; the crops are from these), at 1920 by 1080 at dawn in `fine`, and the golden pictures.
Then thirteen at `highest`, 1920 by 1080 at full size (31 December), three of them from as near as one gets. And six at `highest` with the sun high (31 December), which a small tool sets, as the valley has one hour and no other. Not seen: dusk. Flicker can't be seen in a still at all: that one is told from walking through it.

Part of a first impression isn't in this list, as it is the settings: `quick` begins at 0.6 of the width and height with one sample a pixel, no darkened
corners, cards for trees from 45 m on and ferns to 60 m at most. On a good card that is the wrong place to begin. E29's first start (piece 5) mends it.
But the faults below are there at `highest` too: **no setting takes them away.** All six were looked for in its pictures and are in them (but for the flicker, which no still shows); the order stays. What `highest` does show well are the rocks, soft shadows and the sun on the water.

**By day** the same six faults are there, and the order stays:

![By the pool, with the sun high](../images/looks/day-pool.jpg)

- Bare ground is still the worst, and worse than in the evening: no warm light and no long shadow hides it. It is most of the picture, a blurred yellow and brown with flat spots.
- Shade is better than in the evening: trunk, branch and ground can be told apart in it. What is wrong is the leaves' colour. Lit from above they are a strong, even green, and the undersides of ferns are black.
- The stream is an opaque blue sheet that ends in a line, and stones at its edge are bluer than any stone.
- Without clouds the sky is empty, and from the hill a grey band lies where the land ends.

![From the hill, with the sun high](../images/looks/day-above.jpg)

## What gives it away, the worst first

| # | What one sees | Engine, content or settings |
|---|---|---|
| 1 | Bare ground | both: no grass in `plants`, and a ground of one noise |
| 2 | Leaves that flicker, trees with coarse outlines | both, and settings |
| 3 | Shade without light in it | engine |
| 4 | Water cut off by a straight line | mostly content: the shape of the banks, and a bed that isn't theirs |
| 5 | An empty sky | engine |
| 6 | Bark, rock and moss that are patterns | content |

### 1. Bare ground

![The ground beside the pool](../images/looks/ground.jpg)

Half of most pictures is ground, and there is nothing on it: no blade, no twig, no stone smaller than a head, no edge to the path. `earth.velt` mixes
needles, moss, grass, mud and rock by rules that are good, but each is **two colours and the same image of noise**, so all are one blurred brown.
The ferns stand on it like things put on a table. On steep rock the noise becomes a smear. The land has a corner each metre, so a step in it beside the path is a straight, bare edge, and a shadow that goes on behind it looks cut off.

![The ground at one's feet, at `highest`](../images/looks/ground-close.jpg)

At one's feet, at the highest level: flat spots with sharp edges on a blurred brown. Nothing has a height, and the fern has no middle: one sees the ground through it.

*There already:* the rules for what lies where, wet strips at the water, `sow` for placing by rules, wind, ferns with three forms and an end that the
ground's colour hides. *Missing:* grass as a kind of plant, small things that lie about, and materials with a structure of their own.

### 2. Leaves that flicker, and coarse trees

![Spruces against the sky](../images/looks/leaves.jpg)

While one walks, trees farther off flicker: small places where one sees through them, that come and go. It happens in motion only, at a level with four samples too; close by, and while
standing still, leaves are good. What was measured since, on a walk through the wood beside the same with 16 samples:

- **A picture smaller than the window** is what counts most. At 0.6 of the width and height the wood flickers a fifth more than at full size, a birch close by nearly a third more. Each time that size changes by itself, the whole picture jolts once, the far wood too, which hardly flickers otherwise. That isn't the cause everywhere: on a PC the size was seen to go down once and stay there, and then it is the small picture alone.
- **Leaves that are asked once a pixel.** With the alpha looked at in each of the four samples a birch close by flickers a fifth less, the whole wood a tenth less.
- **Samples that are always the same ones.** `shader_holes.velt` turns the alpha at a leaf's edge into so many of the pixel's samples, but always counts from the first. Turning them by place gives about a tenth.
- **Not the change of forms.** For 0.3 seconds a tree is there twice, and a hash of the pixel says which may draw there (`hidden` in `plants/src/materials.velt`). That was the first suspect when the code was read; taking the pattern away made no difference.
- **One sample** has no edge between yes and no: at `quick` every fine leaf is one or the other, and a smaller picture makes it worse.

Against the sky a spruce is made of few, large fans of needles, so that its outline is spikes. The far wood repeats a few cones, and its cards know the tree from eight sides at the eye's height only: from above
they are wrong. Sunlit green is so strong that it leaves the picture.

*There already:* edges that cover some of a pixel's samples (alpha to coverage, worked out in the shader, for leaves and cards alike), smaller images that keep how much is cut out (`cutout.velt`), light through leaves, a change between forms. *In work:* smoothing over time (E29, pieces 8 to 10).
*Missing:* alpha asked at each sample, a size that changes seldom, samples that differ from leaf to leaf, finer branches, cards that can be seen from above.

### 3. Shade without light in it

![Out of the wood](../images/looks/light.jpg)

What the sun doesn't hit is one flat, nearly black green. In a wood the sunlit ground lights the branches above it, and a place under the open sky is brighter than one under
crowns. Here `World.sky` gives every place the same light, lessened only by what is close by on the screen. Ferns and stones have no small shadow
where they touch the ground. The mist is one brown veil: with a low sun behind trees one waits for shafts of light, and none are there.

*There already:* soft shadows in four parts, ambient occlusion, mist by height, bloom, a film-like tone map. *Missing:* light that comes back from the
ground, sky light by place, contact shadows, mist that knows the shadows.

### 4. Water cut off by a straight line

![The stream's bank](../images/looks/water.jpg)

The stream meets its bank in one hard line, for metres quite straight: dark earth, then at once the bright sky in the water. In shallow water one should see
the bed go on from the bank, a little foam, stones half in it. The code has more than one sees: a bed that shows through shallow water, and a thin line of foam. But that bed is a gravel of
its own, unlike the bank beside it, and the banks are so steep that the water is deep after a hand's width. The waves are of one height everywhere. The pool, seen from above, is one brown sheet.

*There already:* a bed seen through shallow water, foam at stones, falls and the edge, waves carried by the current in two patterns that take turns (so that no repeat shows), ripples, a mirror on the pool, a wet strip in the ground's shader.
*Missing:* the ground's own materials under the water, shallow places, an edge worked out for each pixel and not between corners a third of a metre apart, reflections of the bank in the stream.

### 5. An empty sky

![Above the wood](../images/looks/sky.jpg)

A smooth run of colour from top to bottom and a white disc. No cloud, so nothing says how large the valley is or how the light came to be; from
above there is a grey band where sky and land should meet. A third of most pictures is this.

*There already:* `Sky` with three colours, a sun and the glow around it. *Missing:* clouds, and air whose colour follows from the sun's height, for the sky and for what is far away.

### 6. Bark, rock and moss that are patterns

![A birch by the pool](../images/looks/birch.jpg)

![A birch from a metre away, at `highest`](../images/looks/birch-close.jpg)

A birch is a white post that shines in the shade, with small dashes at even distances; the trunk goes into the ground without a root. From a metre away its marks come again every few hand's breadths, and a fine net of squares lies over the bark. Moss on
rocks has hard edges. All of these are images of some 256 pixels drawn by code. The shapes of the rocks are good, and are not the problem.

## How others do it

| | What they offer or advise | Velvet |
|---|---|---|
| **Grass** | [Unity](https://docs.unity3d.com/6000.0/Documentation/Manual/terrain-Grass.html) recommends instanced meshes for what grows on a terrain, spread by a density. Godot draws many of one thing as a [MultiMesh](https://docs.godotengine.org/en/stable/tutorials/3d/using_multi_mesh_instance.html) and ends it by [distance](https://docs.godotengine.org/en/stable/tutorials/3d/visibility_ranges.html). A [talk on *Ghost of Tsushima*](https://gdcvault.com/play/1027214/) makes each blade on the card, near the eye only. [*Horizon Zero Dawn*](https://www.guerrilla-games.com/media/News/Files/GDC2017_VanMuijden_GPUBasedProceduralPlacementInHorizonZeroDawn.pdf) places all its nature by rules on the card | instances and places by rules, for ferns |
| **Leaves far away** | [Godot](https://docs.godotengine.org/en/stable/tutorials/3d/3d_antialiasing.html): samples alone don't smooth cut-out leaves; alpha to coverage does, at a moderate cost and without blur; smoothing over time does too, with some blur and trails. Without samples alpha to coverage is only a [fixed pattern](https://docs.godotengine.org/en/stable/tutorials/3d/standard_material_3d.html). [A common write-up](https://bgolus.medium.com/anti-aliased-alpha-test-the-esoteric-alpha-to-coverage-8b177335ae4f) adds a sharper edge and alpha that grows with the image's level | coverage by samples, worked out in the shader, and levels that keep it; over time: E29 |
| **Trees far away** | [Unity's tree format](https://docs.unity3d.com/speedtree-runtime-sdk/manual/level-of-detail.html) goes over into a card by alpha to coverage: each has a part of a pixel's samples. [Unity](https://docs.unity3d.com/6000.2/Documentation/Manual/lod/lod-transitions-lod-group.html) fades between forms with a pattern as well, over a distance or a time. [Octahedral cards](https://www.alanzucconi.com/2018/08/25/shader-showcase-saturday-7/) hold pictures from all over the upper half and mix the nearest three | eight sides at one height; forms change by a pattern of whole pixels |
| **Light by place** | [Godot](https://docs.godotengine.org/en/stable/tutorials/3d/global_illumination/introduction_to_global_illumination.html) has six ways, from baked to live; it calls the live one for large scenes ([SDFGI](https://docs.godotengine.org/en/stable/tutorials/3d/global_illumination/using_sdfgi.html)) one of its most demanding. [Unity](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@17.0/manual/probevolumes-concept.html) bakes probes, which can keep how much sky each place sees, so that the sky may change later. [Bevy](https://bevy.org/news/bevy-0-13/) reads baked volumes | one light for all places |
| **Contact shadows** | [Unity](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@17.0/manual/Override-Contact-Shadows.html), [Bevy](https://bevy.org/news/bevy-0-19/) and [Filament](https://github.com/google/filament/blob/main/filament/include/filament/Options.h) follow a short ray through the picture's depth | missing |
| **Light through leaves** | [Filament](https://google.github.io/filament/main/materials.html) names leaves as a case for light that passes through a thin thing | the same idea (`through`) |
| **Shafts in mist** | [Godot](https://docs.godotengine.org/en/stable/tutorials/3d/volumetric_fog.html) and [Bevy](https://bevy.org/news/bevy-0-14/) light the mist in a coarse volume before the eye, or along rays; Godot says the volume's size decides the cost and mixes in the last picture | mist by height only |
| **Water** | [Unity](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@17.0/manual/water-capabilities-of-the-water-system.html) has foam, currents and caustics, and says that waves breaking on a shore are not supported | foam, ripples, a mirror |
| **Sky** | [Bevy](https://bevy.org/news/bevy-0-16/) and [Unity](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@17.0/manual/create-a-physically-based-sky.html) work out the air from the sun's height; Unity has [clouds with a volume](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@14.0/manual/Override-Volumetric-Clouds.html), whose cost grows with the steps | three colours |

**Taken:** instances with an end by distance; a change of forms by samples where there are some, and smoothing over time where there are none; pictures of trees from
above; sky seen from each place, kept apart from the sky's colour; short rays for contact; a coarse volume for the mist.
**Different:** no live light from all sides (the dearest thing on the list, for a land that doesn't change); and no baking by hand, as our land is made by rules: what each place sees
of the sky is worked out at the first start and kept in a file, as the rocks are.

## Content: made by code, scanned, or both

Everything in the valley is made by code. That stays right for shapes that follow the land (ground, stream, where things stand) and for rocks. It is weakest where
the eye knows the thing itself: **bark, forest floor, moss, a tuft of grass, a fern close by.** There a scan shows in one image what no short rule has.

**What free scans would change.** With the ground, bark, moss and rock as scanned materials, faults 1 and 6 lose most of what is odd in them, with the
same number of draws. Trees gain less: scanned trees are made for films and still pictures. Two sources whose pages say CC0: [Poly Haven](https://polyhaven.com/license)
(some 880 materials and 110 models of nature) and [ambientCG](https://docs.ambientcg.com/license/).

**What they weigh** (Poly Haven's own list, 31 December 2026; glTF with its images):

| | Triangles | 1024 pixels | 2048 pixels | 4096 pixels |
|---|---|---|---|---|
| Material: bark (`bark_brown_02`) | | 4.4 MB | 9.7 MB | 26 MB |
| Material: forest floor (`forrest_ground_01`) | | 4.9 MB | 12 MB | 34 MB |
| Fern (`fern_02`) | 6,232 | 1.1 MB | 3.4 MB | 11 MB |
| Grass, a set of tufts (`grass_medium_01`) | 1.6 million | 3.1 MB | 8.0 MB | 25 MB |
| Fir (`fir_tree_01`) | 7.9 million | 487 MB | 510 MB | 584 MB |

(The counts are the list's; a glTF file may hold a simpler form.) Our dearest view has 3.1 million triangles **in all**. So materials and the fern can come as they are, tufts
would lend their images to our own blades, and a tree would only lend its bark and a picture of a twig. No birch bark was found in the list by name.

**On the card** they weigh otherwise. A file's JPEG or PNG is unpacked there. One image of 2048 pixels with its smaller levels takes 22 MB, and in a
compressed form for cards (BC7, or ASTC at 4 by 4) a quarter: 5.6 MB. Eight materials of three images each: **537 MB, or 134 MB.** So scans in number need compressed
textures first. The way in is [glTF with KTX2](https://github.com/KhronosGroup/glTF/blob/main/extensions/2.0/Khronos/KHR_texture_basisu/README.md): one file that is turned into whatever the card at hand reads.
Its makers give [an example](https://github.com/KhronosGroup/3D-Formats-Guidelines/blob/main/KTXArtistGuide.md) of 13 MB in files that become 96 MB on the card without it.

**How they come in:**

- *There:* glTF with colour, normal, roughness and occlusion, unpacked on another thread; arrays of images in `velvet/gpu`.
- *Missing:* compressed formats in `velvet/gpu`, KTX2, and loading by need (E29, piece 7, only chooses a size). A first step can do without: four materials at 1024 pixels in an array take 67 MB unpacked.
- *A limit to know:* a surface with a mirror reads 15 textures and 16 with occlusion, which is all that every card has. The ground's materials have to be arrays, one place for all colours, one for all normals.
- A repository isn't the place for hundreds of megabytes. The start fetches or a release carries them, as E12's people are; the valley must also start without them.

**Decided (31 December 2026): scanned materials come in too,** beside what is made by code: bark, forest floor, moss, rock. What holds for them:

- Only CC0, and only from a page that says so of that very file. Nothing that asks for a name, an account or money. No scanned whole trees for now.
- Each has a line in `apps/valley/assets/materials/SOURCES.md`: name, page, who made it, licence, the day it was fetched, and what was changed. CC0 doesn't ask for names; they are given all the same.
- They are the valley's files: no package ships a picture. What the engine gets is what any game needs to use such materials.
- In the repository at 1024 pixels and small, so that every checkout and every test has them. Larger ones for the upper levels come later, fetched by a script with a list of sums, once there are compressed textures.
- What is made by code stays: for a game without files, and where a file is missing.

## The steps

Costs are what others published, on their cards and sizes; ours have to be measured on two cards before a step is in. E28 gives a whole picture 8 ms at 2560 by 1440 on a good card and
16 on a middling one, and the valley isn't there yet. So **a step that costs has to be paid for** by a level that leaves it out or by something that becomes cheaper: the four
samples alone were 7 to 9 ms on an M4 (E29), which smoothing over time may give back.

### Step 1. The ground is alive

*What one sees:* grass in tufts that bends in the wind, thick in clearings and at the water, thin under spruces; twigs, cones and small stones; a path with an edge; no bare straight edge where the land has a step; and below it needles, moss
and earth that differ in structure, not only in colour. Steep rock without the smear.

*How:* `Grass` in `velvet/3d/plants` beside the fern (built: a meadow around the eye whose blades the card puts on the ground). The method is that of Eric Wohllaib's talk [Procedural Grass in Ghost of Tsushima](https://gdcvault.com/play/1027033/Advanced-Graphics-Summit-Procedural-Grass) (GDC 2021): each blade stands by itself as real triangles, in clumps, with simpler forms farther away; there a compute step makes the blades, here patches with fewer and fewer of them are chosen by the processor. As planned: blades as geometry, not cut-out cards (so nothing new flickers), few forms, instances by cell around the eye, three forms by distance. Each blade takes the ground's colour at its foot and
the ground's normal for its light, so that its end isn't seen. Places by `sow`, from the same rules as `earth.velt`. The ground gets four materials in an array, made by code first, then scanned ones in the same places.

*Cost elsewhere:* placing 100,000 objects and more by rules took [about 0.25 ms](https://www.guerrilla-games.com/media/News/Files/GDC2017_VanMuijden_GPUBasedProceduralPlacementInHorizonZeroDawn.pdf) of a PlayStation 4's card. For drawing grass one finds
2.5 ms for 83,000 blades there, but only [retold](https://hashnode.com/posts/what-we-can-learn-from-grass-in-ghost-of-tsushima-renders/69e130b2ffbb787634eb9ef4): a hint, not a source.

*Levels:* `plants` says how far and how dense, at `low` 15 m and thin; grass throws shadows at `highest` only. The ground's materials are on all levels.

*Judged by:* **the clearing beside the pool, the crop under 1.** Done when no spot of more than a hand's width near the eye is one plain colour, and when nobody can point at where the grass ends.

### Step 2. Leaves that keep still, and trees with a fine outline

*What one sees:* walking through the wood without flicker. Spruces that are soft at their edges, a far wood of trees that differ, also from the hill. Bark with relief, birches that are grey-white and darker in the
shade, and a foot with roots. Green that belongs in the picture.

*How:* in this order, each worth something alone. (a) What was measured under 2: the alpha asked at each sample, a size that tries to grow seldom, and samples of a leaf's edge that begin elsewhere for each leaf and depth. (b) Smoothing over time, **which is E29's pieces 8 and 9 and stays there**: the only cure for levels with
one sample or a smaller picture. (c) Twig images with more and thinner needles, three or four per kind. (d) Cards with pictures from above as well. (e) Bark, and the leaves' colours.

*Cost elsewhere:* alpha at each sample is four reads where there is one, at leaves only: to be measured. For edges by samples, which we have, Godot says "moderate" and gives no figure. Cards from more sides take memory, not time: 24 pictures where there are 8 are three times as much.

*Levels:* (a) on all, and what concerns samples wherever `smoothing` has them; (b) by E29; the rest on all.

*Judged by:* a picture made of two: **the view out of the wood, and the same a sixtieth of a second later, one step on; what differs between them is shown bright.** Measured against the same pair drawn with 64 samples. That is a number, so a test can hold it.

### Step 3. Light in the shade

*What one sees:* branches lit from below by sunlit ground, a dark wood that is dark blue-green and not black, clearings that are brighter than thickets. Ferns and stones that stand *on* the ground. Shafts of light in the mist when the sun is low.

*How:* (a) What each place sees of the sky, and how bright the ground around it is, in a coarse grid over the valley (4 m wide, a few heights): worked out aside at the first start and kept. The sun's and the sky's colours come in while drawing, so the hour can change (E28, step 8). (b) Contact shadows: a short ray towards the sun
through the depth that ambient occlusion has already. (c) The mist in a coarse volume that reads the shadow maps, as the last, dearest part. Then the exposure is set anew: a good part of today's black is chosen.

*Cost elsewhere:* (a) a read of a texture or two; baked light has [almost no cost while drawing](https://docs.godotengine.org/en/stable/tutorials/3d/global_illumination/using_lightmap_gi.html). (b) No published figure found.
(c) [About 1.1 ms](https://www.advances.realtimerendering.com/s2014/wronski/bwronski_volumetric_fog_siggraph2014.pdf) in a game of 2013 on that time's consoles, with a volume of 160 by 90 by 64, whatever the picture's size.

*Levels:* (a) all, as it is what the light *is*; (b) from `high`; (c) from `high`, with twice the volume at `highest`. Below, today's mist. (`velvet/gpu` has flat images, arrays and cubes; a volume has to be added, on all systems at once.)

*Judged by:* **the way out of the wood against the sun, the crop under 3.** Done when one can tell trunk, branch and ground apart in the darkest quarter of it, and the lit part isn't paler than before.

### Step 4. Water with an edge

*What one sees:* the bed under a hand's depth of water, then darker, a wet strip and a thin, moving line of foam; the bank isn't straight any more. Waves that are quick in the narrows and calm in the bends. The sky and the bank in the stream.

*How:* first the land: banks that go flat into the water here and there, with bays, gravel and stones, from the same `heightOf`. Then one ground: `bed.velt` reads the ground's materials from step 1 in place of its own gravel, and the edge is
where the depth in the pixel is nothing. Then waves whose height follows the current's speed. Small stones and tufts are sown along the line. Reflections: first the sky and a colour for the banks; from the picture itself only if that isn't enough.

*Cost elsewhere:* no figure found that fits. The first part is one more read in a shader that is small on the screen; the mist and the stream were too cheap to measure in E29's table.

*Levels:* edge and bed on all; reflections from the picture by `mirrors`, from `high`.

*Judged by:* **the brook from its bank, the crop under 4.** Done when nobody can draw the line where the water begins.

### Step 5. A sky with weather

*What one sees:* evening clouds lit from below, drifting; their shadows over the wood; hills that turn blue with distance, and no band above them.

*How:* (a) The air's colour from the sun's height, in small tables worked out when the sun moves, used for the sky, for `World.sky` and for what is far away. (b) High, thin clouds: two layers of an image, lit by a simple rule. (c) Clouds with a volume, only if (b) looks poor from the hill.
What a sky that changes in each picture costs `World.sky` is known to be dear and has to be solved here, once, for E28's step 8 as well.

*Cost elsewhere:* (a) [0.31 ms at 1280 by 720](https://sebh.github.io/publications/egsr2020.pdf) on a card of 2016 (GTX 1080). (b) Two reads for a pixel of sky. (c) [Under 2 ms](https://www.guerrilla-games.com/read/nubis-authoring-real-time-volumetric-cloudscapes-with-the-decima-engine) on a PlayStation 4, for the first form of a well-known one.

*Levels:* (a) and (b) on all; (c) and moving cloud shadows from `highest`.

*Judged by:* **the valley from the hill, the crop under 5.** Done when the picture still says "evening" with everything but the sky covered.

### Why this order

1 changes half of every picture, needs nothing new in the engine, and E28 has wanted it all along. 2 is what one sees while moving, and its large part is under way in E29. 3 changes every picture, but
grass and bark must be there first, or the light is set twice. 4 is one place in the valley, 5 is most of the work for a calm background. By day shade isn't the worst either, so 3 doesn't go before 2; but the leaves' colour, 2(e), can come early: it is little work, and shows most by day.

Two things run through all of them. **Compressed textures** belong before the fifth scanned material, not before the first. And **each step is seen while walking**, every 60 m, as E28's first rule says: a still can be made pretty from one place.

## Comparing looks fairly

Two scenes with the same models say how fast an engine is, and nothing on how good it can look. For that:

1. **Beside another's best, not beside our own scene in it.** A forest with water and a low sun that another engine's makers or its artists show, at its highest settings, run from its files where that is allowed, not taken from a film.
2. **The same kind of view:** a path in a wood, a bank, a clearing, a hill. Same hour, angle of view, height of the eye and size, and no words on it. Four pairs, by day as well.
3. **While moving too:** ten seconds of walking at 60 pictures a second, uncompressed or nearly so. Flicker, trails and things that pop up don't show in stills.
4. **Without names.** Five people or more who don't know which is which, left and right by chance, are asked two things: *which looks more like a game of today?* and *what gives the other away?* The second answer is the useful one, and becomes the next version of the table above.
5. **With what it costs** noted beside it: the card, ms a picture, memory. A picture that takes four times as long isn't a fair pair, and we say so.
6. **What isn't ours to change is written down:** hours of an artist's work, scans, and what each scene is for.

The same four views of the valley are drawn before and after each step from the same places, so that we also compare with ourselves.

## Open

- At dusk: pictures.
- Whether the grid of step 3 is the valley's own or `velvet/3d`'s. (By E28's second rule: a second game would need it, so `velvet/3d`'s, but not until the valley has proved it.)
