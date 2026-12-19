# Daylight and distance

The three levels share [Kloofendal 48d Partly Cloudy (Pure Sky)](https://polyhaven.com/a/kloofendal_48d_partly_cloudy_puresky). Greg Zaal photographed the sky and Jarod Guest made the sky-only edit. Poly Haven supplies it under [CC0](https://polyhaven.com/license).

The source is the [4K Radiance HDR](https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/4k/kloofendal_48d_partly_cloudy_puresky_4k.hdr), 4,096 × 2,048, SHA-256 `3061c00a16ecae748e84fd6c44c04804f539c118bb66325db858bad87b11bf88`.

## Source measurements

The decoder reads linear RGBE samples and computes the per-pixel arithmetic mean across all bearings. Relative brightness uses weights of 0.2126, 0.7152 and 0.0722 for red, green and blue.

| Elevation | Mean RGB | Mean brightness |
|---|---|---:|
| 0°–6° | 0.4433 · 0.4772 · 0.5801 | 0.47739 |
| 10°–20° | 0.3244 · 0.4071 · 0.6246 | 0.40524 |

The lower band averages 17.8% brighter in the source. The brightest sample is at elevation 47.86° and longitude 34.23° relative to the image center. The game maps the sun to the level light direction, including its 62° Midday elevation, clamps sampling below 1° and grades the low sky and fog from the same measured color. The 98 km sky sphere sits behind the extended terrain. These are artistic adjustments. [The in-game horizon test](skyline/band/README.md) uses the finished rendering and is a separate measurement.
