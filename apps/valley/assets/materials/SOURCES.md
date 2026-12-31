# Scanned materials: where they come from

Four materials for the valley's ground, made from scans that others gave away. All of them are CC0 1.0, which asks for nothing; they are named all the same, with thanks.

| Here | Scan | Made by | Page | Licence, as the page says it | Fetched |
|---|---|---|---|---|---|
| `needles` | Ground 082 S | ambientCG | <https://ambientcg.com/a/Ground082S> | "Public Domain license"; [for all of the site: CC0 1.0 Universal](https://docs.ambientcg.com/license/) | 31 December 2026 |
| `moss` | Ground 037 | ambientCG | <https://ambientcg.com/a/Ground037> | the same | 31 December 2026 |
| `earth` | Forest Ground 06 | Charlotte Baglioni, Poly Haven | <https://polyhaven.com/a/forest_ground_06> | CC0; [for all of the site: CC0](https://polyhaven.com/license) | 31 December 2026 |
| `rock` | Rock 030 | ambientCG | <https://ambientcg.com/a/Rock030> | as for `needles` | 31 December 2026 |

## The files

Three for each, 1024 by 1024 pixels, JPEG; they repeat to all sides without a seam:

- `<name>-colour.jpg`: the colour, sRGB, without light or shadow of the sun in it.
- `<name>-normal.jpg`: which way it faces, linear, y up (green is up in the picture), as in glTF.
- `<name>-orh.jpg`: three numbers, linear. Red: how open a place is (occlusion). Green: roughness. Blue: height, 0 the lowest and 1 the highest.

| | Metres that a side covers | Metres from lowest to highest |
|---|---|---|
| `needles` | 1.2 (a guess: the page gives none) | 0.004 |
| `moss` | 2.1 | 0.016 |
| `earth` | 2.1 | 0.014 |
| `rock` | 3.0 (a guess: the page gives none) | 0.27 |

The second number is worked out: with it the slopes of the height are, on the whole, those of the normal. What was guessed is to be judged in the valley, beside a fern and a boot.

## What was changed

From the images of 2048 pixels (colour, normal with y up, roughness, occlusion, height), in linear light:

1. **Made half as large,** each pixel the mean of four.
2. **Evened.** Places wider than about a sixteenth of a side that are darker or paler than the whole are brought near its mean (needles and earth 80 %, rock 90 %, moss all of it). Those are what one finds again when an image repeats. The normal and the height are evened in the same way, so that no image leans to a side.
3. **Colours fitted to each other.** The mean colour is set, in linear light: needles 0.105, 0.070, 0.042; moss 0.085, 0.108, 0.030; earth 0.095, 0.070, 0.048; rock 0.190, 0.183, 0.168. Moss has 10 % more contrast than the scan, earth 20 %.
4. **Roughness** has a mean of 0.9 (rock 0.8) and 70 % of the scan's differences: ground that shines looks wet.
5. **Height** is spread over 0 to 1; the lowest and the highest thousandth are cut off.

The normals keep their full length here. Whoever makes smaller levels of them has to give what the normal loses to the roughness.
